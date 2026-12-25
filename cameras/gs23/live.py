"""Live MJPEG view of the color GS2.3 on CAM0.

The sensor runs at the rate chosen on the page. The preview is the
960x600 RGGB sample, served at http://0.0.0.0:8090/.
"""

from __future__ import annotations

import os
import re
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

import numpy as np
import simplejpeg

WIDTH = 1920
HEIGHT = 1200
BYTESPERLINE = 2400
FRAME = BYTESPERLINE * HEIGHT
PORT = 8090
PIXEL_RATE = 293333333
LINE_LENGTH = 2200
RATES = (10, 20, 30, 60)

latest = b""
lock = threading.Lock()
fps = 0.0
wanted = 10
sensor_node = ""


def vts_for(rate: int) -> int:
    lines = int(round(PIXEL_RATE / (LINE_LENGTH * rate)))
    return max(2222, min(13334, lines))


def find_sensor() -> str:
    for index in range(16):
        node = f"/dev/v4l-subdev{index}"
        if not os.path.exists(node):
            continue
        found = subprocess.run(
            ["v4l2-ctl", "-d", node, "--list-ctrls"],
            capture_output=True,
            text=True,
        )
        if "vertical_blanking" in found.stdout and "horizontal_blanking" in found.stdout:
            name = subprocess.run(
                ["v4l2-ctl", "-d", node, "--info"],
                capture_output=True,
                text=True,
            )
            if "gs23" in name.stdout:
                return node
    return "/dev/v4l-subdev2"


def apply_rate(rate: int) -> None:
    global wanted
    if rate not in RATES:
        return
    wanted = rate
    vblank = vts_for(rate) - HEIGHT
    subprocess.run(
        ["v4l2-ctl", "-d", sensor_node, "--set-ctrl", f"vertical_blanking={vblank}"],
        check=False,
    )


def to_jpeg(packed: bytes) -> bytes:
    raw = np.frombuffer(packed[:FRAME], dtype=np.uint8).reshape(HEIGHT, BYTESPERLINE)
    grp = raw.reshape(HEIGHT, WIDTH // 4, 5).astype(np.uint16)
    p0 = (grp[:, :, 0] << 2) | (grp[:, :, 4] & 3)
    p1 = (grp[:, :, 1] << 2) | ((grp[:, :, 4] >> 2) & 3)
    p2 = (grp[:, :, 2] << 2) | ((grp[:, :, 4] >> 4) & 3)
    p3 = (grp[:, :, 3] << 2) | ((grp[:, :, 4] >> 6) & 3)
    pix = np.empty((HEIGHT, WIDTH), dtype=np.float32)
    pix[:, 0::4] = p0
    pix[:, 1::4] = p1
    pix[:, 2::4] = p2
    pix[:, 3::4] = p3
    red = pix[0::2, 0::2]
    green = 0.5 * (pix[0::2, 1::2] + pix[1::2, 0::2])
    blue = pix[1::2, 1::2]
    red = np.clip(red - 64.0, 0, None)
    green = np.clip(green - 64.0, 0, None)
    blue = np.clip(blue - 64.0, 0, None)
    mid = (green > 40.0) & (green < 700.0)
    if np.any(mid):
        means = np.array([red[mid].mean(), green[mid].mean(), blue[mid].mean()], dtype=np.float32)
    else:
        means = np.array([red.mean(), green.mean(), blue.mean()], dtype=np.float32)
    gains = float(means[1]) / np.maximum(means, 1.0)
    red *= gains[0]
    blue *= gains[2]
    sat = green >= 900.0
    luma = 0.2126 * red + 0.7152 * green + 0.0722 * blue
    usable = luma[luma < 900.0]
    peak = max(float(np.percentile(usable if usable.size else luma, 99.0)), 1.0)
    rgb = np.clip(np.dstack((red, green, blue)) * (255.0 / peak), 0, 255).astype(np.uint8)
    rgb[sat] = 255
    return simplejpeg.encode_jpeg(np.ascontiguousarray(rgb), quality=80, colorspace="RGB")


def prepare() -> None:
    global sensor_node
    media = "/dev/media0"
    text = ""
    for index in range(8):
        candidate = f"/dev/media{index}"
        found = subprocess.run(
            ["media-ctl", "-d", candidate, "-p"],
            capture_output=True,
            text=True,
        )
        if "gs23" in found.stdout:
            media = candidate
            text = found.stdout
            break
    match = re.search(r"gs23 [0-9a-f]+-[0-9a-f]+", text)
    sensor = match.group(0) if match else "gs23 10-0030"
    fmt = "SRGGB10_1X10/1920x1200 field:none colorspace:raw"
    commands = [
        ["media-ctl", "-d", media, "-V", f"'{sensor}':0 [fmt:{fmt}]"],
        ["media-ctl", "-d", media, "-V", f"'csi2':0 [fmt:{fmt}]"],
        ["media-ctl", "-d", media, "-V", f"'csi2':4 [fmt:{fmt}]"],
        [
            "media-ctl",
            "-d",
            media,
            "-l",
            "'csi2':4 -> 'rp1-cfe-csi2_ch0':0 [1]",
        ],
    ]
    for command in commands:
        subprocess.run(command, check=True)
    sensor_node = find_sensor()
    apply_rate(wanted)


def capture() -> None:
    global latest, fps
    prepare()
    proc = subprocess.Popen(
        [os.path.join(os.path.dirname(os.path.abspath(__file__)), "livecap")],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    assert proc.stdout is not None
    frames = 0
    mark = time.monotonic()
    while True:
        packed = bytearray()
        while len(packed) < FRAME:
            chunk = proc.stdout.read(FRAME - len(packed))
            if not chunk:
                err = proc.stderr.read().decode(errors="replace") if proc.stderr else ""
                raise SystemExit(f"livecap ended: {err}")
            packed.extend(chunk)
        jpeg = to_jpeg(bytes(packed))
        with lock:
            latest = jpeg
        frames += 1
        now = time.monotonic()
        if now - mark >= 1:
            fps = frames / (now - mark)
            frames = 0
            mark = now
            print(f"{fps:.1f} fps, selected {wanted}", flush=True)


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def do_GET(self) -> None:
        parsed = urlparse(self.path)
        if parsed.path == "/status":
            with lock:
                shown = fps
            body = f"{wanted} {shown:.1f}".encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/plain")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        if parsed.path == "/rate":
            query = parse_qs(parsed.query)
            try:
                rate = int(query.get("fps", ["10"])[0])
            except ValueError:
                rate = 10
            apply_rate(rate)
            body = f"{wanted} {fps:.1f}".encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/plain")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        if parsed.path.startswith("/stream"):
            self.send_response(200)
            self.send_header("Cache-Control", "no-cache")
            self.send_header(
                "Content-Type", "multipart/x-mixed-replace; boundary=frame"
            )
            self.end_headers()
            try:
                while True:
                    with lock:
                        jpeg = latest
                    if not jpeg:
                        time.sleep(0.02)
                        continue
                    self.wfile.write(
                        b"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: "
                        + str(len(jpeg)).encode()
                        + b"\r\n\r\n"
                        + jpeg
                        + b"\r\n"
                    )
                    self.wfile.flush()
                    time.sleep(0.01)
            except (BrokenPipeError, ConnectionResetError):
                return
            return
        buttons = "".join(
            f'<button onclick="setRate({rate})">{rate} fps</button>' for rate in RATES
        )
        page = f"""<!doctype html>
<meta charset="utf-8">
<title>GS2.3 live</title>
<style>
body {{ margin: 0; background: #111; color: #ddd; font: 16px sans-serif; }}
img {{ width: 100%; height: auto; background: #000; }}
p {{ margin: 8px 12px; }}
button {{ margin: 0 6px 8px 0; padding: 6px 10px; }}
</style>
<p>GS2.3 on CAM0. {buttons}</p>
<p id="status">selected {wanted} fps</p>
<img src="/stream" alt="live">
<script>
function setRate(rate) {{
  fetch("/rate?fps=" + rate).then(r => r.text()).then(t => {{
    document.getElementById("status").textContent = "selected " + t.split(" ")[0] + " fps";
  }});
}}
setInterval(() => {{
  fetch("/status").then(r => r.text()).then(t => {{
    const parts = t.split(" ");
    document.getElementById("status").textContent =
      "selected " + parts[0] + " fps, showing " + parts[1] + " fps";
  }});
}}, 1000);
</script>
"""
        body = page.encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt: str, *args) -> None:
        return


def main() -> None:
    threading.Thread(target=capture, daemon=True).start()
    for _ in range(80):
        if latest:
            break
        time.sleep(0.1)
    print(f"http://0.0.0.0:{PORT}/", flush=True)
    ThreadingHTTPServer(("0.0.0.0", PORT), Handler).serve_forever()


if __name__ == "__main__":
    main()

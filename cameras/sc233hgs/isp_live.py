"""Live MJPEG view of the SC233HGS through the Raspberry Pi 5 PiSP.

The sensor streams RAW10 BGGR into the CFE. The Front End writes the
frame, the Back End demosaics it, and the page is at http://0.0.0.0:8090/.
"""

from __future__ import annotations

import io
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from picamera2 import Picamera2
from picamera2.encoders import MJPEGEncoder
from picamera2.outputs import FileOutput

PORT = 8090
WIDTH = 1920
HEIGHT = 1200

latest = b""
lock = threading.Lock()
fps = 0.0


class StreamOutput(io.BufferedIOBase):
    def write(self, buf: bytes) -> int:
        global latest, fps
        with lock:
            latest = bytes(buf)
        StreamOutput.frames += 1
        now = time.monotonic()
        if now - StreamOutput.mark >= 1:
            fps = StreamOutput.frames / (now - StreamOutput.mark)
            StreamOutput.frames = 0
            StreamOutput.mark = now
            print(f"{fps:.1f} fps", flush=True)
        return len(buf)

    frames = 0
    mark = time.monotonic()


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def do_GET(self) -> None:
        if self.path.startswith("/stream"):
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
        page = """<!doctype html>
<meta charset="utf-8">
<title>SC233HGS ISP</title>
<style>
body { margin: 0; background: #111; color: #ddd; font: 16px sans-serif; }
img { width: 100%; height: auto; background: #000; }
p { margin: 8px 12px; }
</style>
<p>SC233HGS on CAM0, PiSP 1920x1200, 10 fps.</p>
<img src="/stream" alt="live">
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
    camera = Picamera2()
    config = camera.create_video_configuration(
        main={"size": (WIDTH, HEIGHT), "format": "RGB888"},
        buffer_count=4,
        controls={"FrameDurationLimits": (100000, 100000)},
    )
    camera.configure(config)
    camera.start_recording(MJPEGEncoder(), FileOutput(StreamOutput()))
    for _ in range(80):
        if latest:
            break
        time.sleep(0.1)
    print(f"http://0.0.0.0:{PORT}/", flush=True)
    ThreadingHTTPServer(("0.0.0.0", PORT), Handler).serve_forever()


if __name__ == "__main__":
    main()

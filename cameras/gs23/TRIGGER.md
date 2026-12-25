# GS2.3 trigger and sync

The default GS2.3 install is free-running master mode. Frames follow the programmed timing. Leave that install in place until the two wires below are soldered.

The FPC has two solder pads. One pad is **trigger**. The other pad is **sync**. The 22-pin Raspberry Pi connector on the same FPC does not carry those two signals. Solder a wire to each pad.

A rising pulse on the trigger pad starts an exposure when the trigger option is on. The sync pad is the sync input.

## Voltage

The sensor I/O supply is 1.8 V. The allowed pad voltage is at most that supply plus 0.3 V. A Raspberry Pi GPIO high is 3.3 V. Do not connect a Pi GPIO straight to the trigger pad or the sync pad.

Put a 1.8 V level shifter on each signal. The Pi side of the shifter is 3.3 V. The pad side is 1.8 V. Share ground between the Pi, the shifter, and the FPC.

## Raspberry Pi pins

Use these two header pins. Both were unused inputs on the tested Pi 5. Do not use GPIO 34 or GPIO 35. GPIO 34 is the camera reset and has to stay high. GPIO 35 stays idle because the crystal is the clock.

| FPC pad | Level shifter | Pi GPIO | Header pin |
| --- | --- | --- | --- |
| Trigger | 1.8 V side to the trigger pad, 3.3 V side to the Pi | GPIO 23 | pin 16 |
| Sync | 1.8 V side to the sync pad, 3.3 V side to the Pi | GPIO 22 | pin 15 |
| Ground | shifter ground and FPC ground | Ground | pin 14 |

Header pin 16 is GPIO 23. Header pin 15 is GPIO 22. Header pin 14 is the ground next to them. Hold the Pi with the GPIO header at the top and the USB sockets toward you: pin 1 is the 3.3 V pin nearest the corner, and the odd pins run down the outer row.

Power the Pi off before soldering or moving wires.

## Turn the option on

Install the driver first, with the normal free-running steps in [README.md](README.md). Then edit the boot file:

```bash
sudo nano /boot/firmware/config.txt
```

Change the camera line from

```
dtoverlay=gs23
```

to

```
dtoverlay=gs23,trigger
```

Save the file and reboot:

```bash
sudo reboot
```

`bash install.sh gs23` writes `dtoverlay=gs23` again and drops `,trigger`. After a later install, put `,trigger` back.

With `,trigger` the driver claims GPIO 23 and GPIO 22, holds both pins low, and starts the sensor in slave mode. In the default continuous trigger mode the sensor waits for a rising pulse on the trigger pad. No pulse means no frame. The preview stays still until a pulse arrives.

## Fire a trigger or a sync pulse

The camera is I2C device `10-0030`. After the reboot with `,trigger`, these files exist:

```bash
ls /sys/bus/i2c/devices/10-0030/trigger
ls /sys/bus/i2c/devices/10-0030/sync
ls /sys/bus/i2c/devices/10-0030/trigger_mode
```

One trigger pulse, on GPIO 23:

```bash
echo 1 | sudo tee /sys/bus/i2c/devices/10-0030/trigger
```

One sync pulse, on GPIO 22:

```bash
echo 1 | sudo tee /sys/bus/i2c/devices/10-0030/sync
```

The same two commands are in [trigger.sh](trigger.sh):

```bash
bash cameras/gs23/trigger.sh trigger
bash cameras/gs23/trigger.sh sync
```

Each pulse is 20 microseconds, idle low, then high, then low again. That is longer than the 10 XVCLK cycles the sensor needs. In pulse-width exposure it is also longer than one line time, which is 7.5 microseconds at this pixel clock.

An outside 1.8 V pulse on the same pad does the same job. The driver pulse is the Pi-side control after the wires are in place.

## Trigger modes

Read the current mode:

```bash
cat /sys/bus/i2c/devices/10-0030/trigger_mode
```

Set one of these names:

```bash
echo continuous | sudo tee /sys/bus/i2c/devices/10-0030/trigger_mode
echo readout | sudo tee /sys/bus/i2c/devices/10-0030/trigger_mode
echo pulse | sudo tee /sys/bus/i2c/devices/10-0030/trigger_mode
echo single | sudo tee /sys/bus/i2c/devices/10-0030/trigger_mode
```

| Name | What one trigger pulse does |
| --- | --- |
| `continuous` | Starts an exposure. The frame rate follows the pulse rate. This is the mode after boot |
| `readout` | Starts readout |
| `pulse` | Exposure time equals the high time of the pulse |
| `single` | Synchronizes the sensor once. After that pulse it continues on the programmed frame timing |

The register fields behind these modes are in [REGISTERS.md](REGISTERS.md). The trigger pad is the sensor FSYNC input. The sync pad is the sensor EFSYNC input.

## Return to free-running

Power off, remove the trigger wires if you want those header pins back, change the boot line to `dtoverlay=gs23`, and reboot. The sensor then runs in master mode again, and the preview moves without a pulse.

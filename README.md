# Smart Grind-by-Weight for Mazzer

**Grind-by-weight for Mazzer grinders** — a touch-controlled scale and
predictive grinding controller built on an ESP32-S3 AMOLED board and a load cell.
Tested on a **Mazzer Super Jolly Electronic**; the electronics should fit most
Mazzer models with a 12 V motor-control relay signal (Robur, Super Jolly, Mini, …).

![Mazzer Super Jolly Electronic](3d_files/fotos/assemled%20prototype.jpeg)

> [!CAUTION]
> This is an experimental modification of a **mains-powered appliance**.
> Disconnect the grinder from power before opening it, preserve protective earth
> and insulation, and ask a qualified person to do any mains wiring if you are not
> competent to do so. Build and use it at your own risk.

## Start here

| I want to … | Go to |
| --- | --- |
| Build the Mazzer mod (parts, wiring, 3D prints, firmware) | **[Mazzer build guide](docs/mazzer.md)** |
| Print the Mazzer Super Jolly parts | [`3d_files/mazzer/`](3d_files/mazzer/) or [MakerWorld](https://makerworld.com/en/models/3768534-mazzer-super-jolly-grind-by-weight-mod) |
| Build and flash the firmware | [Firmware section of the guide](docs/mazzer.md#firmware) and [Development guide](docs/DEVELOPMENT.md) |
| Calibrate and use the grinder | [User guide](docs/USER_GUIDE.md) |
| Fix a problem | [Troubleshooting](docs/TROUBLESHOOTING.md) |

## How it differs from the standard build

The firmware is the community-maintained Smart Grind-by-Weight (v1.5.9). It
was designed for the Eureka Mignon Specialita, where the motor is started through
the ESP32's RMT peripheral. On a Mazzer the ESP32 instead switches a **relay**
that triggers the grinder's own 12 V motor control, so this fork adds:

- a **relay motor-control backend** (`GRINDER_MOTOR_CONTROL_RELAY`), selected at build time,
  with optional active-low relay support (`GRINDER_RELAY_ACTIVE_LOW`);
- ready-made PlatformIO profiles **`mazzer-v11`** (Waveshare v1.1 board) and **`mazzer-v1`**
  (original Waveshare v1 board);
- a `--grinder mazzer` option in `tools/grinder.py` for building and flashing;
- the Mazzer **build guide**, 3D-printable parts and photos.

The Eureka firmware and its RMT motor control are unchanged.

> [!IMPORTANT]
> Mazzer firmware has to be **built from source** (see the [build guide](docs/mazzer.md#firmware)).
> The pre-built releases and the web flasher of the community project contain the
> Eureka (RMT) firmware and will **not** drive the Mazzer relay. Mazzer builds carry a
> `-mazzer` release suffix, so the on-device "update from GitHub" finds no matching image
> instead of replacing your firmware with the Eureka one.

## Supported hardware

- **Board:** Waveshare ESP32-S3-Touch-AMOLED-1.64 — **v1.1** (this build) or the original v1.
  Per Waveshare, v1 has its version silkscreen at the **top** of the PCB, v1.1 on the **right
  side**, near the pin headers. The two boards need different display firmware, so flash the
  matching profile. (The community firmware calls the v1.1 board "V2" in its code and build flags.)
- **Load cell and HX711** as in the [standard parts list](docs/HARDWARE_INSTALLATION.md#parts-list).
- **Mazzer extras:** 12 V supply, 5 V regulator, 5 V relay board and a 10 kΩ resistor to keep
  the motor off during boot — details in the [build guide](docs/mazzer.md#parts-list-in-addition-to-the-original-design).

## Features

- **Accurate grind-by-weight** with predictive motor stopping and controlled
  finishing pulses (±0.03 g tolerance).
- **Three editable profiles** (Single, Double, Custom) plus a target-free **Manual** mode and
  a **time mode**.
- **Automatic latency tuning** (Menu → Tune Pulses) with a manual fallback.
- **Touchscreen UI** with chart and arc views, screensavers and diagnostics.
- **Local Wi-Fi web app** (`http://smartgrind.local`) with live weight and flow, settings,
  grind history and data downloads.
- **Wi-Fi setup on the device** (captive portal, QR access, Improv Serial).
- **BLE and USB firmware updates** for your own builds.

See the [user guide](docs/USER_GUIDE.md) and
[how it works](docs/HOW_IT_WORKS.md) for details.

## Status

Working prototype. It has been flashed and run on a Mazzer Super Jolly
Electronic with a Waveshare v1.1 board, including complete grind cycles. The
`mazzer-v1` profile (original v1 board) builds but has not been tested on
hardware. The guide will be updated as the grinder proves itself in everyday use.

## Build and flash (short version)

```bash
git clone https://github.com/parachutesj/smart-grind-by-weight.git
cd smart-grind-by-weight
python3 tools/grinder.py install        # once: sets up the build environment

# Waveshare v1.1 board + Mazzer, first flash over USB (builds, then flashes)
tools/venv/bin/python -m platformio run --target upload -e mazzer-v11

# later updates over Bluetooth
python3 tools/grinder.py build-upload --hardware v11 --grinder mazzer
```

Requires **Python 3.10 or newer**. For the original v1 board use `mazzer-v1` /
`--hardware v1`. The [Mazzer build guide](docs/mazzer.md#build-and-flash) explains how to
tell the two boards apart and covers relay polarity and boot safety.

## Other grinders

This repository still contains everything for the original **Eureka** build and
other compatible grinders — see the [grinder compatibility matrix](docs/GRINDER_COMPATIBILITY.md),
the [hardware installation guide](docs/HARDWARE_INSTALLATION.md) and the
[3D prints](docs/3D_PRINTS.md). For those grinders, prefer the
[community project](https://github.com/Clinteastman/smart-grind-by-weight) and its pre-built
releases and web flasher.

## Credits

- Smart Grind-by-Weight was created by
  [Jaap Pieroen (@jaapp)](https://github.com/jaapp/smart-grind-by-weight).
- The v1.5 firmware is maintained by
  [Clinteastman](https://github.com/Clinteastman/smart-grind-by-weight) and incorporates
  contributions from [Randy1st](https://github.com/Randy1st),
  [Woutifier](https://github.com/Woutifier),
  [quickcoffee](https://github.com/quickcoffee) and
  [FleischerT](https://github.com/FleischerT). See the [changelog](CHANGELOG.md).
- This Mazzer adaptation only adds the relay motor control, build profiles, parts and guide.
- Inspired by [openGBW](https://github.com/jb-xyz/openGBW) by jb-xyz and
  [Coffee Grinder Smart Scale](https://besson.co/projects/coffee-grinder-smart-scale) by Besson.

## License

Free software under the [GNU General Public License v3.0 or later](LICENSE).

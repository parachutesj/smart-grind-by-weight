# Mazzer Super Jolly Electronic — Build Guide

Adaptation of the Smart Grind-by-Weight mod for **Mazzer** grinders.

> Thanks to the original author and all contributors to the project — I only adapted it to run on Mazzer grinders.

![Mazzer Super Jolly Electronic](../3d_files/fotos/Mazzer%20Super%20Jolly%20Electronic.jpeg)

## Compatibility

I own a **Mazzer Super Jolly Electronic** (build years ~2010–2023): a single-dosing grinder with a timer touch panel on top. The grinder's control board sends a **12 V signal to a relay board** to start the motor. On this model there are **screw terminals** where the display wires attach, which makes the modification very easy.

- **Electronics:** Should work for more or less all Mazzer models with the same 12 V relay control — Robur, Super Jolly, Mini, etc.
- **3D parts:** As far as I know these only fit the **Super Jolly**. The electronics approach is model-independent.

## How it works

The two voltages involved:

- The **ESP32** (and load cell) need **5 V**.
- The grinder needs **12 V** for its motor control relay.

So the power chain is:

```
230 V  →  12 V power supply  →  5 V regulator  →  ESP32 + load cell
                 │
                 └→ drives the 12 V relay board (motor control)
```

- The **12 V power supply** sits in the bottom of the grinder, behind the grinder's power switch.
- A **relay module** driven by the **ESP32 on GPIO16** switches the motor control signal.

> **Alternative:** You can skip the 12 V path and use a separate relay to drive the motor directly, but then you have to handle the high inrush current when the motor starts spinning. The 12 V-signal approach above reuses the grinder's own motor control and is much simpler.

## Parts list (in addition to the original design)

- 12 V power supply
- 5 V power regulator
- 5 V relay board
- 10 kΩ resistor (pull-down on the relay input, see [Firmware](#firmware))
- A few 3 mm screws and one 3 mm threaded insert
- A few 2 mm screws to mount the ESP32 on the cover
- 3D printed Mazzer parts (see below)
- *Optional:* a small case for the electronics in the bottom of the grinder

## 3D printed parts

- **MakerWorld:** [Mazzer Super Jolly Grind-by-Weight Mod](https://makerworld.com/en/models/3768534-mazzer-super-jolly-grind-by-weight-mod)
- **Source STLs in this repo:** [`3d_files/mazzer/`](../3d_files/mazzer/)

| Part | File | Purpose |
|------|------|---------|
| **Base plate** | `SJ_Basis.stl` | Holds the load cell. Mounts on the original front screw holes; has optional space for the HX711. |
| **Base plate cover** | `SJ_Deckel.stl` | Covers the base plate, electronics and screws. |
| **Holder** | `SJ_Halter.stl` | Portafilter / dosing-cup holder that sits on top of the load cell. |
| **Display fascia** | `SJ_Verkleidung.stl` | Holds the display and covers the large opening in the grinder housing. |
| **Display fascia variant B** | `SJ_VerkleidungB.stl` | Holds the display and covers the large opening in the grinder housing and is a tiny bit larger in case the chute tilt adapter is installed. |
| **Chute tilt adapter** | `tiltadapter.stl` | With the assembly of the loadcell and the new porta filter holder, the chute is too far back. With the tilt adapter, it moves a bit towards the front and the espresso lands in the middle of the porta filter. |

**Print material:** I printed the parts in **PC filament** for extra durability. **PETG** or even **PLA** might also work — not tested.
Dut to shrinkage of PC filament, I added a correction factor of 99.6 in BambuStudio. Please check your filament prior printing. 

## Wiring

> ⚠️ Mains voltage is involved. Only attempt this if you are competent and comfortable working with mains wiring, and always unplug the grinder first.

**Bottom of the grinder**

![Bottom of grinder](../3d_files/fotos/bottom%20of%20grinder.jpeg)

- The **green screw terminal**: the **black** wire is ground, the **green** wire is the **12 V motor control** signal — connect the outputs of your 12 V relay here.
- The **white screw terminal** is where you connect the **12 V power adapter** — check the wires coming from the main switch.

**Front, opened up**

![Front open](../3d_files/fotos/front%20open.jpeg)

- Three screw holes are visible at the front. Two hold the original portafilter holder; the **third hole is unused** (left over from the timer version of the grinder) and is **perfect for threading the load-cell wire** into the grinder. No chassis modification is required.

## Assembly

**Base plate with load cell**

![Front with base](../3d_files/fotos/front%20with%20base.jpeg)

- The printed **base plate** (`SJ_Basis.stl`) holds the load cell and mounts on the original front screw holes. It has optional space for the HX711 — I placed the HX711 inside the electronics case instead, for simplicity.
- The **base plate cover** (`SJ_Deckel.stl`) hides the plate, electronics and screws.

**Assembled prototype**

![Assembled prototype](../3d_files/fotos/assemled%20prototype.jpeg)

- Final result shown (the holder still needs to be colored).
- I left the original control unit with its touch panel mounted on top, and 3D printed the **display fascia** (`SJ_Verkleidung.stl`) to hold the Waveshare display and cover the large housing opening. Space is very limited, so this is not optimal. If you use the tilt adapter, it is a bit better. 

## Firmware

The Mazzer differences (motor switched by a relay instead of the RMT peripheral) are selected at **build time**, so the standard firmware stays unchanged for Eureka users. This builds on the community firmware (v1.5.9), which supports both Waveshare board generations.

**Which board do I have?** Waveshare distinguishes the two versions by where the version silkscreen is printed on the PCB:

- **v1:** the version silkscreen is at the **top** of the PCB.
- **v1.1:** the version silkscreen is on the **right side** of the PCB, near the pin headers.

Pick the profile matching your board:

| Board | PlatformIO env | `grinder.py` | Motor relay pin |
|-------|----------------|--------------|-----------------|
| Waveshare ESP32-S3-Touch-AMOLED-1.64 **v1.1** (this build) | `mazzer-v11` | `--hardware v11 --grinder mazzer` | GPIO16 |
| Waveshare ESP32-S3-Touch-AMOLED-1.64 v1 (original) | `mazzer-v1` | `--hardware v1 --grinder mazzer` | GPIO18 |

On the **v1.1** board the HX711 clock (SCK) goes to **GPIO1** (the community firmware notes that GPIO2 is bypassed on this revision) and the motor relay to **GPIO16** (GPIO18 is shared with the touch interrupt).

### Build and flash

Requirements: **Python 3.10 or newer** (PlatformIO's pinned platform needs it; the macOS system Python 3.9 is too old), Git and a USB cable.

```bash
# 1. Get the code and set up the build environment (once)
git clone https://github.com/parachutesj/smart-grind-by-weight.git
cd smart-grind-by-weight
python3 tools/grinder.py install

# 2. First flash over USB (builds the firmware, then flashes it)
tools/venv/bin/python -m platformio run --target upload -e mazzer-v11

# 3. Later updates over Bluetooth (the device must be running and in range)
python3 tools/grinder.py build-upload --hardware v11 --grinder mazzer
```

Use `mazzer-v1` and `--hardware v1` for the original v1 board. If the ESP32 is not detected over USB, hold the **BOOT** button while plugging it in. To only build without flashing: `python3 tools/grinder.py build --hardware v11 --grinder mazzer`.

> The two display firmware images are **not interchangeable**; the wrong one normally boots to a black screen. The v1.1 board uses a different display controller (SH8601) than the original v1. See [DEVELOPMENT.md](DEVELOPMENT.md#mazzer-targets-mazzer-v1--mazzer-v11).
>
> *Naming note:* the community firmware (and therefore its source code and build flags, e.g. `HW_DISPLAY_VARIANT_V2`) calls the v1.1 board "V2". Waveshare itself only names v1 and v1.1, so this guide uses v1.1. `--hardware v2` is accepted as an alias for `v11`.

What the Mazzer profiles change vs. the standard build:

- **`-DGRINDER_MOTOR_CONTROL_RELAY`** → the motor pin is switched directly (HIGH = motor on) instead of via the RMT peripheral used for Eureka. Pulses are timed in software.
- The firmware image name gets a `-mazzer` suffix, so the web OTA ("update from GitHub") never replaces a Mazzer build with the standard Eureka image. Update Mazzer builds via BLE/USB from your own build.
- Archived builds go to `firmware_cache/mazzer-v1/` or `firmware_cache/mazzer-v11/`.

**Relay polarity:** the profiles assume an **active-high** relay board (HIGH = motor on). For a common **active-low** relay module, add `-DGRINDER_RELAY_ACTIVE_LOW` to the profile's `build_flags` in `platformio.ini`.

**Boot safety:** the relay pin floats for ~150 ms after power-on/reset before firmware init runs, so add an external resistor on the relay input to keep the motor off during boot — a **10 kΩ pull-down** for an active-high board, or a **pull-up** for an active-low board.

## Status & ideas

This is a working prototype. I'll update this guide once the grinder proves reliable in everyday use.

Other options for mounting the hardware:

- The grinder works without its original control unit, so you could design a custom top cover and put the touchscreen there. The top diameter is ~120 mm, though, so the small display might look a bit lost. Potentially looking into other display options. 
- There are several chute mods for this grinder online — using one of those as a starting point and integrating the display there may be the nicest option. Feel free to go ahead and design one, let me know of your ideas.
- If you get your hands on a original Mazzer grind by weight porta filter holder, there would be the option to build the weight unit below the grinder - just like Mazzer is doing it on their commercial models. It should be easy achievable with a riser of aprox 3.5 - 4 cm. I would not want to try this without a holder made from metal. 

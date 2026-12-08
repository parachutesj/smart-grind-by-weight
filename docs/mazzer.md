# Mazzer Super Jolly Electronic — Build Guide

Adaptation of the Smart Grind-by-Weight mod for **Mazzer** grinders.

> Thanks to the original author and all contributors to the project — I only adapted it to run on Mazzer grinders.

![Mazzer Super Jolly Electronic](../3d_files/fotos/Mazzer%20Super%20Jolly%20Electronic.jpeg)

## Compatibility

I own a **Mazzer Super Jolly Electronic** (build years ~2010–2023): a single-dosing grinder with a timer touch panel on top. The grinder's control board sends a **12 V signal to a relay board** to start the motor. On this model there are **screw terminals** where the display wires attach, which makes the modification very easy.

- **Electronics:** Should work for more or less all Mazzer models with the same 12 V relay control — Major, Super Jolly, Mini, etc.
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

> **Alternative:** You can skip the 12 V path and use a separate relay to drive the motor directly, but then you have to handle the high inrush current when the motor starts spinning. The 12 V-signal approach above reuses the grinder's own motor control and is much simpler and safer.

## Parts list (in addition to the original design)

- 12 V power supply
- 5 V power regulator
- 5 V relay board
- A 10 kΩ resistor on the relay input to keep the motor off during boot (pull-down for an active-high relay board, pull-up for active-low — see [Firmware](#firmware))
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
| **Display fascia version B** | `SJ_VerkleidungB.stl` | Holds the display and covers the large opening in the grinder housing. It is a bit longer in case you want to adjust the angle a bit with the chute adapter - see below. |
| **Chute adapter** | `SJ_Adapter.stl` | A tiny adapter which tilts the chute a bit. Due to the buildup on front the porta filter holder is further away from the grinder and the espresso might shoot outside. |

**Print material:** I printed the parts in **PC filament** for extra durability. **PETG** or even **PLA** might also work — not tested.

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
- I left the original control unit with its touch panel mounted on top, and 3D printed the **display fascia** (`SJ_Verkleidung.stl`) to hold the Waveshare display and cover the large housing opening. Space is very limited, so this is not optimal.

**Chute adapter**

In case the espresso is not hitting the portafilter very well, you can tilt the chute a bit with a tiny adapter which fits between the grinder and the chute. 

## Firmware

The Mazzer / Waveshare v1.1 hardware differences are selected at **build time** via a PlatformIO profile, so the default firmware stays unchanged for Eureka / Waveshare v1 users. The profiles live on this fork (branch `mazzer-support`).

Build and flash with the `mazzer-v11` profile:

```bash
python3 tools/grinder.py build-upload --profile mazzer-v11
# or directly with PlatformIO:
pio run -e mazzer-v11
```

What the profile changes vs. the Eureka default (build flags, see `platformio.ini`):

- **`-DBOARD_WAVESHARE_REV=11`** → display chip-select on **GPIO46** (v1.1 moved LCD_CS from GPIO9) and the motor relay on **GPIO16** (GPIO18 is occupied by the display on v1.1).
- **`-DGRINDER_MOTOR_CONTROL_RELAY`** → the motor pin is switched directly instead of via the RMT peripheral used for the Eureka build.

**Relay polarity:** the `mazzer-v11` profile assumes an **active-high** relay board (HIGH = motor on), which is what this build uses. For a common **active-low** relay module, add `-DGRINDER_RELAY_ACTIVE_LOW` to the profile's build flags in `platformio.ini`.

**Boot safety:** the relay pin floats for ~150 ms after power-on/reset before firmware init runs, so add an external resistor on the relay input to keep the motor off during boot — a **10 kΩ pull-down** for an active-high board, or a **pull-up** for an active-low board.

## Status & ideas

This is a working prototype. I'll update this guide once the grinder proves reliable in everyday use.

Other options for mounting the touchscreen:

- The grinder works without its original control unit, so you could design a custom top cover and put the touchscreen there. The top diameter is ~120 mm, though, so the small display might look a bit lost.
- There are several chute mods for this grinder online — using one of those as a starting point and integrating the display there may be the nicest option. Feel free to go ahead and design one.
- The challenge is electrostatic charging. If we print parts, it might only work with ESD filament or it produces a mess. To be tested.

## Fusion files

If you need to adapt the design, I can provide the fusion files. As I am still in testing mode, updates might reach the repository during next days. If you want to start, reach out to me and we can discuss.

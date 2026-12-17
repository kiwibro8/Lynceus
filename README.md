<p align="center">
  <img src="docs/img/GithubBanner.jpeg" alt="LYNCEUS MK-I Banner" width="100%">
</p>

<p align="center">
  <a href="#2-hardware-connections-pinout"><img src="https://img.shields.io/badge/RADAR-24_GHz_FMCW-0284C7?style=for-the-badge&labelColor=18181B" alt="Radar 24 GHz" /></a>
  <a href="platformio.ini"><img src="https://img.shields.io/badge/MCU-ESP32_FAMILY-E7352C?style=for-the-badge&logo=espressif&logoColor=white&labelColor=18181B" alt="ESP32 Family" /></a>
  <a href="#2-hardware-connections-pinout"><img src="https://img.shields.io/badge/DISPLAY-ST7789_IPS-16A34A?style=for-the-badge&labelColor=18181B" alt="ST7789 IPS" /></a>
  <a href="#6-bill-of-materials-bom"><img src="https://img.shields.io/badge/BATTERY-~18H_AUTONOMY-D97706?style=for-the-badge&labelColor=18181B" alt="Battery Autonomy" /></a>
  <a href="CAD/"><img src="https://img.shields.io/badge/CAD-STL_%26_STEP-7C3AED?style=for-the-badge&labelColor=18181B" alt="3D CAD Files" /></a>
</p>

<p align="center">
  <b>English</b> | <a href="README_RO.md">Română</a>
</p>

# Lynceus MK-I — Multi-ESP32 + HLK-LD2450 + ST7789

**Lynceus MK-I** is a portable millimeter-wave radar (24 GHz FMCW) built around the **ESP32 family** (primary target: **ESP32-S3** with 8 MB PSRAM, plus **ESP32-S3 no-PSRAM**, **ESP32 WROOM/WROVER**, **ESP32-S2**, **ESP32-C3**, **ESP32-C6**, and **Seeed XIAO**), the **HLK-LD2450** sensor, and an **ST7789 (320×240)** IPS display. It simultaneously detects and tracks up to 3 people in real time—displaying 2D position, distance, velocity, and movement direction at ~35 FPS, with optional **10 Hz Wi-Fi UDP telemetry** and remote command support.

<p align="center">
  <img src="docs/img/lynceus_demo.gif" width="48%" alt="Lynceus MK-I Live Demo" />
  <img src="docs/img/lynceus_screen.png" width="48%" alt="Lynceus MK-I Display Screenshot" />
</p>

<p align="center">
  <img src="docs/img/lynceus_render_front.png" width="32%" alt="Lynceus MK-I Front View" />
  <img src="docs/img/lynceus_render_back.png" width="32%" alt="Lynceus MK-I Isometric View" />
  <img src="docs/img/lynceus_render_side.png" width="32%" alt="Lynceus MK-I Side View" />
</p>

---

## 1. Key Features

- **Multi-ESP32 & Single/Dual-Core FreeRTOS Architecture:**
  - **Dual-Core (ESP32-S3 / ESP32):** **Core 0** runs a dedicated background task for continuous radar UART decoding at 256,000 baud and kinematic filtering; **Core 1** renders the ~35 FPS UI, drives the RGB proximity LED, and handles Serial / Wi-Fi commands.
  - **Single-Core (ESP32-C3 / S2 / C6):** Automatically switches to cooperative FreeRTOS task scheduling (`CONFIG_FREERTOS_UNICORE`) with zero code changes.
  - Fast, thread-safe synchronization via hardware spinlocks (`portENTER_CRITICAL`) and cooperative pausing during sensor configuration.
- **Optional 10 Hz Wi-Fi UDP Telemetry & Remote Control (PSRAM Boards):**
  - Streams compact 10 Hz JSON target packets (`{"c":1,"r":6,"f":"ECHILIBRAT","t":[[x,y,speed],...]}`) over UDP (`:5555`) to external C2 / visualization hosts (such as **Panoptes**), and accepts single-byte remote commands (`Z/G/A/M/S/R`) over UDP (`:5556`).
  - Completely optional via `#if __has_include("wifi_secrets.h")`—builds without Wi-Fi credentials or on no-PSRAM boards remain lightweight and serial-only.
- **~35 FPS Graphical Display (In-RAM Double-Buffering):**
  - **40 MHz** hardware SPI communication with full in-memory off-screen rendering (`GFXcanvas16`) prior to display updates, completely eliminating screen flicker.
  - Precomputed offset Look-Up Table (LUT) for range rings and direct 2D vector rotation for velocity arrows.
  - Two on-the-fly switchable display scales: **CQB Zoom (3m)** for tight spaces and **Normal (6m)**.
- **Advanced Filtering & 2D Kinematic Tracking:**
  - **Anti-Ghost Filter:** Multi-frame confirmation, physically impossible jump rejection, and configurable FOV cone limiting (90° / 110° / 120°) to cut out side-wall multipath reflections.
  - **Desk Stabilization (Anti-Centroid Hopping):** When a person is seated and only moves their hand or mouse, the tracked point stays anchored to the torso without jumping between the chest and arm.
  - **Breathing-Cycle Persistence (3.8s Hold):** Retains static targets on screen during pauses between breaths (`[HLD]`), gradually fading the target outline as the signal ages.
  - **Velocity Vectors & Motion Trails:** Each target features a direction arrow scaled by velocity and a decaying visual motion trail behind it.
- **Optical Proximity Indicator (NeoPixel WS2812):**
  - Continuously shifts color based on the distance to the closest detected person (automatically skipped on boards without an onboard RGB LED):
    - Under 1m: Red (close proximity)
    - 1m – 2m: Orange
    - 2m – 3.5m: Yellow / Green
    - 3.5m – 5m: Cyan
    - Over 5m: Blue
    - Sensor disconnected: Pulsing Red (breathing effect when the sensor is unresponsive)

---

## 2. Hardware Connections (Pinout)

### Primary Target — ESP32-S3 DevKitC-1

#### ST7789 Display Connection (320x240 SPI)

| ST7789 Display Pin | ESP32-S3 Pin | Function |
| :--- | :--- | :--- |
| **GND** | GND | Common Ground |
| **VCC** | 3.3V / 5V | Power Supply |
| **SCL** | GPIO 12 | SPI Clock (SCLK) |
| **SDA** | GPIO 11 | SPI Data (MOSI) |
| **RES** | GPIO 8 | Display Reset |
| **DC** | GPIO 9 | Data / Command |
| **CS** | GPIO 10 | Chip Select |
| **BLK** | 3.3V (or floating) | Backlight |

#### HLK-LD2450 Radar Connection

| LD2450 Pin | ESP32-S3 Pin | Function |
| :--- | :--- | :--- |
| **VCC** | 5V | 5V Power Supply |
| **GND** | GND | Common Ground |
| **TX** | GPIO 4 | Radar TX -> ESP32 RX (256,000 baud) |
| **RX** | GPIO 5 | Radar RX <- ESP32 TX (256,000 baud) |

### Multi-Board Pinout Summary (`include/config.h`)

| PlatformIO Env | Board / Chip | PSRAM + Wi-Fi | TFT (`MOSI / SCLK / CS / DC / RST`) | Radar (`RX / TX`) | NeoPixel |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `esp32-s3-devkitc-1` | ESP32-S3 DevKitC-1 (N8R8 / N16R8) | Yes (8 MB OPI) | `11 / 12 / 10 / 9 / 8` | `4 / 5` | GPIO 48 |
| `esp32-s3-no-psram` | ESP32-S3 (base, no PSRAM) | No (USB only) | `11 / 12 / 10 / 9 / 8` | `4 / 5` | GPIO 48 |
| `esp32-wrover` | ESP32-WROVER (4 MB PSRAM) | Yes (4 MB) | `23 / 18 / 5 / 16 / 17` | `25 / 26` | None |
| `esp32-classic` | ESP32 WROOM / DevKit V1 | No (USB only) | `23 / 18 / 5 / 16 / 17` | `25 / 26` | None |
| `esp32-s2` | ESP32-S2 Saola-1 | No (USB only) | `11 / 12 / 10 / 9 / 8` | `18 / 17` | None |
| `esp32-c3` | ESP32-C3 DevKitM-1 | No (USB only) | `6 / 4 / 7 / 2 / 3` | `20 / 21` | None |
| `xiao-esp32s3` | Seeed XIAO ESP32-S3 | Yes (8 MB OPI) | `9 / 7 / 4 / 3 / 2` | `44 / 43` | None |
| `xiao-esp32c3` | Seeed XIAO ESP32-C3 | No (USB only) | `10 / 8 / 5 / 4 / 3` | `20 / 21` | None |
| `esp32-c6` | ESP32-C6 DevKitC-1* | No (USB only) | `19 / 21 / 18 / 22 / 23` | `4 / 5` | None |

*\*`esp32-c6` requires Arduino-ESP32 3.x / `pioarduino`.*

---

## 3. Project Structure

```text
Lynceus/
├── CAD/                         # 3D enclosure files: STL (for 3D printing) and STEP (complete assembly)
├── docs/img/                    # 3D enclosure renders, project banner, and live demo GIF
├── include/
│   ├── config.h                 # Multi-ESP32 pinouts, colors, and filtering thresholds
│   ├── radar_types.h            # Data structures for targets and shared inter-core state
│   ├── ld2450.h                 # Radar class and internal tracker definitions
│   ├── display.h                # Graphics manager for the ST7789 TFT display
│   ├── proximity_led.h          # Control module for the NeoPixel RGB LED
│   ├── wifi_telemetry.h         # Optional 10 Hz Wi-Fi UDP telemetry & command receiver
│   └── wifi_secrets.h.example   # Template for Wi-Fi SSID/password & host IP (copy to wifi_secrets.h)
├── src/
│   ├── ld2450.cpp               # 30-byte packet decoding, FreeRTOS task, and kinematic filters
│   ├── display.cpp              # Canvas rendering, LUT rings, velocity arrows, and HUD telemetry
│   ├── proximity_led.cpp        # Distance-based LED color calculation
│   ├── wifi_telemetry.cpp       # Non-blocking 10 Hz UDP JSON streamer & command listener
│   └── main.cpp                 # Initialization, display loop, and Serial / UDP command handler
├── platformio.ini               # Multi-board PlatformIO configuration (9 ESP32 environments)
├── LICENSE                      # MIT License
├── README.md                    # English documentation
└── README_RO.md                 # Romanian documentation (Documentația în limba română)
```

---

## 4. Serial & UDP Commands (Interactive)

Open the Serial Monitor at **115200 baud** (or send a 1-byte UDP packet to port **5556** when Wi-Fi is enabled):

| Key | Action |
| :---: | :--- |
| **A** | Cycle accuracy mode (`NORMAL` -> `PRECISION` -> `FAST`) |
| **G** | Cycle anti-ghost reflection filter (`BALANCED` -> `AGGRESSIVE` -> `OFF / RAW`) |
| **M** | Enable Multi-Target mode (tracks up to 3 people simultaneously) |
| **S** | Enable Single-Target mode (tracks only the strongest target) |
| **V** | Query radar module firmware version |
| **F** | Factory reset the radar sensor |
| **R** | Software reboot the radar sensor |
| **O** | Rotate screen orientation by 180° |
| **Z** | Toggle display range scale (Zoom 3m <-> Normal 6m) |
| **?** | Display the help menu with all available commands |

---

## 5. Building, Flashing & Wi-Fi Setup (PlatformIO)

From the terminal or the bottom status bar in VS Code / PlatformIO:

```bash
# Build default target (ESP32-S3 with 8 MB OPI PSRAM + Wi-Fi)
pio run

# Upload to default ESP32-S3 board
pio run -t upload

# Build or upload for another ESP32 board
pio run -e esp32-s3-no-psram -t upload
pio run -e esp32-classic -t upload
pio run -e esp32-wrover -t upload
pio run -e esp32-s2 -t upload
pio run -e esp32-c3 -t upload
pio run -e xiao-esp32s3 -t upload
pio run -e xiao-esp32c3 -t upload
```

### Optional 10 Hz Wi-Fi UDP Telemetry (PSRAM Boards)
1. Copy `include/wifi_secrets.h.example` to `include/wifi_secrets.h` (gitignored) and set your **2.4 GHz** Wi-Fi SSID, password, and receiver host IP (`PANOPTES_HOST_IP`).
2. Flash a PSRAM-enabled environment (`esp32-s3-devkitc-1`, `esp32-wrover`, or `xiao-esp32s3`).
3. Lynceus streams 10 Hz JSON packets to UDP `:5555` and listens for `Z/G/A/M/S/R` commands on UDP `:5556`.

---

## 6. Bill of Materials (BOM)

The total hardware cost is approximately **150–180 RON (~30–35 €)**:

| Component | Model / Specification | Estimated Price |
| :--- | :--- | :---: |
| **Microcontroller** | ESP32-S3 DevKit (N8R8 / N16R8 recommended; any supported ESP32 works) | ~30 RON (~6 €) |
| **mmWave Radar Sensor** | Hi-Link HLK-LD2450 (24 GHz FMCW) | ~40 RON (~8 €) |
| **Graphical Display** | ST7789 2.0" / 2.4" IPS (320x240, SPI) | ~25 RON (~5 €) |
| **Power Supply** | 18650 Battery Shield V8 (Dual Slot) | ~20 RON (~4 €) |
| **Batteries** | 2× 18650 Li-Ion Cells (~3000–3300 mAh) | ~40 RON (~8 €) |
| **3D Printed Enclosure** | Filament (~180g) | ~15 RON (~3 €) |
| **Hardware / Fasteners** | M2 / M2.5 Screws | ~5 RON (~1 €) |

---

## 7. Enclosure & 3D Printing (CAD Files)

The print-ready files for your slicer are located in [`CAD/STL/`](CAD/STL/):

* **`mainBody.stl`** — Main housing that holds the PCBs and the battery shield.
* **`Screen.stl`** — Top display bezel, ergonomically angled for clear viewing while holding the device in hand.
* **`Front.stl` & `FrontOuter.stl`** — Front faceplate and protective radome cover for the radar antenna.
* **`button.stl`** — Side mechanical button actuator.
* **[`Lynceus.step`](CAD/Lynceus.step)** — Complete CAD assembly in STEP format (located in [`CAD/`](CAD/)), ready for custom modifications or dimensional adjustments in CAD software (Fusion 360, SolidWorks, Onshape, etc.).

**Board Fitment Note:**
* **Exact Drop-In Fit:** `ESP32-S3 DevKitC-1` (PSRAM or no-PSRAM) — `mainBody.stl` was designed around its footprint and USB cutout.
* **Fits Inside (Adapter / Tape Needed):** `Seeed XIAO ESP32-S3 / C3` (much smaller), and most standard `ESP32 DevKit V1 / S2 / C3 / C6` boards fit inside the housing cavity, though USB cutout alignment and mounting holes may differ.
* **Does Not Fit:** The oversized official `ESP-WROVER-KIT` evaluation board (use a compact DevKit-sized ESP32-WROVER module instead). Adjust [`Lynceus.step`](CAD/Lynceus.step) if you want custom standoffs or USB cutouts for another board.

**Recommended 3D Printing Settings:**
* **Layer Height:** 0.20 mm is more than sufficient.
* **Wall Count (Perimeters):** Use at least 3–4 walls so the screws have enough material to bite into without cracking the plastic.
* **Infill:** ~20–25% (Gyroid or Grid patterns work great).
* **Material:** Standard PLA prints cleanly. For higher heat resistance under direct sunlight or rugged outdoor use, PETG or ASA are even better choices.

---

## 8. Credits & Reference CAD Models

For designing the enclosure (clearances, USB cutout, standoff mounts, and radar FOV clearance), the following GrabCAD community models were used as dimensional references:
- **ESP32-S3 Module:** [ESP32-S3-WROOM-1](https://grabcad.com/library/esp32-s3-wroom-1-1)
- **mmWave Radar Sensor:** [HLK-LD2450 24G Human Presence Sensor](https://grabcad.com/library/hlk-ld2450-24g-human-presence-sensor-millimeter-wave-radar-module-1)
- **18650 Power Shield:** [18650 Battery Shield V8](https://grabcad.com/library/18650-battery-shield-v8_enclosure_r2-1)

---

*Lynceus MK-I — Open-source 24 GHz portable radar project powered by the ESP32 family.*

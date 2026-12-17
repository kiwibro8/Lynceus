<p align="center">
  <img src="docs/img/GithubBanner.jpeg" alt="LYNCEUS MK-I Banner" width="100%">
</p>

<p align="center">
  <a href="#2-conexiuni-hardware-pinout"><img src="https://img.shields.io/badge/RADAR-24_GHz_FMCW-0284C7?style=for-the-badge&labelColor=18181B" alt="Radar 24 GHz" /></a>
  <a href="platformio.ini"><img src="https://img.shields.io/badge/MCU-ESP32_FAMILY-E7352C?style=for-the-badge&logo=espressif&logoColor=white&labelColor=18181B" alt="ESP32 Family" /></a>
  <a href="#2-conexiuni-hardware-pinout"><img src="https://img.shields.io/badge/DISPLAY-ST7789_IPS-16A34A?style=for-the-badge&labelColor=18181B" alt="ST7789 IPS" /></a>
  <a href="#6-listă-de-componente-bill-of-materials---bom"><img src="https://img.shields.io/badge/BATTERY-~18H_AUTONOMY-D97706?style=for-the-badge&labelColor=18181B" alt="Battery Autonomy" /></a>
  <a href="CAD/"><img src="https://img.shields.io/badge/CAD-STL_%26_STEP-7C3AED?style=for-the-badge&labelColor=18181B" alt="3D CAD Files" /></a>
</p>

<p align="center">
  <b>Română</b> | <a href="README.md">English</a>
</p>

# Lynceus MK-I — Multi-ESP32 + HLK-LD2450 + ST7789

**Lynceus MK-I** este un radar portabil în unde milimetrice (24 GHz FMCW) construit în jurul familiei **ESP32** (placa principală fiind **ESP32-S3** cu 8 MB PSRAM, dar cu suport și pentru **ESP32-S3 fără PSRAM**, **ESP32 WROOM/WROVER**, **ESP32-S2**, **ESP32-C3**, **ESP32-C6** și **Seeed XIAO**), senzorul **HLK-LD2450** și un ecran IPS **ST7789 (320×240)**. Detectează și urmărește simultan până la 3 persoane în timp real, afișând poziția 2D, distanța, viteza și direcția de mers la ~35 FPS, plus telemetrie opțională **Wi-Fi UDP la 10 Hz**.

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

## 1. Caracteristici principale

- **Suport Multi-ESP32 (Dual-Core și Single-Core pe FreeRTOS):**
  - **Dual-Core (ESP32-S3 / ESP32):** **Core 0** citește continuu radarul pe UART la 256.000 baud și rulează filtrele cinematice, iar **Core 1** desenează interfața la ~35 FPS, controlează LED-ul RGB și preia comenzile din Serial / Wi-Fi.
  - **Single-Core (ESP32-C3 / S2 / C6):** Trece automat pe task-uri cooperative (`CONFIG_FREERTOS_UNICORE`), fără să modifici nimic în cod.
  - Sincronizare rapidă și sigură prin spinlock hardware (`portENTER_CRITICAL`) și pauză cooperativă la configurarea senzorului.
- **Telemetrie Wi-Fi UDP la 10 Hz și control de la distanță (pe plăcile cu PSRAM):**
  - Trimite pachete JSON compacte la 10 Hz (`{"c":1,"r":6,"f":"ECHILIBRAT","t":[[x,y,speed],...]}`) pe UDP (`:5555`) și ascultă comenzi simple (`Z/G/A/M/S/R`) pe UDP (`:5556`).
  - E complet opțional prin `#if __has_include("wifi_secrets.h")` — dacă nu pui datele de Wi-Fi sau compilezi pentru o placă fără PSRAM, merge clasic pe USB serial.
- **Afișaj grafic la ~35 FPS (Double-Buffering în RAM):**
  - Comunicare SPI hardware la **40 MHz** cu randare completă în memorie (`GFXcanvas16`) înainte de afișare, fără pâlpâire pe ecran.
  - Tabelă de offset-uri precalculată (LUT) pentru inelele de distanță și rotație vectorială 2D directă pentru săgețile de viteză.
  - Două scări de vizualizare comutabile din mers: **CQB Zoom (3m)** pentru spații înguste și **Normal (6m)**.
- **Filtrare avansată și urmărire cinematică 2D:**
  - **Filtru Anti-Ghost:** Confirmare multi-cadru, protecție la salturi fizic imposibile și limitarea unghiului conului util (90° / 110° / 120°) pentru tăierea reflexiilor din pereții laterali.
  - **Stabilizare la birou (Anti-Centroid Hopping):** Când o persoană stă pe scaun și mișcă doar mâna sau mouse-ul, punctul rămâne ancorat pe trunchi fără să sară între piept și braț.
  - **Persistență peste ciclul respirator (Hold 3.8s):** Păstrează țintele statice pe ecran în timpul pauzelor dintre respirații (`[HLD]`), estompând treptat conturul pe măsură ce semnalul se învechește.
  - **Vectori de viteză și dâră de mișcare (Trails):** Fiecare țintă are săgeată de direcție scalată după viteză și o urmă vizuală care se stinge treptat în spate.
- **Indicator optic de proximitate (NeoPixel WS2812):**
  - Își schimbă culoarea continuu în funcție de distanța până la cea mai apropiată persoană:
    - Sub 1m: Roșu (apropiere mare)
    - 1m – 2m: Portocaliu
    - 2m – 3.5m: Galben / Verde
    - 3.5m – 5m: Cyan
    - Peste 5m: Albastru
    - Senzor deconectat: Roșu pulsant (efect de breathing când senzorul nu răspunde)

---

## 2. Conexiuni Hardware (Pinout)

### Conexiune Ecran ST7789 (320x240 SPI)
| Pin Ecran ST7789 | Pin ESP32-S3 | Funcție |
| :--- | :--- | :--- |
| **GND** | GND | Masă comună |
| **VCC** | 3.3V / 5V | Alimentare |
| **SCL** | GPIO 12 | SPI Clock (SCLK) |
| **SDA** | GPIO 11 | SPI Data (MOSI) |
| **RES** | GPIO 8 | Reset ecran |
| **DC**  | GPIO 9 | Data / Command |
| **CS**  | GPIO 10 | Chip Select |
| **BLK** | 3.3V (sau lăsat liber) | Backlight |

### Conexiune Radar HLK-LD2450
| Pin LD2450 | Pin ESP32-S3 | Funcție |
| :--- | :--- | :--- |
| **VCC** | 5V | Alimentare 5V |
| **GND** | GND | Masă comună |
| **TX**  | GPIO 4 | Radar TX -> ESP32 RX (256.000 baud) |
| **RX**  | GPIO 5 | Radar RX <- ESP32 TX (256.000 baud) |

### Rezumat Pinout Multi-ESP32 (`include/config.h`)

| Mediu PlatformIO | Placă / Cip | PSRAM + Wi-Fi | TFT (`MOSI / SCLK / CS / DC / RST`) | Radar (`RX / TX`) | NeoPixel |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `esp32-s3-devkitc-1` | ESP32-S3 DevKitC-1 (N8R8 / N16R8) | Da (8 MB OPI) | `11 / 12 / 10 / 9 / 8` | `4 / 5` | GPIO 48 |
| `esp32-s3-no-psram` | ESP32-S3 (fără PSRAM) | Nu (doar USB) | `11 / 12 / 10 / 9 / 8` | `4 / 5` | GPIO 48 |
| `esp32-wrover` | ESP32-WROVER (4 MB PSRAM) | Da (4 MB) | `23 / 18 / 5 / 16 / 17` | `25 / 26` | Nu |
| `esp32-classic` | ESP32 WROOM / DevKit V1 | Nu (doar USB) | `23 / 18 / 5 / 16 / 17` | `25 / 26` | Nu |
| `esp32-s2` | ESP32-S2 Saola-1 | Nu (doar USB) | `11 / 12 / 10 / 9 / 8` | `18 / 17` | Nu |
| `esp32-c3` | ESP32-C3 DevKitM-1 | Nu (doar USB) | `6 / 4 / 7 / 2 / 3` | `20 / 21` | Nu |
| `xiao-esp32s3` | Seeed XIAO ESP32-S3 | Da (8 MB OPI) | `9 / 7 / 4 / 3 / 2` | `44 / 43` | Nu |
| `xiao-esp32c3` | Seeed XIAO ESP32-C3 | Nu (doar USB) | `10 / 8 / 5 / 4 / 3` | `20 / 21` | Nu |
| `esp32-c6` | ESP32-C6 DevKitC-1* | Nu (doar USB) | `19 / 21 / 18 / 22 / 23` | `4 / 5` | Nu |

*\*`esp32-c6` are nevoie de Arduino-ESP32 3.x / `pioarduino`.*

---

## 3. Structura Proiectului

```text
Lynceus/
├── CAD/                  # Fișiere 3D pentru carcasă: STL (pentru printare) și STEP (ansamblul complet)
├── docs/img/             # Randări 3D ale carcasei, bannerul și GIF-ul demo live
├── include/
│   ├── config.h          # Toate setările hardware, pini, culori și praguri de filtrare
│   ├── radar_types.h     # Structurile de date pentru ținte și starea partajată
│   ├── ld2450.h          # Clasa radarului și definițiile trackerului intern
│   ├── display.h                # Managerul grafic pentru ecranul TFT ST7789
│   ├── proximity_led.h          # Modulul de control pentru LED-ul RGB NeoPixel
│   ├── wifi_telemetry.h         # Telemetrie opțională Wi-Fi UDP 10 Hz și comenzi remote
│   └── wifi_secrets.h.example   # Model pentru datele de Wi-Fi și IP-ul PC-ului (copiază ca wifi_secrets.h)
├── src/
│   ├── ld2450.cpp               # Decodare pachete 30 bytes, task FreeRTOS și filtre cinematice
│   ├── display.cpp              # Desenare canvas, inele LUT, săgeți și telemetrie HUD
│   ├── proximity_led.cpp        # Calculul culorii LED-ului în funcție de distanță
│   ├── wifi_telemetry.cpp       # Trimitere JSON pe UDP la 10 Hz și primire comenzi
│   └── main.cpp                 # Inițializare, bucla de afișare și comenzi Serial / UDP
├── platformio.ini               # Configurația PlatformIO (9 medii pentru plăci ESP32)
├── LICENSE               # Licența MIT
├── README.md             # Documentația în limba engleză
└── README_RO.md          # Documentația în limba română
```

---

## 4. Comenzi Serial Monitor (Interactive)

Poți deschide consola Serial la viteza **115200 baud** și tasta următoarele comenzi în timp real:

| Tastă | Acțiune |
| :---: | :--- |
| **A** | Schimbă modul de acuratețe (`NORMAL` -> `PRECIZIE` -> `RAPID`) |
| **G** | Schimbă filtrul anti-reflexii (`ECHILIBRAT` -> `AGRESIV` -> `OPRIT / RAW`) |
| **M** | Activează modul Multi-Target (urmărește până la 3 persoane simultan) |
| **S** | Activează modul Single-Target (urmărește doar cea mai puternică țintă) |
| **V** | Interoghează versiunea de firmware a modulului radar |
| **F** | Resetare la setările din fabrică ale senzorului |
| **R** | Repornire software (reboot) a senzorului |
| **O** | Rotește afișajul ecranului cu 180° |
| **Z** | Comută scara de vizualizare (Zoom 3m <-> Normal 6m) |
| **?** | Afișează lista de ajutor cu toate comenzile |

---

## 5. Compilare, Încărcare și Wi-Fi (PlatformIO)

Din terminal sau din bara de jos din VS Code / PlatformIO:

```bash
# Compilare ținta principală (ESP32-S3 cu 8 MB OPI PSRAM + Wi-Fi)
pio run

# Încărcare pe placa ESP32-S3
pio run -t upload

# Compilare / încărcare pentru altă placă ESP32
pio run -e esp32-s3-no-psram -t upload
pio run -e esp32-classic -t upload
pio run -e esp32-wrover -t upload
pio run -e esp32-s2 -t upload
pio run -e esp32-c3 -t upload
pio run -e xiao-esp32s3 -t upload
pio run -e xiao-esp32c3 -t upload
```

### Telemetrie Wi-Fi UDP la 10 Hz (opțional, pe plăcile cu PSRAM)
1. Copiază `include/wifi_secrets.h.example` în `include/wifi_secrets.h` (e în `.gitignore`) și completează rețeaua Wi-Fi de **2.4 GHz**, parola și IP-ul laptopului (`PANOPTES_HOST_IP`).
2. Încarcă un mediu cu PSRAM (`esp32-s3-devkitc-1`, `esp32-wrover` sau `xiao-esp32s3`).
3. Radarul trimite JSON la 10 Hz pe UDP `:5555` și ascultă comenzi (`Z/G/A/M/S/R`) pe UDP `:5556`.

---

## 6. Listă de Componente (Bill of Materials - BOM)

Costul total al componentelor hardware este în jur de **150–180 lei (~30–35 €)**:

| Piesă | Model / Specificație | Preț estimat |
| :--- | :--- | :---: |
| **Microcontroller** | ESP32-S3 DevKit (N16R8 recomandat) | ~30 lei |
| **Senzor Radar mmWave** | Hi-Link HLK-LD2450 (24 GHz FMCW) | ~40 lei |
| **Afișaj Grafic** | ST7789 2.0" / 2.4" IPS (320x240, SPI) | ~25 lei |
| **Sursă de Alimentare** | 18650 Battery Shield V8 (Dual Slot) | ~20 lei |
| **Acumulatori** | 2× Celule Li-Ion 18650 (~3000–3300 mAh) | ~40 lei |
| **Carcasă 3D** | Filament (~180g) | ~15 lei |
| **Feronerie** | Șuruburi M2 / M2.5 | ~5 lei |

---

## 7. Carcasă & Printare 3D (Fișiere CAD)

Fișierele pregătite de pus direct în slicer se găsesc în [`CAD/STL/`](CAD/STL/):

* **`mainBody.stl`** — Corpul principal în care stau plăcile și suportul pentru baterii.
* **`Screen.stl`** — Rama de sus pentru ecran, înclinată ergonomic ca să vezi bine display-ul când ții dispozitivul în mână.
* **`Front.stl` & `FrontOuter.stl`** — Fața carcasei și masca de protecție pentru antena radarului.
* **`button.stl`** — Butonul mecanic de pe lateral.
* **[`Lynceus.step`](CAD/Lynceus.step)** — Ansamblul complet în format STEP (aflat în folderul [`CAD/`](CAD/)), dacă vrei să-i aduci modificări sau să schimbi cote în CAD (Fusion 360, SolidWorks, Onshape etc.).

**Compatibilitate plăci în carcasă:**
* **Se potrivește la fix:** `ESP32-S3 DevKitC-1` (cu sau fără PSRAM) — `mainBody.stl` a fost făcut exact pe dimensiunile și decupajul lui USB.
* **Încap în interior (cu bandă dublu-adezivă sau un mic adaptor):** `Seeed XIAO ESP32-S3 / C3` (sunt mult mai mici) și majoritatea plăcilor standard `ESP32 DevKit V1 / S2 / C3 / C6`, dar decupajul USB și găurile de prindere pot diferi puțin.
* **Nu încape:** placa mare oficială `ESP-WROVER-KIT` (folosește în schimb un modul compact ESP32-WROVER format DevKit). Dacă vrei prinderi exacte pentru altă placă, poți ajusta direct [`Lynceus.step`](CAD/Lynceus.step).

**Câteva recomandări pentru printare:**
* **Strat:** 0.20 mm e arhisuficient.
* **Pereți (Walls):** pune minim 3–4 pereți ca să aibă șuruburile în ce să muște fără să crape plasticul.
* **Infill:** cam 20–25% (merge foarte bine Gyroid sau Grid).
* **Material:** iese foarte bine din PLA clasic. Dacă vrei ceva mai rezistent la soare și trântit pe afară, PETG sau ASA sunt alegeri și mai bune.

---

## 8. Credite & Modele CAD de Referință

Pentru proiectarea carcasei (toleranțe, decupaj USB, fixări pe distanțiere și unghi de vizualizare radar), au fost folosite ca referință dimensională următoarele modele din comunitatea GrabCAD:
- **Modul ESP32-S3:** [ESP32-S3-WROOM-1](https://grabcad.com/library/esp32-s3-wroom-1-1)
- **Senzor radar mmWave:** [HLK-LD2450 24G Human Presence Sensor](https://grabcad.com/library/hlk-ld2450-24g-human-presence-sensor-millimeter-wave-radar-module-1)
- **Shield alimentare 18650:** [18650 Battery Shield V8](https://grabcad.com/library/18650-battery-shield-v8_enclosure_r2-1)

---

*Lynceus MK-I — Proiect open-source de radar portabil 24 GHz pe ESP32-S3.*

<h1 align="center">Peltier-Based Water Distillation System</h1>

<p align="center"><img src="docs/images/readme/banner.svg" width="100%" alt="Animated cutaway: dirty water is boiled, condenses on a Peltier-cooled 42 degree roof and collects as clean water"></p>

<p align="center">
  <img src="https://img.shields.io/badge/Arduino%20Mega-00979D?style=for-the-badge&logo=arduino&logoColor=white" alt="Arduino Mega 2560">
  <img src="https://img.shields.io/badge/ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/Firebase-FFCA28?style=for-the-badge&logo=firebase&logoColor=black" alt="Firebase">
  <img src="https://img.shields.io/badge/Unity-222222?style=for-the-badge&logo=unity&logoColor=white" alt="Unity">
  <img src="https://img.shields.io/badge/SolidWorks-D52B1E?style=for-the-badge" alt="SolidWorks">
  <img src="https://img.shields.io/badge/MATLAB%20%2F%20Simulink-0076A8?style=for-the-badge" alt="MATLAB">
</p>

<p align="center">
  <a href="#demo"><b>Demo</b></a> ·
  <a href="#how-it-works"><b>How it works</b></a> ·
  <a href="#results"><b>Results</b></a> ·
  <a href="#engineering"><b>Engineering</b></a> ·
  <a href="#getting-started"><b>Build it</b></a> ·
  <a href="#citation"><b>Cite</b></a>
</p>

A working prototype that turns contaminated water into distilled water without chemicals or filters. A 400 W heater boils the feed, a thermoelectric (Peltier) cooled roof condenses the vapour, and RFID cards control who can draw the clean water. Sensors track water quality throughout and stream it to a live Unity dashboard.

<p align="center"><img src="docs/images/readme/key-results.svg" width="100%" alt="92% lower TDS in the live demo, pH from 3.51 to 7.0, 3.1 mL per minute measured output, telemetry every 2 seconds"></p>

<table>
  <tr>
    <td width="39%" align="center"><img src="docs/images/prototype/prototype-full.jpg" width="100%" alt="Fabricated prototype with twin Peltier heat sinks, tank-cleaning arm and control panel"><br><b>The finished prototype</b></td>
    <td width="61%" align="center"><img src="docs/images/results/unity-dashboard-live.png" width="100%" alt="Unity dashboard with live tank levels, temperatures, TDS, pH and turbidity"><br><b>The live Unity dashboard</b></td>
  </tr>
</table>

## Demo

### Watch the full walkthrough (2 min)

<p align="center"><a href="https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/00-full-walkthrough.mp4"><img src="docs/images/readme/full-walkthrough-poster.jpg" width="100%" alt="Play the full demo video: from dirty water to clean water in 10 steps"></a></p>

All 10 steps in one video: test the dirty water, fill, boil, condense, collect, test again, monitor live, tap a card, dispense and clean. It has on-screen captions and no sound.

### Quick look

<table>
  <tr>
    <td align="center" width="20%"><img src="docs/gifs/dirty-to-processing.gif" width="135" alt="Feed pump filling the boiling bowl"><br><b>1. Fill</b><br>Feed pump runs</td>
    <td align="center" width="20%"><img src="docs/gifs/distillate-output.gif" width="135" alt="Distilled water dripping from the outlet into a beaker"><br><b>2. Distil</b><br>Clean water drips out</td>
    <td align="center" width="20%"><img src="docs/gifs/rfid-dispense.gif" width="135" alt="RFID card tap on the reader"><br><b>3. Tap</b><br>RFID card accepted</td>
    <td align="center" width="20%"><img src="docs/gifs/clean-water-dispense.gif" width="135" alt="Distilled water dispensing into a beaker"><br><b>4. Dispense</b><br>6-second dose</td>
    <td align="center" width="20%"><img src="docs/gifs/tank-cleaning.gif" width="135" alt="Motorised brush cleaning the bowl"><br><b>5. Clean</b><br>Motorised brush</td>
  </tr>
</table>

The original clips are in the [video index](#video-index).

## How it works

<p align="center"><img src="docs/images/readme/architecture.svg" width="100%" alt="System architecture: water path from dirty tank to user, Arduino Mega control with sensors and relays, and ESP32 to Firebase to Unity and Google Sheets"></p>

1. **Fill.** When the dirty-water tank has water and the processing tank is low, the dirty-water pump runs.
2. **Boil.** The heater runs until the processing water passes the temperature threshold (80 °C in firmware; about 84–86 °C was observed in operation).
3. **Condense.** The Peltier modules switch on and steam condenses on the cold, insulated inclined roof. Gravity carries the distillate to the clean-water tank.
4. **Monitor.** TDS, turbidity, pH, three tank levels and the temperatures are shown on a 20×4 LCD and streamed to the cloud every 2 s.
5. **Dispense.** An authorised RFID card triggers a fixed 6-second dose. An unknown card is refused.
6. **Clean.** After all registered users have drawn water, the system stops feeding, heating and cooling, and sounds a buzzer until the tank is cleaned and the system is reset.

<details>
<summary><b>Control logic flowchart</b></summary>

Control logic of the final Arduino Mega firmware. The three branches are checked on every pass of the main loop:

```mermaid
flowchart TD
    A([Start]) --> B[Read levels, temperatures<br/>and water quality]
    B --> C{Processing tank<br/>above level threshold?}
    C -- No --> D{Dirty water<br/>available?}
    D -- Yes --> E[Feed pump ON]
    D -- No --> F[Feed pump OFF]
    C -- Yes --> G{Water above 80 °C?}
    G -- No --> H[Heater ON<br/>Peltier OFF]
    G -- Yes --> I[Heater OFF<br/>Peltier ON]
    B --> J{RFID card scanned?}
    J -- Authorised --> K[Dispense clean water<br/>for 6 seconds]
    J -- Unknown --> L[Access denied]
    K --> M{All registered users<br/>served?}
    M -- Yes --> N[Clean Tank alarm<br/>distillation stopped]
    N -- Reset button --> A
    M -- No --> B
    B --> O[Every 2 s: send data to ESP32<br/>Firebase, Unity, Google Sheets]
```

</details>

<details>
<summary><b>Block diagram</b></summary>

<p align="center"><img src="docs/images/diagrams/block-diagram.png" width="65%" alt="Block diagram"></p>

</details>

<details>
<summary><b>Original design flowchart</b> (Blynk-based, from the planning stage)</summary>

<p align="center"><img src="docs/images/diagrams/flowchart.png" width="80%" alt="Original design flowchart"></p>

</details>

## Results

<p align="center"><img src="docs/images/readme/tds-results.svg" width="85%" alt="TDS before and after: live demo 430.66 to 31-34 ppm, salt water 349 to 29, mud water 122 to 107"></p>

- **Measured:** 50 mL in 16 min = **3.125 mL/min (≈ 0.052 g/s)**, about **1.5 L per 8-hour day**.
- **Theoretical ceiling:** ≈ 0.16 g/s. The gap comes mostly from heat losses through the chamber walls and from the low COP of the Peltier modules (≈ 0.45) at large temperature differences.

<details>
<summary><b>Full water-quality measurements</b></summary>

**Live demo readings** from the on-board sensors ([video 02](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/02-dirty-water-readings.mp4), [video 03](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/03-clean-water-readings.mp4)):

| Sample | TDS (ppm) | pH | Processing temp | Peltier cold-side temp |
|---|---|---|---|---|
| Dirty feed water | **430.66** | **3.51** | 86.0 °C | 37.9 °C |
| Distilled output | **31.25 – 34.18** | **6.85 – 7.00** | 84.4 °C | 38.4 °C |

That is a **~92 % TDS reduction**, with pH brought into the WHO drinking range (6.5–8.5).

**Thesis test samples:**

| Sample | Stage | TDS (ppm) | pH | Turbidity (NTU)* |
|---|---|---|---|---|
| Mud water | Before | 122 | 4.95 | 18 |
| | After | 107 | 7.5 | 9 |
| Salt water | Before | 349 | 3.84 | −9.29 |
| | After | 29 | 6.1 | 11.43 |

\* *The low-cost analog turbidity sensor drifted. Its negative readings show an uncalibrated offset, so the turbidity values should be read as indicative only.*

</details>

<details>
<summary><b>Dashboard states: water available and not available</b></summary>

<p align="center">
  <img src="docs/images/results/unity-dashboard-live.png" width="48%" alt="Unity dashboard, water available">
  <img src="docs/images/results/unity-dashboard-water-not-available.png" width="48%" alt="Unity dashboard, water not available alert">
</p>

</details>

## Engineering

### Mechanical design

<p align="center">
  <img src="docs/images/cad/assembly-render.png" width="32%" alt="SolidWorks assembly render">
  <img src="docs/images/cad/exploded-view.png" width="20%" alt="Exploded view">
  <img src="docs/images/cad/isometric-render.png" width="32%" alt="Isometric render with Peltier pads">
</p>

<p align="center"><img src="docs/gifs/cad-assembly.gif" width="85%" alt="SolidWorks assembly animation"></p>

- **Processing chamber:** powder-coated steel body for insulation, with a stainless-steel boiling bowl and the heater underneath.
- **Condensation roof:** 1 mm aluminium inclined at **42°**, so the condensing area is larger and droplets run down to the collection side. The plate area is about 0.07 m².
- **Cooling:** two TEC1-12706 modules (12 V, 4–6 A) with 120 mm fan / heat-pipe sinks on the hot side. The cold side reached **−4.9 °C** in an open-air bench test.
- **Tanks:** transparent acrylic dirty-water and clean-water tanks, so the process is visible.
- **Cleaning mechanism:** a DC motor with a brush disc on a lead-screw / linear-rod carriage, lowered into the bowl and switched from the control panel.

SolidWorks parts and assemblies are in [`cad/solidworks/`](cad/solidworks). A short assembly animation is in [`media/videos/09-cad-assembly-animation.mp4`](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/09-cad-assembly-animation.mp4).

<details>
<summary><b>Fabrication photos</b></summary>

| | | |
|:---:|:---:|:---:|
| <img src="docs/images/prototype/body-and-tanks.jpg" width="260"><br>Body and acrylic tanks | <img src="docs/images/prototype/processing-tank-boiling-bowl.jpg" width="260"><br>Processing tank / boiling bowl | <img src="docs/images/prototype/peltier-condensation-roof.jpg" width="260"><br>Insulated condensation roof |
| <img src="docs/images/prototype/water-quality-sensors.jpg" width="260"><br>TDS, turbidity and pH probes | <img src="docs/images/prototype/sensor-interface-pcb.jpg" width="260"><br>Sensor interface board | <img src="docs/images/prototype/controller-pcb-mega-relays.jpg" width="260"><br>Mega controller and relays |
| <img src="docs/images/prototype/control-panel-wiring.jpg" width="260"><br>Bench integration | <img src="docs/images/prototype/tank-cleaning-mechanism.jpg" width="260"><br>Tank-cleaning mechanism | <img src="docs/images/prototype/lcd-front-panel.png" width="260"><br>Front-panel LCD |
| <img src="docs/images/prototype/peltier-cold-side-test.png" width="200"><br>Peltier cold-side bench test | <img src="docs/images/prototype/lcd-fyp2-readings.jpg" width="260"><br>FYP-II LCD readings | <img src="docs/images/cad/heatsink-render.png" width="260"><br>Heat-sink CAD model |

</details>

### Electronics

The full schematic, drawn in EasyEDA, covers float/level sensing, three DS18B20 sensors, two TDS/turbidity/pH channels, the 4-channel and 2-channel relay outputs, the RFID reader, the 20×4 I²C LCD, the ESP32 link and a 12 V → 9 V / 5 V LM2596 power stage.

<p align="center"><img src="docs/images/diagrams/schematic.png" width="95%" alt="Full EasyEDA schematic"></p>

### Modelling and simulation

First-order energy balances sized the heater and the condenser. Simulink models then gave the transient behaviour.

| Quantity | Model | Value |
|---|---|---|
| Sensible heat, 1 kg water 25 → 100 °C | $Q = m c_w \Delta T = 1 \times 4180 \times 75$ | 313.5 kJ |
| Time to boil (400 W, η = 0.9) | $t = Q / (\eta P)$ | ≈ 871 s (14.5 min) |
| Evaporation rate | $\dot m_{evap} = \eta P / L_v = 360 / 2.26\times10^6$ | ≈ 0.159 g/s |
| Condensation capacity of the roof | $Q = h A \Delta T = 80 \times 0.0434 \times 104.9$ | ≈ 364 W → 0.161 g/s |
| Peltier cold side (measured) | bench test | −4.9 °C |

<p align="center">
  <img src="docs/images/results/rate-of-evaporation-vs-time.png" width="32%" alt="Rate of evaporation vs time">
  <img src="docs/images/results/mass-evaporated-vs-time.png" width="32%" alt="Mass evaporated vs time">
  <img src="docs/images/results/rate-of-condensation-vs-time.png" width="32%" alt="Rate of condensation vs time">
</p>
<p align="center">
  <img src="docs/images/results/mass-condensed-vs-time.png" width="32%" alt="Mass condensed vs time">
  <img src="docs/images/results/experimental-vs-calculated-vs-literature.png" width="32%" alt="Experimental vs calculated vs literature yield">
</p>

The raw data and OriginLab projects are in [`analysis/`](analysis).

### Parts and cost

The complete prototype cost about **PKR 96k–108k**.

<details>
<summary><b>Parts list with prices</b></summary>

| Part | Qty | Price (PKR) |
|---|:---:|---:|
| **Control and IoT** |  |  |
| Arduino Mega 2560 | 1 | 4,000 |
| ESP32 | 1 | 1,350 |
| 4-channel relay module | 1 | 400 |
| 2-channel relay module | 1 | 300 |
| LCD 20×4 with I²C driver | 1 | 1,800 |
| MFRC522 RFID module | 1 | 650 |
| RFID cards | 4 | 400 |
| LM2596 buck converter | 2 | 900 |
| **Sensors** |  |  |
| pH sensor | 1 | 7,500 |
| TDS sensor | 1 | 3,000 |
| Turbidity sensor | 1 | 2,500 |
| Float / level sensors† | 3 | 2,400 |
| DS18B20 temperature sensor | 3 | 1,050 |
| **Thermal and mechanical** |  |  |
| Peltier modules with heat sinks | 1 set | 7,500 |
| Resistive heating element, 400 W | 1 | 3,500 |
| Cleaning mechanism (motor and brush) | 1 | 8,000 |
| Water pumps | – | 1,200 |
| Processing tank metalwork* | – | 15,000 |
| Wooden base* | – | 2,000 |
| Connectors, resistors, transistors, etc.* | – | 3,500 |
| Welding, labour and travel* | – | 20,000–25,000 |
| **Sum of listed items** | | **86,950–91,950** |

\* *Estimated.* Prices are from the 2024–25 build in Pakistan. The project thesis gives a total of about PKR 96k–108k, which is higher than the items it lists. You will also need a 12 V DC supply (10 A or more), which is not priced here.

† The price is misprinted in the thesis ("2,40000"); it is read here as PKR 2,400.

</details>

## Getting started

See [`firmware/README.md`](firmware/README.md) for libraries, pin maps, the UART packet format and flashing steps. The parts are listed under [Parts and cost](#parts-and-cost). In short:

1. Flash `firmware/arduino-mega-controller` to an Arduino Mega 2560.
2. Copy `secrets.example.h` → `secrets.h` in `firmware/esp32-firebase-bridge/...`, add your Firebase and Wi-Fi details, then flash the ESP32.
3. Wire Mega `TX2/RX2` to ESP32 `RX2/TX2` with a 5 V → 3.3 V level shifter on the Mega TX line, and connect the grounds.
4. Optionally, paste `cloud/google-apps-script/firebase_to_sheets.gs` into a Google Sheet and add a time-driven trigger.

<details>
<summary><b>Repository structure</b></summary>

```
├── firmware/
│   ├── arduino-mega-controller/     # Main controller: sensing, relays, RFID, LCD, UART packet
│   ├── esp32-firebase-bridge/       # UART → Firebase RTDB uploader (credentials in secrets.h)
│   └── legacy-fyp2-esp32-blynk/     # Earlier single-ESP32 + Blynk prototype (FYP-II)
├── cloud/google-apps-script/        # Firebase → Google Sheets data logger
├── cad/solidworks/                  # SolidWorks parts and assemblies (+ heat-sink model)
├── diagrams/visio/                  # Editable block diagram and flowcharts (.vsdx)
├── analysis/                        # Simulation data (CSV) and OriginLab projects (.opju)
├── docs/images/                     # Photos, diagrams, CAD renders, result graphs
├── docs/gifs/                       # README demo animations
└── media/videos/                    # Full-length demo videos
```

</details>

## Limitations and future work

*For researchers building on this work:*

- **Energy efficiency.** Resistive boiling plus thermoelectric condensation is energy-intensive. Heat recovery (pre-heating the feed with the Peltier hot side) and better chamber insulation are the most direct improvements.
- **Mud-water TDS.** It fell only slightly (122 → 107 ppm), which points to droplet carry-over or splashing reaching the condensate path. A demister or baffle and gentler boiling should help.
- **Sensor calibration.** The turbidity and pH channels need temperature compensation and multi-point calibration. Some readings were taken on hot water.
- **Scaling.** More Peltier modules, a larger condensing area, or a hybrid with passive radiative cooling.
- **Power.** Solar PV with MPPT and battery management, for off-grid sites.
- **Automation.** A fully automatic cleaning cycle, microbial / heavy-metal sensing, and a mobile app with alerts and predictive maintenance.
- **Field validation.** Long-duration trials and user studies in the target communities.

## Video index

| # | Video | Shows |
|---|---|---|
| 00 | [**full-walkthrough**](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/00-full-walkthrough.mp4) | **Complete captioned walkthrough of all 10 steps (2 min)** |
| 01 | [dirty-to-processing-tank](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/01-dirty-to-processing-tank.mp4) | Feed pump filling the boiling bowl |
| 02 | [dirty-water-readings](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/02-dirty-water-readings.mp4) | LCD: TDS 430.66 ppm, pH 3.51, temperatures |
| 03 | [clean-water-readings](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/03-clean-water-readings.mp4) | LCD: TDS ≈ 31–34 ppm, pH 6.85–7.00 |
| 04 | [rfid-card-access](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/04-rfid-card-access.mp4) | Card tap → "Dispensing Water for 6 Seconds" → "Dispense Done" |
| 05 | [rfid-dispense-to-customer](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/05-rfid-dispense-to-customer.mp4) | Distilled water dispensed into a beaker |
| 06 | [semi-automatic-tank-cleaning](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/06-semi-automatic-tank-cleaning.mp4) | Lead-screw brush cleaning the boiling bowl |
| 07 | [fyp2-prototype-walkthrough](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/07-fyp2-prototype-walkthrough.mp4) | FYP-II prototype: chamber, electronics, Peltier sinks |
| 08 | [fyp2-lcd-temperature-readings](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/08-fyp2-lcd-temperature-readings.mp4) | FYP-II LCD readings |
| 09 | [cad-assembly-animation](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/09-cad-assembly-animation.mp4) | SolidWorks assembly animation |
| 10 | [distillate-output](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/10-distillate-output.mp4) | Distilled water dripping from the outlet into a beaker |
| 11 | [peltier-cold-side-test](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/11-peltier-cold-side-test.mp4) | Bench test of a TEC1-12706 module's cold side |
| 12 | [fyp2-rough-body-setup](https://cdn.jsdelivr.net/gh/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-@main/media/videos/12-fyp2-rough-body-setup.mp4) | Early FYP-II body, heat sinks and electronics |

## Citation

If this work helps your research, please cite it (see [`CITATION.cff`](CITATION.cff)):

```bibtex
@misc{rubbani2025peltier,
  title  = {Design and Fabrication of a Peltier-Based Water Distillation System (Prototype)},
  author = {Rubbani, Muhammad Mubeen and Abdullah, Muhammad and Abdullah, Salahuddin Muhammad},
  year   = {2025},
  note   = {BE Mechatronics Final Year Project, Air University, Islamabad},
  url    = {https://github.com/Mubeen220/PELTIER-BASED-WATER-DISTILLATION-SYSTEM-PROTOTYPE-}
}
```

The project supports UN SDG 6 (Clean Water and Sanitation), SDG 7 (Affordable and Clean Energy), SDG 12 (Responsible Consumption and Production) and SDG 13 (Climate Action).

## Team

**Muhammad Mubeen Rubbani** ([@Mubeen220](https://github.com/Mubeen220), major contributor) with Muhammad Abdullah and Salahuddin Muhammad Abdullah. Supervised by Dr. Imran Shah, Air University, Islamabad.

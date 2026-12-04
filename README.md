# MassMatrix — Wireless Motorsport Corner Weight System

**MassMatrix** is a custom, fully wireless 4-corner scale and vehicle setup system designed for motorsport applications (Formula, GT, Endurance/WEC). 

It provides real-time static vertical wheel load ($F_z$) measurements, cross-weight percentages, front/rear and left/right weight distribution, and Center of Gravity (CoG) calculations without the clutter of paddock cabling.

## Sender firmware (PlatformIO)

Each `ESP32_LTES_Sender_HCP1` through `ESP32_LTES_Sender_HCP4` folder is an independent PlatformIO project. Open a sender folder in VS Code or build/upload it from the repository root:

```powershell
pio run -d ESP32_LTES_Sender_HCP1
pio run -t upload -d ESP32_LTES_Sender_HCP1
```

Replace `HCP1` with `HCP2`, `HCP3`, or `HCP4` to work with another sender. The projects target a generic ESP32 Dev Module (`esp32dev`); HCP1 uses the HX711 library from `C:\Users\mozar\Documents\Arduino\libraries`. HCP2-HCP4 retain their original ESP-NOW test payload (`id`, `x`, `y`), which does not match the receiver's load-cell packet format.

---

## System Architecture

The system relies on a distributed network of **5 independent ESP32 microcontrollers** communicating over a low-latency, peer-to-peer **ESP-NOW** wireless protocol:

* **4x Load Cell Nodes (Corner Pads — FL, FR, RL, RR):** 
  Each scale pad operates as an autonomous battery-powered node. It reads the local load cell bridge via a high-precision 24-bit ADC, applies digital filtering and temperature/calibration compensation, and transmits real-time force data ($F_z$) wirelessly.
* **1x Master Display & Telemetry Unit (Pit Wall / Handheld):** 
  Acts as the central receiver and user interface. It aggregates incoming packets from all four corner nodes, computes vehicle balance metrics in real time, renders the setup dashboard on an integrated display, and handles tare/calibration commands across the network.

```text
  [ FL Pad (ESP32) ] ──┐
  [ FR Pad (ESP32) ] ──┼──( ESP-NOW Wireless Mesh )──> [ Master Display Unit (ESP32) ]
  [ RL Pad (ESP32) ] ──┤                                      ├── Real-time Balance UI
  [ RR Pad (ESP32) ] ──┘                                      └── Tare / Calibration Sync

# Fz-Lab — Wireless Motorsport Corner Weight System

**Fz-Lab** is a custom, fully wireless 4-corner scale and vehicle setup system designed for motorsport applications (Formula, GT, Endurance/WEC). 

Built completely from scratch—both hardware and firmware—it provides real-time vertical wheel load ($F_z$) measurements, cross-weight percentages, front/rear and left/right weight distribution, and Center of Gravity (CoG) calculations without the clutter of paddock cabling.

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
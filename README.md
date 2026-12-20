# Wearable Fall-Detection System

**Three-stage free-fall → impact → lie-still detector on raw MPU-6050 data, with a wearer-cancel window before alerting.**

[![Compile firmware](https://github.com/GSKverse/bme-04-mpu6050-fall-detection/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/bme-04-mpu6050-fall-detection/actions/workflows/compile.yml) ![Biomedical](https://img.shields.io/badge/Biomedical-project-b91c1c) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![C++](https://img.shields.io/badge/-C%2B%2B-00599C) ![IMU](https://img.shields.io/badge/-IMU-7c3aed) ![I2C](https://img.shields.io/badge/-I2C-1f2937) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

![System architecture](docs/architecture.svg)

## Overview

Falls are a leading cause of injury in older adults, and time on the floor afterwards worsens the
outcome. This wearable reads a 6-axis MPU-6050 **directly over I²C** (registers, no library) at
100 Hz and runs a **three-stage state machine**: a free-fall phase, a high-g impact within 1 s,
then a check that the wearer is **lying still in a changed orientation**. Requiring all three stages
sharply reduces false alarms from sitting down hard or dropping the device. A 15 s cancel
window lets the wearer stop a false alarm before an alert is sent.

### Key features

- Register-level MPU-6050 driver (±8 g, ±500 °/s, 44 Hz DLPF)
- Signal vector magnitude |a| at 100 Hz
- Free-fall < 0.4 g (≥ 60 ms) → impact > 2.5 g → posture change > 60°
- Gravity-vector reference tracked while upright
- 15 s wearer-cancel window
- ALERT hook for GSM / Bluetooth notification

## Signals

![Animated signal view](docs/signals.svg)

## How it works

**Signal vector magnitude:** $|a| = \sqrt{a_x^2 + a_y^2 + a_z^2}$ is 1 g at rest regardless of
orientation, approaches 0 g in free fall and spikes on impact.

**Orientation change:** the angle between the current gravity vector and the upright reference,
$\theta = \cos^{-1}\frac{\vec a \cdot \vec a_{ref}}{|\vec a||\vec a_{ref}|}$, exceeds 60° when a
person ends up lying down.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> IMPACT_WAIT: |a| < 0.4 g for 60 ms
    IMPACT_WAIT --> STILL_CHECK: |a| > 2.5 g within 1 s
    IMPACT_WAIT --> IDLE: timeout
    STILL_CHECK --> ALARM: tilt > 60° and still for 2 s
    STILL_CHECK --> IDLE: normal movement
    ALARM --> IDLE: wearer cancels
    ALARM --> IDLE: 15 s → send ALERT
```

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | Arduino Nano / Uno | Controller |
| 1 | MPU-6050 (GY-521) | 6-axis IMU |
| 1 | Buzzer + LED | Alarm |
| 1 | Push button | Cancel |
| 1 | LiPo + charger | Wearable power |

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `5V` | MPU-6050 | VCC |
| `GND` | MPU-6050 | GND |
| `A4` | MPU-6050 | SDA |
| `A5` | MPU-6050 | SCL |
| `D2` | UI | Cancel btn |
| `D6` | UI | Buzzer |
| `D13` | UI | LED |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/fall_detection/fall_detection.ino`](firmware/fall_detection/fall_detection.ino) | Arduino Uno (ATmega328P) | flash 11668 B (36%), RAM 491 B (24%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno firmware/fall_detection
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
time_ms,acc_g,gyro_dps,stage
20450,0.21,140.2,1
20500,3.42,310.8,3
23100,1.01,2.1,4
ALERT: FALL DETECTED - NO RESPONSE
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Simulated falls | Drop onto a mattress with the sensor on a dummy, 20 trials | ≥ 18 detected |
| Daily activities | Sit, lie down, walk, stairs, 30 min | Zero alarms |
| Cancel | Trigger, then press cancel | No ALERT sent |

## Safety & limitations

**Not a medical device.** This is an educational prototype. It has not been validated against clinical standards (e.g., IEC 60601, ISO 80601) and must not be used for diagnosis, monitoring or treatment decisions. Thresholds are illustrative; real fall detectors are validated on large labelled datasets.

## Roadmap

- [ ] SIM800L SMS with GPS location
- [ ] Train a small classifier on recorded fall data (TinyML)

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/signals.svg
docs/wiring.svg
firmware/fall_detection/fall_detection.ino
```

---

**BME-04 · Biomedical Electronics** — ⬅️ Previous: [Non-Contact IR Thermometer with Fever Screening](https://github.com/GSKverse/bme-03-ir-thermometer-fever-screening) · 🏠 [All projects](https://github.com/GSKverse) · Next: [EMG Muscle Monitor & Myoelectric Gripper](https://github.com/GSKverse/bme-05-emg-myoelectric-gripper) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>

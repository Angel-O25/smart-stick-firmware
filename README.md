# Smart Stick AI — ESP32 Firmware

Firmware for the ESP32-DEVKIT-V1 sensor hub of the Smart Stick AI assistive device.
Handles all real-time sensor reading, alert logic, and reports data to the Raspberry Pi 5 over SPI.

---

## Hardware

| Component | Model |
|---|---|
| Microcontroller | ESP32-DEVKIT-V1 |
| LiDAR | TFmini-S |
| Ultrasonic (bottom) | HC-SR04 |
| Ultrasonic (overhead) | HC-SR04 |
| GPS | NEO-6M (HW-248 breakout) |
| IMU | *(removed — not used)* |
| Vibration motor | ERM coin motor, 5V via ULN2003 |
| Buzzer | Active buzzer, 5V via ULN2003 |
| Motor driver | ULN2003APG |
| SOS button | Momentary push button, active low |

---

## Pin Assignment

| Signal | GPIO |
|---|---|
| LiDAR RX (UART2) | 16 |
| LiDAR TX (UART2) | 17 |
| GPS RX (UART1) | 27 |
| GPS TX (UART1) | 14 |
| Ultrasonic bottom TRIG | 26 |
| Ultrasonic bottom ECHO | 25 |
| Ultrasonic overhead TRIG | 32 |
| Ultrasonic overhead ECHO | 34 |
| Vibration motor (ULN2003 1B) | 12 |
| Buzzer (ULN2003 2B) | 33 |
| SOS button | 15 |
| SPI MOSI | 23 |
| SPI MISO | 19 |
| SPI SCLK | 18 |
| SPI CS | 5 |
| SPI IRQ (to RPi GPIO23) | 4 |

### ULN2003 Wiring
```
ESP32 GPIO12 → ULN2003 pin 1B → pin 1C → Vibration motor (-)
ESP32 GPIO33 → ULN2003 pin 2B → pin 2C → Buzzer (-)
Motor (+) / Buzzer (+) → 5V
ULN2003 pin 9 (COM) → 5V
ULN2003 pin 8 (E)   → GND
ESP32 GND → RPi GND  ← shared ground, required
```

### GPS Wiring
```
NEO-6M VCC → 5V  (HW-248 breakout has onboard 3.3V regulator)
NEO-6M GND → GND
NEO-6M TX  → ESP32 GPIO27
NEO-6M RX  → ESP32 GPIO14
```

---

## Features

### LiDAR → Vibration Motor
TFmini-S reads forward-facing obstacles. Distance maps linearly to vibration pulse interval:
- Above 100cm → no vibration
- 100cm → slowest pulse (900ms gap)
- 20cm and below → fastest pulse (80ms gap)

### Bottom Ultrasonic → Buzzer (drop/stair detection)
HC-SR04 faces downward along the cane angle. Uses a rolling baseline to track flat ground.
Triggers when the floor suddenly drops more than 25cm below baseline (stairs, curbs, drop-offs).

Alert pattern: **3 short beeps** repeating every 600ms.

Buzzer finishes its current burst before stopping — no abrupt mid-beep cutoff.

### Overhead Ultrasonic → Buzzer (overhead obstacle detection)
HC-SR04 points upward. Triggers when an object is detected within 80cm.

Alert pattern: **2 long beeps** repeating every 800ms. Distinct from drop pattern so the user can tell them apart.

### SOS Button
Hold for **2 seconds** to activate. Hold again for 2 seconds to deactivate. Acts as a toggle.

While active: plays **SOS morse code** (· · · — — — · · ·) on the buzzer continuously.
SOS takes priority over all other buzzer patterns. Vibration motor continues operating normally during SOS.

### Buzzer Priority
```
SOS  >  Drop  >  Overhead  >  Off
```
SOS interrupts immediately. Drop/overhead finishes current burst before switching.

### Boot Calibration
On power-up, hold the cane at normal walking angle. Both ultrasonic sensors and the LiDAR average their first readings (3 second window, minimum 5 samples) to establish baselines. Calibration output is printed to Serial Monitor at 115200 baud.

### Rolling Baseline
While walking on flat ground, ultrasonic baselines update slowly (5% weight per reading) to track gradual terrain changes like slopes. Sudden drops are not absorbed into the baseline.

### SPI to Raspberry Pi
ESP32 acts as SPI slave. RPi polls at up to 50Hz. Each transfer sends a 16-byte packet to the RPi and receives a 4-byte command packet from the RPi.

**ESP32 → RPi packet (`esp_to_rpi_t`):**
| Field | Type | Description |
|---|---|---|
| lat | float | GPS latitude (0.0 if no fix) |
| lng | float | GPS longitude (0.0 if no fix) |
| lidar_dist | int16 | LiDAR distance in cm, -1 = no reading |
| sos_active | uint8 | 1 = SOS active |
| drop_detected | uint8 | 1 = drop confirmed |
| overhead_detected | uint8 | 1 = overhead obstacle confirmed |
| gps_valid | uint8 | 1 = GPS fix acquired |
| seq | uint8 | Rolling sequence number |

**RPi → ESP32 packet (`rpi_to_esp_t`):**
| Field | Type | Description |
|---|---|---|
| buzzer_cmd | uint8 | 0=off 1=drop 2=overhead 3=sos |
| vibrator_cmd | uint8 | 0=off 1=on |
| reserved | uint8[2] | padding |

---

## Project Structure

```
firmware/
├── platformio.ini
├── include/
│   ├── config.h          # All pin assignments and thresholds
│   ├── lidar.h
│   ├── ultrasonic.h      # Bottom and overhead sensors
│   ├── vibrator.h
│   ├── buzzer.h          # Mode-based: OFF / DROP / OVERHEAD / SOS
│   ├── gps.h
│   └── spi_comm.h        # SPI packet definitions
└── src/
    ├── main.cpp
    ├── lidar.cpp
    ├── ultrasonic.cpp
    ├── vibrator.cpp
    ├── buzzer.cpp
    ├── gps.cpp
    └── spi_comm.cpp
```

---

## Setup

**Requirements:**
- [PlatformIO](https://platformio.org/) (VS Code extension recommended)
- ESP32 board package (installed automatically by PlatformIO)
- TinyGPSPlus (installed automatically via `lib_deps`)

**Build and flash:**
```bash
pio run --target upload
```

**Serial monitor (115200 baud):**
```bash
pio device monitor
```

---

## Tuning

All thresholds are in `include/config.h`. Key values:

| Constant | Default | Effect |
|---|---|---|
| `LIDAR_DIST_MAX_CM` | 100 | LiDAR detection range cutoff |
| `LIDAR_DIST_MIN_CM` | 20 | Distance at which vibration is fastest |
| `US_BOT_DROP_THRESHOLD_CM` | 25 | Floor drop required to trigger alert |
| `US_BOT_CONFIRM_HITS` | 4 | Readings needed to confirm drop (debounce) |
| `US_TOP_DIST_MAX_CM` | 80 | Overhead obstacle detection range |
| `VIB_INTERVAL_MIN` | 80ms | Fastest vibration gap |
| `VIB_INTERVAL_MAX` | 900ms | Slowest vibration gap |
| `SOS_HOLD_MS` | 2000ms | Button hold duration to toggle SOS |

---

## Serial Debug Output

While running, prints every 300ms:
```
LiDAR:85cm | BOT:17.2cm(base=17.1,drop=0) | TOP:60.0cm(base=-1.0,oh=0) | SOS=0 | GPS:NO-FIX(0.00000,0.00000)
```

GPS will show `NO-FIX` indoors. Take the device outside for 30–60 seconds to acquire a fix.

---

## Known Limitations

- TOP/BOT ultrasonic baseline shows `-1.0` until the sensor is physically connected and calibrated
- GPS cold start takes 30–60 seconds outdoors with clear sky view
- Ultrasonic sensors are affected by soft/angled surfaces (clothing, carpet) which may reduce echo strength and return -1

#pragma once

// ── LiDAR (TFmini-S on UART2) ──────────────────────────────────────────────
#define PIN_LIDAR_RX        16
#define PIN_LIDAR_TX        17
#define LIDAR_BAUD          115200

// ── GPS (NEO-6M on UART1) ───────────────────────────────────────────────────
#define PIN_GPS_RX          14
#define PIN_GPS_TX          27
#define GPS_BAUD            9600

// ── Ultrasonic bottom (drop detection) ──────────────────────────────────────
#define PIN_US_BOT_TRIG     26
#define PIN_US_BOT_ECHO     25

// ── Ultrasonic overhead (obstacle detection) ────────────────────────────────
#define PIN_US_TOP_TRIG     32
#define PIN_US_TOP_ECHO     34   // input-only pin, no onboard components

// ── Actuators ───────────────────────────────────────────────────────────────
#define PIN_VIBRATOR        12
#define PIN_BUZZER          33

// ── SOS Button (active low) ─────────────────────────────────────────────────
#define PIN_SOS_BTN         15
#define SOS_HOLD_MS         2000

// ── SPI Slave (to RPi) ──────────────────────────────────────────────────────
#define PIN_SPI_MOSI        23
#define PIN_SPI_MISO        19
#define PIN_SPI_SCLK        18
#define PIN_SPI_CS           5
#define PIN_ESP_IRQ          4

// ── LiDAR proximity thresholds ──────────────────────────────────────────────
#define LIDAR_DIST_MAX_CM   100
#define LIDAR_DIST_MIN_CM    20
#define LIDAR_STRENGTH_MIN  100

// ── Vibration timing ────────────────────────────────────────────────────────
#define VIB_PULSE_MS         80
#define VIB_INTERVAL_MAX    900
#define VIB_INTERVAL_MIN     80

// ── Ultrasonic bottom — drop detection ──────────────────────────────────────
#define US_BOT_DROP_THRESHOLD_CM  25
#define US_BOT_BASELINE_BAND_CM   15
#define US_BOT_CONFIRM_HITS        4  
#define US_MAX_DIST_CM           400
#define US_BOT_TRIGGER_DELAY_MS   60  

// ── Ultrasonic overhead — obstacle detection ─────────────────────────────────
#define US_TOP_DIST_MAX_CM        80
#define US_TOP_BASELINE_BAND_CM   15
#define US_TOP_CONFIRM_HITS        4
#define US_TOP_TRIGGER_DELAY_MS   60

// ── Buzzer drop pattern (3 short beeps) ─────────────────────────────────────
#define BUZZ_BEEP_MS            100
#define BUZZ_GAP_MS             100
#define BUZZ_BURST_COUNT          3
#define BUZZ_BURST_PERIOD_MS    600

// ── Buzzer overhead pattern (2 long beeps) ───────────────────────────────────
#define BUZZ_OVERHEAD_BEEP_MS   400
#define BUZZ_OVERHEAD_GAP_MS    200
#define BUZZ_OVERHEAD_COUNT       2
#define BUZZ_OVERHEAD_PERIOD_MS 800

// ── SOS Morse timing ─────────────────────────────────────────────────────────
#define MORSE_DIT_MS            100
#define MORSE_DAH_MS            300
#define MORSE_SYM_GAP_MS        100
#define MORSE_LETTER_GAP_MS     300
#define MORSE_WORD_GAP_MS       700

// ── Boot calibration ─────────────────────────────────────────────────────────
#define CAL_SAMPLES              30
#define CAL_WINDOW_MS          3000
#define CAL_MIN_SAMPLES           5
#define CAL_STRENGTH_MIN        100
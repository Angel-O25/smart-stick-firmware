#pragma once
#include <stdbool.h>
#include <stdint.h>

// ── SPI packet: ESP32 (slave) → RPi (master) ─────────────────────────────
// RPi reads this every poll cycle
#pragma pack(push, 1)
typedef struct {
    float   lat;            // GPS latitude  (0.0 if no fix)
    float   lng;            // GPS longitude (0.0 if no fix)
    int16_t lidar_dist;     // cm, -1 = no reading
    uint8_t sos_active;     // 1 = SOS on
    uint8_t drop_detected;  // 1 = bottom ultrasonic drop confirmed
    uint8_t overhead_detected; // 1 = overhead obstacle confirmed
    uint8_t gps_valid;      // 1 = fix acquired
    uint8_t seq;            // rolling sequence number
} esp_to_rpi_t;             // 16 bytes
#pragma pack(pop)

// ── SPI packet: RPi (master) → ESP32 (slave) ─────────────────────────────
// RPi writes commands here during same transfer
#pragma pack(push, 1)
typedef struct {
    uint8_t buzzer_cmd;     // 0=off 1=drop 2=overhead 3=sos (RPi override)
    uint8_t vibrator_cmd;   // 0=off 1=on (RPi override)
    uint8_t reserved[2];
} rpi_to_esp_t;             // 4 bytes
#pragma pack(pop)

#define SPI_TX_SIZE  sizeof(esp_to_rpi_t)
#define SPI_RX_SIZE  64   // fixed transfer size, padded

void spi_comm_init(void);
void spi_comm_update(const esp_to_rpi_t *pkt);   // push latest data
bool spi_comm_get_cmd(rpi_to_esp_t *cmd);         // check for RPi command
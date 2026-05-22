#include "lidar.h"
#include "config.h"
#include <Arduino.h>

#define HEADER     0x59
#define FRAME_SIZE 9

static HardwareSerial LidarSerial(2);
static uint8_t        ring[256];
static uint16_t       ring_head = 0;
static lidar_data_t   last_good = { -1, 0, 0.0f };

void lidar_init(void) {
    LidarSerial.begin(LIDAR_BAUD, SERIAL_8N1, PIN_LIDAR_RX, PIN_LIDAR_TX);
    while (LidarSerial.available()) LidarSerial.read();
}

static bool parse_frame(const uint8_t *f, lidar_data_t *out) {
    uint8_t cksum = 0;
    for (int i = 0; i < 8; i++) cksum += f[i];
    if (cksum != f[8]) return false;
    out->distance = (int16_t)(f[2] | (f[3] << 8));
    out->strength = (uint16_t)(f[4] | (f[5] << 8));
    uint16_t raw_t = (uint16_t)(f[6] | (f[7] << 8));
    out->temp = raw_t / 8.0f - 256.0f;
    return true;
}

bool lidar_read(lidar_data_t *out) {
    int avail = LidarSerial.available();
    while (avail-- > 0) {
        ring[ring_head & 0xFF] = LidarSerial.read();
        ring_head++;
    }

    uint16_t len = (ring_head > 256) ? 256 : ring_head;
    if (len < FRAME_SIZE) {
        *out = last_good;
        return last_good.distance >= 0;
    }

    uint8_t linear[256];
    for (uint16_t i = 0; i < len; i++)
        linear[i] = ring[(ring_head - len + i) & 0xFF];

    for (int i = (int)len - FRAME_SIZE; i >= 0; i--) {
        if (linear[i] == HEADER && linear[i + 1] == HEADER) {
            lidar_data_t tmp;
            if (parse_frame(&linear[i], &tmp)) {
                last_good = tmp;
                *out = last_good;
                return true;
            }
        }
    }

    *out = last_good;
    return last_good.distance >= 0;
}
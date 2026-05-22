#include "vibrator.h"
#include "config.h"
#include <Arduino.h>

static bool          vib_active   = false;
static unsigned long last_event   = 0;
static uint16_t      cur_interval = VIB_INTERVAL_MAX;

void vibrator_init(void) {
    pinMode(PIN_VIBRATOR, OUTPUT);
    digitalWrite(PIN_VIBRATOR, LOW);
}

static uint16_t dist_to_interval(int16_t dist_cm) {
    if (dist_cm <= LIDAR_DIST_MIN_CM) return VIB_INTERVAL_MIN;
    if (dist_cm >= LIDAR_DIST_MAX_CM) return VIB_INTERVAL_MAX;
    float t = (float)(dist_cm - LIDAR_DIST_MIN_CM) /
              (float)(LIDAR_DIST_MAX_CM - LIDAR_DIST_MIN_CM);
    return (uint16_t)(VIB_INTERVAL_MIN + t * (VIB_INTERVAL_MAX - VIB_INTERVAL_MIN));
}

void vibrator_update(int16_t dist_cm) {
    unsigned long now = millis();

    // No obstacle in range — ensure motor is off
    if (dist_cm < 0 || dist_cm > LIDAR_DIST_MAX_CM) {
        if (vib_active) {
            digitalWrite(PIN_VIBRATOR, LOW);
            vib_active = false;
        }
        return;
    }

    cur_interval = dist_to_interval(dist_cm);

    if (!vib_active) {
        // In OFF gap — start pulse when gap elapsed
        if (now - last_event >= cur_interval) {
            digitalWrite(PIN_VIBRATOR, HIGH);
            vib_active  = true;
            last_event  = now;
        }
    } else {
        // In ON pulse — end pulse when duration elapsed
        if (now - last_event >= VIB_PULSE_MS) {
            digitalWrite(PIN_VIBRATOR, LOW);
            vib_active = false;
            last_event = now;
        }
    }
}
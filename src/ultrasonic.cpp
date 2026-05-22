#include "ultrasonic.h"
#include "config.h"
#include <Arduino.h>

#define SOUND_SPEED  0.0343f
#define TIMEOUT_US   23200

// ── Generic single sensor read ────────────────────────────────────────────
static float read_sensor(uint8_t trig, uint8_t echo, uint8_t delay_ms) {
    // Wait for echo to settle — catches ghost echoes from previous pulse
    unsigned long wait = millis();
    while (digitalRead(echo) == HIGH) {
        if (millis() - wait > 30) return -1.0f;
    }
    delay(delay_ms);   // let previous echo fully dissipate

    digitalWrite(trig, LOW);
    delayMicroseconds(5);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);

    long dur = pulseIn(echo, HIGH, TIMEOUT_US);
    if (dur == 0) return -1.0f;
    float dist = (dur * SOUND_SPEED) / 2.0f;
    return (dist > US_MAX_DIST_CM) ? -1.0f : dist;
}

// ── Generic leaky debounce ────────────────────────────────────────────────
static bool leaky_update(float dist_cm, float &baseline,
                         int8_t &hits, uint8_t confirm,
                         float band, bool is_alert) {
    if (dist_cm < 0) {
        hits = max(0, (int)hits - 1);
        return hits >= confirm;
    }
    if (baseline < 0) {
        baseline = dist_cm;
        return false;
    }
    if (is_alert) {
        hits = min((int8_t)(confirm * 2), (int8_t)(hits + 1));
    } else {
        hits = max((int8_t)0, (int8_t)(hits - 1));
        if (fabsf(dist_cm - baseline) <= band)
            baseline = baseline * 0.95f + dist_cm * 0.05f;
    }
    return hits >= confirm;
}

// ── Bottom sensor ─────────────────────────────────────────────────────────
static float  bot_baseline = -1.0f;
static int8_t bot_hits     = 0;

void ultrasonic_bot_init(void) {
    pinMode(PIN_US_BOT_TRIG, OUTPUT);
    pinMode(PIN_US_BOT_ECHO, INPUT);
    digitalWrite(PIN_US_BOT_TRIG, LOW);
}

float ultrasonic_bot_read(void) {
    return read_sensor(PIN_US_BOT_TRIG, PIN_US_BOT_ECHO, US_BOT_TRIGGER_DELAY_MS);
}

void  ultrasonic_bot_set_baseline(float cm) { bot_baseline = cm; }
float ultrasonic_bot_get_baseline(void)     { return bot_baseline; }

bool ultrasonic_bot_update(float dist_cm) {
    bool is_drop = (bot_baseline >= 0) &&
                   (dist_cm > bot_baseline + US_BOT_DROP_THRESHOLD_CM);
    return leaky_update(dist_cm, bot_baseline, bot_hits,
                        US_BOT_CONFIRM_HITS, US_BOT_BASELINE_BAND_CM, is_drop);
}

// ── Overhead sensor ───────────────────────────────────────────────────────
static float  top_baseline = -1.0f;
static int8_t top_hits     = 0;

void ultrasonic_top_init(void) {
    pinMode(PIN_US_TOP_TRIG, OUTPUT);
    pinMode(PIN_US_TOP_ECHO, INPUT);
    digitalWrite(PIN_US_TOP_TRIG, LOW);
}

float ultrasonic_top_read(void) {
    return read_sensor(PIN_US_TOP_TRIG, PIN_US_TOP_ECHO, US_TOP_TRIGGER_DELAY_MS);
}

void  ultrasonic_top_set_baseline(float cm) { top_baseline = cm; }
float ultrasonic_top_get_baseline(void)     { return top_baseline; }

bool ultrasonic_top_update(float dist_cm) {
    bool is_obstacle = (dist_cm > 0 && dist_cm <= US_TOP_DIST_MAX_CM);
    return leaky_update(dist_cm, top_baseline, top_hits,
                        US_TOP_CONFIRM_HITS, US_TOP_BASELINE_BAND_CM, is_obstacle);
}
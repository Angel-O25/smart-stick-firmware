#include <Arduino.h>
#include "config.h"
#include "lidar.h"
#include "ultrasonic.h"
#include "vibrator.h"
#include "buzzer.h"
#include "gps.h"
#include "spi_comm.h"

// ── SOS button ────────────────────────────────────────────────────────────
static bool          sos_active     = false;
static bool          btn_held       = false;
static unsigned long btn_hold_start = 0;
static bool          btn_last       = HIGH;

static void sos_button_update() {
    bool btn_now = digitalRead(PIN_SOS_BTN);
    unsigned long now = millis();
    if (btn_last == HIGH && btn_now == LOW) {
        btn_held = true; btn_hold_start = now;
    }
    if (btn_held && btn_now == LOW && now - btn_hold_start >= SOS_HOLD_MS) {
        sos_active = !sos_active;
        btn_held   = false;
        Serial.printf("[SOS] %s\n", sos_active ? "ACTIVATED" : "DEACTIVATED");
    }
    if (btn_last == LOW && btn_now == HIGH) btn_held = false;
    btn_last = btn_now;
}

// ── Boot calibration ──────────────────────────────────────────────────────
static float calibrate_lidar() {
    Serial.println("[CAL] LiDAR...");
    long sum = 0; int count = 0;
    lidar_data_t ld;
    unsigned long start = millis();
    while (count < CAL_SAMPLES && millis() - start < CAL_WINDOW_MS) {
        if (lidar_read(&ld) && ld.distance > 0 && ld.strength >= CAL_STRENGTH_MIN) {
            sum += ld.distance; count++;
        }
        delay(40);
    }
    if (count < CAL_MIN_SAMPLES) {
        Serial.printf("[CAL] LiDAR: %d samples — ground filter off\n", count);
        return -1.0f;
    }
    float avg = (float)sum / count;
    Serial.printf("[CAL] LiDAR baseline: %.1f cm\n", avg);
    return avg;
}

static float calibrate_us(const char *label, float (*read_fn)()) {
    Serial.printf("[CAL] %s...\n", label);
    float sum = 0; int count = 0;
    unsigned long start = millis();
    while (count < CAL_SAMPLES && millis() - start < CAL_WINDOW_MS) {
        float d = read_fn();
        if (d > 0 && d < US_MAX_DIST_CM) { sum += d; count++; }
        delay(40);
    }
    if (count < CAL_MIN_SAMPLES) {
        Serial.printf("[CAL] %s: %d samples — using first valid\n", label, count);
        return -1.0f;
    }
    float avg = sum / count;
    Serial.printf("[CAL] %s baseline: %.1f cm\n", label, avg);
    return avg;
}

// ── LiDAR ground filter ───────────────────────────────────────────────────
static float lidar_ground_baseline = -1.0f;

static bool lidar_is_ground(int16_t dist) {
    if (lidar_ground_baseline < 0) return false;
    return abs(dist - (int16_t)lidar_ground_baseline) <= US_BOT_BASELINE_BAND_CM;
}

// ── Setup ─────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== Smart Stick booting ===");

    pinMode(PIN_SOS_BTN, INPUT_PULLUP);
    vibrator_init();
    buzzer_init();
    lidar_init();
    ultrasonic_bot_init();
    ultrasonic_top_init();
    gps_init();
    spi_comm_init();

    // Motor test pulse
    digitalWrite(PIN_VIBRATOR, HIGH); delay(300);
    digitalWrite(PIN_VIBRATOR, LOW);  delay(200);

    Serial.println("=== Calibrating (3s) — hold cane at normal angle ===");
    lidar_ground_baseline = calibrate_lidar();

    float bot_base = calibrate_us("Ultrasonic-BOT", ultrasonic_bot_read);
    if (bot_base > 0) ultrasonic_bot_set_baseline(bot_base);

    float top_base = calibrate_us("Ultrasonic-TOP", ultrasonic_top_read);
    if (top_base > 0) ultrasonic_top_set_baseline(top_base);

    Serial.println("=== Running ===");
}

// ── Loop ──────────────────────────────────────────────────────────────────
void loop() {
    sos_button_update();
    gps_update();

    // ── Read sensors ─────────────────────────────────────────────────────
    lidar_data_t ld;
    bool lidar_valid = lidar_read(&ld);

    float bot_dist = ultrasonic_bot_read();
    float top_dist = ultrasonic_top_read();

    // ── Alert logic ──────────────────────────────────────────────────────
    int16_t obstacle_dist = -1;
    if (lidar_valid && ld.distance > 0 &&
        ld.strength >= LIDAR_STRENGTH_MIN &&
        !lidar_is_ground(ld.distance) &&
        ld.distance <= LIDAR_DIST_MAX_CM) {
        obstacle_dist = ld.distance;
    }

    bool drop     = ultrasonic_bot_update(bot_dist);
    bool overhead = ultrasonic_top_update(top_dist);

    // ── Buzzer priority: SOS > drop > overhead > off ──────────────────────
    BuzzerMode buzz_mode = BUZZ_OFF;
    if      (sos_active) buzz_mode = BUZZ_SOS;
    else if (drop)       buzz_mode = BUZZ_DROP;
    else if (overhead)   buzz_mode = BUZZ_OVERHEAD;

    // ── Actuators ────────────────────────────────────────────────────────
    vibrator_update(obstacle_dist);
    buzzer_update(buzz_mode);

    // ── SPI packet to RPi ────────────────────────────────────────────────
    const gps_data_t *gps = gps_get();
    esp_to_rpi_t pkt      = {};
    pkt.lat               = gps->lat;
    pkt.lng               = gps->lng;
    pkt.lidar_dist        = lidar_valid ? ld.distance : -1;
    pkt.sos_active        = sos_active ? 1 : 0;
    pkt.drop_detected     = drop       ? 1 : 0;
    pkt.overhead_detected = overhead   ? 1 : 0;
    pkt.gps_valid         = gps->valid ? 1 : 0;
    static uint8_t seq    = 0;
    pkt.seq               = seq++;
    spi_comm_update(&pkt);

    // ── RPi command override ─────────────────────────────────────────────
    rpi_to_esp_t cmd;
    if (spi_comm_get_cmd(&cmd)) {
        Serial.printf("[SPI] RPi cmd — buzz:%d vib:%d\n",
                      cmd.buzzer_cmd, cmd.vibrator_cmd);
        if (cmd.buzzer_cmd > 0)
            buzzer_update((BuzzerMode)cmd.buzzer_cmd);
        if (cmd.vibrator_cmd == 1)      digitalWrite(PIN_VIBRATOR, HIGH);
        else if (cmd.vibrator_cmd == 0) digitalWrite(PIN_VIBRATOR, LOW);
    }

    // ── Serial debug (every 300ms) ───────────────────────────────────────
    static unsigned long last_log = 0;
    if (millis() - last_log >= 300) {
        last_log = millis();
        Serial.printf(
            "LiDAR:%dcm | BOT:%.1fcm(base=%.1f,drop=%d) | "
            "TOP:%.1fcm(base=%.1f,oh=%d) | SOS=%d | GPS:%s(%.5f,%.5f)\n",
            ld.distance,
            bot_dist, ultrasonic_bot_get_baseline(), drop,
            top_dist, ultrasonic_top_get_baseline(), overhead,
            sos_active,
            gps->valid ? "FIX" : "NO-FIX",
            gps->lat, gps->lng
        );
    }
}
#pragma once
#include <stdint.h>
#include <stdbool.h>

// ── Bottom ultrasonic (drop detection) ───────────────────────────────────────
void  ultrasonic_bot_init(void);
float ultrasonic_bot_read(void);
void  ultrasonic_bot_set_baseline(float cm);
bool  ultrasonic_bot_update(float dist_cm);
float ultrasonic_bot_get_baseline(void);

// ── Overhead ultrasonic (obstacle detection) ─────────────────────────────────
void  ultrasonic_top_init(void);
float ultrasonic_top_read(void);
void  ultrasonic_top_set_baseline(float cm);
bool  ultrasonic_top_update(float dist_cm);
float ultrasonic_top_get_baseline(void);
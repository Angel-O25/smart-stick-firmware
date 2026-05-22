#include "buzzer.h"
#include "config.h"
#include <Arduino.h>

// ── Morse SOS sequence ────────────────────────────────────────────────────
struct MorseStep { uint16_t dur_ms; bool on; };
static const MorseStep SOS_SEQ[] = {
    { MORSE_DIT_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DIT_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DIT_MS,        true  },
    { MORSE_LETTER_GAP_MS, false },
    { MORSE_DAH_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DAH_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DAH_MS,        true  },
    { MORSE_LETTER_GAP_MS, false },
    { MORSE_DIT_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DIT_MS,        true  },
    { MORSE_SYM_GAP_MS,    false },
    { MORSE_DIT_MS,        true  },
    { MORSE_WORD_GAP_MS,   false },
};
static const uint8_t SOS_LEN = sizeof(SOS_SEQ) / sizeof(SOS_SEQ[0]);

// ── State ─────────────────────────────────────────────────────────────────
static BuzzerMode    cur_mode      = BUZZ_OFF;
static BuzzerMode    requested     = BUZZ_OFF;  // what main() wants
static bool          finishing     = false;      // finishing current burst before stopping
static unsigned long tmr           = 0;
static uint8_t       sos_step      = 0;
static uint8_t       beep_count    = 0;

enum SubState { ST_BEEP, ST_GAP, ST_PAUSE };
static SubState sub = ST_BEEP;

static void hw_off()   { digitalWrite(PIN_BUZZER, LOW);  }
static void hw_on()    { digitalWrite(PIN_BUZZER, HIGH); }

static void start_mode(BuzzerMode m) {
    cur_mode   = m;
    finishing  = false;
    beep_count = 0;
    sub        = ST_BEEP;
    sos_step   = 0;
    tmr        = millis();
    if (m == BUZZ_OFF) { hw_off(); return; }
    if (m == BUZZ_SOS) { hw_on(); return; }   // SOS starts mid-sequence fine
    hw_on();   // drop/overhead: start first beep immediately
}

void buzzer_init(void) {
    pinMode(PIN_BUZZER, OUTPUT);
    hw_off();
}

void buzzer_update(BuzzerMode mode) {
    unsigned long now = millis();
    requested = mode;

    // ── SOS always interrupts everything immediately ───────────────────────
    if (mode == BUZZ_SOS && cur_mode != BUZZ_SOS) {
        start_mode(BUZZ_SOS);
    }

    // ── SOS turned off — stop immediately ────────────────────────────────
    if (cur_mode == BUZZ_SOS && mode != BUZZ_SOS) {
        start_mode(BUZZ_OFF);
        return;
    }

    // ── SOS running ──────────────────────────────────────────────────────
    if (cur_mode == BUZZ_SOS) {
        if (now - tmr >= SOS_SEQ[sos_step].dur_ms) {
            sos_step = (sos_step + 1) % SOS_LEN;
            digitalWrite(PIN_BUZZER, SOS_SEQ[sos_step].on ? HIGH : LOW);
            tmr = now;
        }
        return;
    }

    // ── New alert requested while idle ───────────────────────────────────
    if (cur_mode == BUZZ_OFF && mode != BUZZ_OFF) {
        start_mode(mode);
        return;
    }

    // ── Mode changed (drop ↔ overhead) — finish current burst first ───────
    if (cur_mode != BUZZ_OFF && mode != cur_mode && mode != BUZZ_OFF) {
        finishing = true;   // after this burst, switch to new mode
    }

    // ── Alert cleared — finish current burst then stop ────────────────────
    if (cur_mode != BUZZ_OFF && mode == BUZZ_OFF) {
        finishing = true;   // let burst complete, then go idle
    }

    if (cur_mode == BUZZ_OFF) return;

    // ── Run drop / overhead burst state machine ───────────────────────────
    uint16_t beep_ms   = (cur_mode == BUZZ_DROP) ? BUZZ_BEEP_MS          : BUZZ_OVERHEAD_BEEP_MS;
    uint16_t gap_ms    = (cur_mode == BUZZ_DROP) ? BUZZ_GAP_MS           : BUZZ_OVERHEAD_GAP_MS;
    uint8_t  max_beeps = (cur_mode == BUZZ_DROP) ? BUZZ_BURST_COUNT       : BUZZ_OVERHEAD_COUNT;
    uint16_t period_ms = (cur_mode == BUZZ_DROP) ? BUZZ_BURST_PERIOD_MS   : BUZZ_OVERHEAD_PERIOD_MS;

    switch (sub) {
        case ST_BEEP:
            if (now - tmr >= beep_ms) {
                hw_off();
                beep_count++;
                sub = ST_GAP; tmr = now;
            }
            break;

        case ST_GAP:
            if (now - tmr >= gap_ms) {
                if (beep_count < max_beeps) {
                    hw_on();
                    sub = ST_BEEP; tmr = now;
                } else {
                    // Burst complete
                    sub = ST_PAUSE; tmr = now;
                }
            }
            break;

        case ST_PAUSE:
            if (now - tmr >= period_ms) {
                if (finishing) {
                    // Burst finished — now apply the pending mode change
                    start_mode(requested);
                } else {
                    // Repeat burst
                    beep_count = 0;
                    hw_on();
                    sub = ST_BEEP; tmr = now;
                }
            }
            break;
    }
}
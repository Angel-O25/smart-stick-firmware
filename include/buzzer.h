#pragma once
#include <stdbool.h>

typedef enum {
    BUZZ_OFF      = 0,
    BUZZ_DROP     = 1,   // 3 short beeps
    BUZZ_OVERHEAD = 2,   // 2 long beeps
    BUZZ_SOS      = 3,   // morse SOS
} BuzzerMode;

void buzzer_init(void);

// mode determines what plays; SOS always wins over drop/overhead
void buzzer_update(BuzzerMode mode);
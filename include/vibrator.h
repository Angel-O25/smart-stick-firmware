#pragma once
#include <stdint.h>

void vibrator_init(void);

// Call every loop with obstacle distance (-1 = no obstacle).
// Handles all non-blocking pulse timing internally.
void vibrator_update(int16_t dist_cm);
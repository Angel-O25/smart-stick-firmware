#pragma once
#include <stdbool.h>

typedef struct {
    float lat;
    float lng;
    bool  valid;
} gps_data_t;

void             gps_init(void);
void             gps_update(void);      // call every loop — non-blocking
const gps_data_t* gps_get(void);
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int16_t  distance;   // cm, -1 = no valid reading
    uint16_t strength;   // signal strength
    float    temp;       // °C
} lidar_data_t;

void lidar_init(void);
bool lidar_read(lidar_data_t *out);
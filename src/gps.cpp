#include "gps.h"
#include "config.h"
#include <Arduino.h>
#include <TinyGPSPlus.h>

static HardwareSerial GpsSerial(1);
static TinyGPSPlus    gps_parser;
static gps_data_t     gps_data = { 0.0f, 0.0f, false };

void gps_init(void) {
    GpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
    Serial.println("[GPS] UART1 initialized — waiting for fix...");
}

void gps_update(void) {
    while (GpsSerial.available()) {
        char c = GpsSerial.read();
        if (gps_parser.encode(c)) {
            if (gps_parser.location.isValid() && gps_parser.location.isUpdated()) {
                gps_data.lat   = (float)gps_parser.location.lat();
                gps_data.lng   = (float)gps_parser.location.lng();
                gps_data.valid = true;
                Serial.printf("[GPS] Fix: %.6f, %.6f  sats=%d\n",
                              gps_data.lat, gps_data.lng,
                              gps_parser.satellites.value());
            }
        }
    }
}

const gps_data_t* gps_get(void) { return &gps_data; }
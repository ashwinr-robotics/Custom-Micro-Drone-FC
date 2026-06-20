#pragma once
#include <Adafruit_NeoPixel.h>
#include "config.h"

static Adafruit_NeoPixel _pixel(1, PIN_LED_WS2812, NEO_GRB + NEO_KHZ800);

enum DroneStatus {
    STATUS_DISCONNECTED, // RED
    STATUS_LINKED,       // BLUE
    STATUS_FLYING        // WHITE
};

inline void led_init() {
    delay(500);
    _pixel.begin();
    _pixel.clear();
    _pixel.setBrightness(150);   
    _pixel.setPixelColor(0, _pixel.Color(255, 0, 0)); 
    _pixel.show();
}

inline void led_set(DroneStatus s) {
    switch (s) {
        case STATUS_DISCONNECTED: _pixel.setPixelColor(0, _pixel.Color(255, 0, 0)); break;
        case STATUS_LINKED:       _pixel.setPixelColor(0, _pixel.Color(0, 0, 255)); break;
        case STATUS_FLYING:       _pixel.setPixelColor(0, _pixel.Color(200, 200, 200)); break;
    }
    _pixel.show();
}
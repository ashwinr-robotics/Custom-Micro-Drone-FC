#include <Arduino.h>
#include "config.h"

DroneState        gState;
SemaphoreHandle_t gStateMutex;

extern void core0_task(void *param);
extern void core1_task(void *param);

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    gStateMutex = xSemaphoreCreateMutex();
    if (gStateMutex == NULL) {
        while (true) delay(1000);
    }

    xTaskCreatePinnedToCore(core0_task, "Core0_Net", 20480, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(core1_task, "Core1_PID", 8192, NULL, 2, NULL, 1);
}

void loop() {
    delay(1000);
}
#pragma once
#include <Arduino.h>
#include "config.h"

inline void motors_init() {
    ledcSetup(0, PWM_FREQ, PWM_RESOLUTION);  
    ledcSetup(1, PWM_FREQ, PWM_RESOLUTION);  
    ledcSetup(2, PWM_FREQ, PWM_RESOLUTION);  
    ledcSetup(3, PWM_FREQ, PWM_RESOLUTION);  

    ledcAttachPin(PIN_MOTOR_FL, 0);
    ledcAttachPin(PIN_MOTOR_FR, 1);
    ledcAttachPin(PIN_MOTOR_BL, 2);
    ledcAttachPin(PIN_MOTOR_BR, 3);

    ledcWrite(0, PWM_IDLE);
    ledcWrite(1, PWM_IDLE);
    ledcWrite(2, PWM_IDLE);
    ledcWrite(3, PWM_IDLE);
}

inline void motors_kill() {
    ledcWrite(0, PWM_IDLE);
    ledcWrite(1, PWM_IDLE);
    ledcWrite(2, PWM_IDLE);
    ledcWrite(3, PWM_IDLE);
}

inline void motors_write(int fl, int fr, int bl, int br) {
    ledcWrite(0, constrain(fl, PWM_MIN, PWM_MAX));
    ledcWrite(1, constrain(fr, PWM_MIN, PWM_MAX));
    ledcWrite(2, constrain(bl, PWM_MIN, PWM_MAX));
    ledcWrite(3, constrain(br, PWM_MIN, PWM_MAX));
}
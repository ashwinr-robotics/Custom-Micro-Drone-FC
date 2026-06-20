#include <Arduino.h>
#include "config.h"
#include "pid.h"
#include "motors.h"
#include "led.h"

static PID pid_roll (PID_ROLL_KP,  PID_ROLL_KI,  PID_ROLL_KD,  500.0f);
static PID pid_pitch(PID_PITCH_KP, PID_PITCH_KI, PID_PITCH_KD, 500.0f);
static PID pid_yaw  (PID_YAW_KP,   PID_YAW_KI,   PID_YAW_KD,   500.0f);

static const TickType_t LOOP_TICKS = pdMS_TO_TICKS(4);

static inline int throttle_to_pwm(int pct) {
    return (int)((float)pct / 100.0f * PWM_MAX * 0.80f);
}

void core1_task(void *param) {
    motors_init();
    unsigned long prev_us = micros();

    for (;;) {
        TickType_t loop_start = xTaskGetTickCount();
        unsigned long now_us = micros();
        float dt = (now_us - prev_us) / 1e6f;
        if (dt <= 0.0001f) dt = 0.004f;
        prev_us = now_us;

        xSemaphoreTake(gStateMutex, portMAX_DELAY);
        bool  kill      = gState.kill_motors;
        float roll      = gState.roll;
        float pitch     = gState.pitch;
        float yaw_rate  = gState.yaw;      
        int   thr_pct   = gState.cmd_throttle;
        int   cmd_yaw   = gState.cmd_yaw;
        int   cmd_pitch = gState.cmd_pitch;
        int   cmd_roll  = gState.cmd_roll;
        bool  connected = gState.ws_connected;
        xSemaphoreGive(gStateMutex);

        if (fabsf(roll) > TILT_KILL_DEG || fabsf(pitch) > TILT_KILL_DEG) {
            xSemaphoreTake(gStateMutex, portMAX_DELAY);
            gState.kill_motors = true;
            xSemaphoreGive(gStateMutex);
            kill = true;
        }

        if (kill || thr_pct < THROTTLE_MIN_PCT) {
            motors_kill();
            pid_roll.reset();  
            pid_pitch.reset();
            pid_yaw.reset();

            if (!connected) led_set(STATUS_DISCONNECTED); 
            else if (kill)  led_set(STATUS_DISCONNECTED); 
            else            led_set(STATUS_LINKED);       

            vTaskDelayUntil(&loop_start, LOOP_TICKS);
            continue;
        }

        led_set(STATUS_FLYING); 

        float set_pitch = cmd_pitch * 0.20f;   
        float set_roll  = cmd_roll  * 0.20f;
        float set_yaw_rate = cmd_yaw  * 0.60f;

        float out_roll  = pid_roll.compute(set_roll,  roll,       dt);
        float out_pitch = pid_pitch.compute(set_pitch, pitch,      dt);
        float out_yaw   = pid_yaw.compute(set_yaw_rate, yaw_rate, dt);

        int base = throttle_to_pwm(thr_pct);

        int m_fl = base + (int)( out_roll - out_pitch - out_yaw);
        int m_fr = base + (int)(-out_roll - out_pitch + out_yaw);
        int m_bl = base + (int)( out_roll + out_pitch + out_yaw);
        int m_br = base + (int)(-out_roll + out_pitch - out_yaw);

        motors_write(m_fl, m_fr, m_bl, m_br);
        vTaskDelayUntil(&loop_start, LOOP_TICKS);
    }
}
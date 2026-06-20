#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#define PIN_I2C_SDA       5
#define PIN_I2C_SCL       6
#define PIN_LIDAR_RX      1   
#define PIN_LIDAR_TX      2   
#define PIN_MOTOR_FL      12  
#define PIN_MOTOR_FR      15  
#define PIN_MOTOR_BL      8   
#define PIN_MOTOR_BR      9   
#define PIN_LED_WS2812    21  

#define PWM_FREQ          20000   
#define PWM_RESOLUTION    10      
#define PWM_MIN           0
#define PWM_MAX           1023
#define PWM_IDLE          0

#define TILT_KILL_DEG     45.0f   
#define THROTTLE_MIN_PCT  10      
#define WS_TIMEOUT_MS     1000    

#define PID_ROLL_KP       1.50f
#define PID_ROLL_KI       0.02f
#define PID_ROLL_KD       0.30f
#define PID_PITCH_KP      1.50f
#define PID_PITCH_KI      0.02f
#define PID_PITCH_KD      0.30f
#define PID_YAW_KP        2.00f
#define PID_YAW_KI        0.00f
#define PID_YAW_KD        0.10f

#define COMP_ALPHA        0.98f   

#define WIFI_SSID         "Dhanapal_Boys_Drone"
#define WIFI_PASSWORD     ""           
#define DRONE_IP          "192.168.4.1"

#define LIDAR_OBSTACLE_CM 50    
#define LIDAR_BAUD        115200

struct DroneState {
    volatile float roll  = 0.0f;
    volatile float pitch = 0.0f;
    volatile float yaw   = 0.0f;   
    volatile float altitude_m = 0.0f;
    volatile int   lidar_cm  = 999;

    volatile int   cmd_throttle = 0; 
    volatile int   cmd_yaw      = 0; 
    volatile int   cmd_pitch    = 0; 
    volatile int   cmd_roll     = 0; 

    volatile bool  ws_connected  = false;
    volatile unsigned long last_ws_ms = 0;
    volatile bool  kill_motors   = true;

    volatile bool  mpu_available = false;
    volatile bool  bmp_available = false;
};

extern DroneState gState;
extern SemaphoreHandle_t gStateMutex;
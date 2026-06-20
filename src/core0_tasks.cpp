#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BMP3XX.h>
#include "config.h"
#include "led.h"
#include "webui.h" 

static Adafruit_MPU6050 mpu;
static Adafruit_BMP3XX  bmp;
static bool mpu_ok = false;
static bool bmp_ok = false;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

static float cf_roll  = 0.0f;
static float cf_pitch = 0.0f;
static float cf_yaw   = 0.0f;
static unsigned long cf_last_us = 0;
static float sea_level_hpa = 1013.25f;

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
        xSemaphoreTake(gStateMutex, portMAX_DELAY);
        gState.ws_connected = true;
        gState.last_ws_ms = millis();
        gState.kill_motors = false; 
        xSemaphoreGive(gStateMutex);
    } 
    else if (type == WS_EVT_DISCONNECT) {
        xSemaphoreTake(gStateMutex, portMAX_DELAY);
        gState.ws_connected = false;
        gState.kill_motors = true; 
        xSemaphoreGive(gStateMutex);
    } 
    else if (type == WS_EVT_DATA) {
        AwsFrameInfo *info = (AwsFrameInfo*)arg;
        if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
            data[len] = 0; 
            int t, y, p, r, k;
            if (sscanf((char*)data, "%d,%d,%d,%d,%d", &t, &y, &p, &r, &k) == 5) {
                xSemaphoreTake(gStateMutex, portMAX_DELAY);
                gState.last_ws_ms = millis();
                gState.cmd_throttle = t;
                gState.cmd_yaw      = y;
                gState.cmd_pitch    = p;
                gState.cmd_roll     = r;
                if (k == 1) gState.kill_motors = true;
                xSemaphoreGive(gStateMutex);
            }
        }
    }
}

static void sensors_init() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);
    if (mpu.begin()) {
        mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
        mpu.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
        mpu_ok = true;
    }
    if (bmp.begin_I2C()) {
        bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_4X);
        bmp.setPressureOversampling(BMP3_OVERSAMPLING_8X);
        bmp.setIIRFilterCoeff(BMP3_IIR_FILTER_COEFF_3);
        bmp.setOutputDataRate(BMP3_ODR_50_HZ);
        bmp_ok = true;
    }
    Serial1.begin(LIDAR_BAUD, SERIAL_8N1, PIN_LIDAR_RX, PIN_LIDAR_TX);
}

static void wifi_init() {
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send_P(200, "text/html", WEBUI_HTML);
    });
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);
    server.begin();
}

static int lidar_read_cm() {
    static uint8_t buf[9];
    static int idx = 0;
    while (Serial1.available()) {
        uint8_t b = Serial1.read();
        if (idx == 0 && b != 0x59) continue;
        if (idx == 1 && b != 0x59) { idx = 0; continue; }
        buf[idx++] = b;
        if (idx == 9) {
            idx = 0;
            uint8_t cs = 0;
            for (int i = 0; i < 8; i++) cs += buf[i];
            if (cs == buf[8]) return (int)(buf[2] | (buf[3] << 8));
        }
    }
    return -1;
}

void core0_task(void *param) {
    sensors_init();
    wifi_init();
    cf_last_us = micros();
    unsigned long last_telem_ms = 0;
    char telem_buf[128];

    for (;;) {
        ws.cleanupClients();
        unsigned long now_us = micros();
        float dt = (now_us - cf_last_us) / 1e6f;
        if (dt < 0.001f) dt = 0.001f;
        cf_last_us = now_us;

        if (mpu_ok) {
            sensors_event_t a, g, temp;
            mpu.getEvent(&a, &g, &temp);
            float acc_roll  = atan2f(a.acceleration.y, a.acceleration.z) * RAD_TO_DEG;
            float acc_pitch = atan2f(-a.acceleration.x, sqrtf(a.acceleration.y*a.acceleration.y + a.acceleration.z*a.acceleration.z)) * RAD_TO_DEG;
            cf_roll  = COMP_ALPHA * (cf_roll  + g.gyro.x * dt * RAD_TO_DEG) + (1.0f - COMP_ALPHA) * acc_roll;
            cf_pitch = COMP_ALPHA * (cf_pitch + g.gyro.y * dt * RAD_TO_DEG) + (1.0f - COMP_ALPHA) * acc_pitch;
            cf_yaw  += g.gyro.z * dt * RAD_TO_DEG;
        }

        float altitude = 0.0f;
        if (bmp_ok && bmp.performReading()) altitude = bmp.readAltitude(sea_level_hpa);
        int lidar = lidar_read_cm();

        xSemaphoreTake(gStateMutex, portMAX_DELAY);
        gState.roll       = cf_roll;
        gState.pitch      = cf_pitch;
        gState.yaw        = cf_yaw;
        gState.altitude_m = altitude;
        if (lidar > 0) gState.lidar_cm = lidar;

        if (gState.ws_connected && (millis() - gState.last_ws_ms) > WS_TIMEOUT_MS) {
            gState.kill_motors  = true;
            gState.ws_connected = false;
            led_set(STATUS_DISCONNECTED);
        }

        float t_roll  = gState.roll; float t_pitch = gState.pitch;
        float t_alt   = gState.altitude_m; int t_lidar = gState.lidar_cm;
        bool  t_conn  = gState.ws_connected;
        xSemaphoreGive(gStateMutex);

        if (t_conn && (millis() - last_telem_ms) > 50) {
            last_telem_ms = millis();
            snprintf(telem_buf, sizeof(telem_buf), "{\"roll\":%.1f,\"pitch\":%.1f,\"alt\":%.2f,\"lidar\":%d}", t_roll, t_pitch, t_alt, t_lidar);
            ws.textAll(telem_buf);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
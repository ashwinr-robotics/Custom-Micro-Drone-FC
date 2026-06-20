#pragma once
#include <Arduino.h>

class PID {
public:
    PID(float kp, float ki, float kd, float outLimit)
        : _kp(kp), _ki(ki), _kd(kd), _limit(outLimit), _integral(0), _prevError(0) {}

    float compute(float setpoint, float measurement, float dt) {
        if (dt <= 0.0f) return 0.0f;
        float error = setpoint - measurement;
        float p = _kp * error;

        _integral += error * dt;
        if (_ki > 0.0f) {
            _integral = constrain(_integral, -_limit / _ki, _limit / _ki);
        }
        float i = _ki * _integral;

        float d = _kd * (error - _prevError) / dt;
        _prevError = error;

        float out = p + i + d;
        return constrain(out, -_limit, _limit);
    }

    void reset() { _integral = 0; _prevError = 0; }
    void setGains(float kp, float ki, float kd) { _kp = kp; _ki = ki; _kd = kd; }

private:
    float _kp, _ki, _kd, _limit;
    float _integral, _prevError;
};
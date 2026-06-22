# Custom Micro Drone Flight Controller

A fully custom-built micro-drone Flight Control system with a custom-built Electronic Speed Controller — designed, coded, and assembled from scratch, with LiDAR-based obstacle avoidance and wall detection/repelling for autonomous indoor flight.

This project covers the complete stack: embedded firmware, IMU/barometer sensor input, custom motor control hardware, and real-time PID-based stabilization — built and flown as a working physical prototype, not a simulation.

## Highlights

- **Custom flight controller** — built from scratch on an **ESP32-S3 Zero**, no off-the-shelf FC board or existing firmware (e.g. Betaflight/ArduPilot) used
- **Sensor suite** — **MPU6050** (IMU) for orientation, **BMP388** (barometer) for altitude
- **LiDAR-based obstacle avoidance** — TF-Luna LiDAR used for real-time obstacle detection, wall detection, and wall-repelling behavior during flight
- **Custom-built ESCs** — designed in-house using **SS14 Schottky diodes** and **A09T MOSFETs**, driving 4x **8250 coreless motors**
- **Stabilization** — real-time **PID control loop** taking direct sensor input to stabilize flight
- **Full firmware** — written and flashed on the ESP32-S3, controlling sensor reads, PID computation, and motor output end-to-end


## Why This Project

Built to understand the full pipeline of autonomous flight from the ground up — raw sensor data, real-time control loops, custom power electronics, and physical flight behavior — rather than relying on existing flight controller firmware. Every layer, from the ESC circuit to the obstacle-avoidance logic, was designed and built independently.

```

## Status

Actively developed — open to feedback, collaboration, and freelance/project inquiries related to embedded systems, sensor integration, and robotics firmware.

## Contact

Ashwin | Robotics & Automation Engineering
LinkedIn - www.linkedin.com/in/ashwin-ramesh-b51647271
Email - ashwinr.offhandles@gmail.com
GitHub - ashwinr-robotics

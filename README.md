# Wall Follower Robot

A microcontroller-based autonomous mobile robot designed to navigate mazes and corridors by maintaining a constant distance from a wall using distance sensors and closed-loop motor control.

## Features
- **Wall Following Navigation:** Left-wall / right-wall tracking using front and side distance readings.
- **Obstacle Avoidance:** Automatic corner detection and 90-degree turn handling when a front wall is detected.
- **Smooth Motor Control:** PWM speed adjustment (or PID error correction) to keep the robot parallel to the wall.

## Hardware Components
- **Microcontroller:** ESP32 / Arduino
- **Distance Sensors:** Ultrasonic Sensors (HC-SR04) / IR Distance Sensors
- **Motor Driver:** L298N / TB6612FNG
- **Actuators:** 2x DC Gear Motors + Chassis & Battery Pack

## Repository Structure
```text
├── src/                # Main firmware / source code
├── docs/               # Wiring diagram and robot photos
└── README.md

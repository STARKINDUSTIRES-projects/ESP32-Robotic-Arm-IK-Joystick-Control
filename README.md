# 7-Servo Robotic Arm with Inverse Kinematics and Wireless Joystick Control

## Overview

This project is an ESP32-based robotic arm featuring inverse kinematics (IK), wireless joystick control, and a real-time web-based visualization interface.

The robotic arm uses seven servo motors to control its base, shoulder joints, elbow, wrist, and gripper mechanism.

An ESP32 hosts a Wi-Fi Access Point and an embedded web server, allowing users to control the robotic arm wirelessly through a browser without requiring a dedicated mobile application.

The system supports both manual joint control and Cartesian coordinate-based positioning using inverse kinematics.

## Key Features

- 7-servo robotic arm control using ESP32.
- Inverse Kinematics (IK) for end-effector positioning.
- Wireless control through ESP32 Wi-Fi Access Point.
- Dual virtual joystick interface.
- Cartesian X-Y coordinate control.
- Wrist pitch orientation control.
- Real-time 2D robotic arm visualization using SVG.
- Manual servo angle adjustment through web sliders.
- Workspace reachability detection.
- Smooth servo movement using non-blocking interpolation.
- HTTP-based communication between the web interface and ESP32.

## Hardware Requirements

- ESP32 development board.
- 7 servo motors.
- Robotic arm mechanical structure.
- External regulated servo power supply.
- Connecting wires.
- Common ground between ESP32 and servo power supply.

## Software Requirements

- Arduino IDE
- ESP32 Arduino Core
- ESP32Servo Library
- WiFi.h
- WebServer.h
- HTML, CSS and JavaScript

## Hardware Configuration

### Servo Pin Assignment

| Joint / Function | ESP32 GPIO |
|---|---|
| Finger Clamp | GPIO 23 |
| Finger Rotation | GPIO 22 |
| Wrist | GPIO 21 |
| Shoulder 2 | GPIO 19 |
| Elbow | GPIO 18 |
| Shoulder 1 | GPIO 5 |
| Base Rotation | GPIO 4 |

### Robotic Arm Dimensions

| Link | Length |
|---|---:|
| L1 – Shoulder to Elbow | 200 mm |
| L2 – Elbow to Wrist | 150 mm |
| L3 – Wrist to End Effector | 130 mm |

Total nominal link length: 480 mm.

## Images Of Half Completed 3-DoF Arm

<img width="1200" height="1600" alt="image" src="https://github.com/user-attachments/assets/000ae20e-206a-42eb-9652-7843cfe7baca" />
<img width="1200" height="1600" alt="image" src="https://github.com/user-attachments/assets/6fdb9cfd-6b6d-47b4-94eb-bf95b46126f2" />
<img width="1200" height="1600" alt="image" src="https://github.com/user-attachments/assets/7f700e56-bfae-41d2-ae23-45d58aa62f45" />
<img width="1200" height="1600" alt="image" src="https://github.com/user-attachments/assets/4a45c87c-bd9f-455a-a141-b4e3ca21fe14" />


## System Architecture

The project consists of three major subsystems:

### 1. Wireless Control Interface

The ESP32 creates a Wi-Fi Access Point. A browser connected to the ESP32 network can access the robotic arm control dashboard.

The interface contains two operating pages:

**Normal Mode**
- Joystick 1: Controls end-effector X-Y movement.
- Joystick 2: Controls wrist pitch and base rotation.
- Finger clamp slider.
- Finger rotation slider.

**Advanced Mode**
- Cartesian X-Y coordinate sliders.
- Wrist pitch angle adjustment.
- Base rotation control.
- Finger clamp and rotation controls.
- SVG-based robotic arm visualization.
- Workspace reachability indication.

### 2. Inverse Kinematics Engine

The inverse kinematics engine calculates the required joint angles from the desired end-effector coordinates.

The system uses a planar two-link inverse kinematics model with an additional wrist link.

Given:
- L1 = 200 mm
- L2 = 150 mm
- L3 = 130 mm
- X, Y = Target end-effector coordinates
- Theta = Desired wrist pitch angle

The wrist position is calculated as:

```text
Wrist X = X - L3 × cos(Theta)

Wrist Y = Y - L3 × sin(Theta)
```

The distance between the base joint and wrist position is:

```text
C = sqrt(Wrist X² + Wrist Y²)
```

The shoulder joint angle is calculated using:

```text
Alpha = atan2(Wrist Y, Wrist X)

Beta = acos((L1² + C² - L2²) / (2 × L1 × C))

Shoulder Angle = Alpha + Beta
```

The elbow angle is calculated using the cosine rule:

```text
Gamma = acos((L1² + L2² - C²) / (2 × L1 × L2))

Elbow Angle = 180° - Gamma
```

The wrist servo angle is calculated based on the desired end-effector orientation and the shoulder and elbow joint angles.

The controller also checks whether the requested position falls within the reachable workspace before updating the calculated joint targets.

### 3. Servo Motion Control

The system uses a non-blocking servo interpolation engine to achieve smoother movements.

Instead of directly jumping to the target angle, the controller gradually adjusts the current servo position towards the target position.

The update interval is configured to 10 ms, with a configurable movement increment of 2 degrees per update.

This allows the ESP32 to handle HTTP requests while continuously updating the servo positions.

## Communication Architecture

```text
       Mobile / Laptop Browser
                 |
                 | Wi-Fi
                 |
          ESP32 Access Point
                 |
           HTTP Web Server
                 |
          /set_arm API
                 |
       State & Target Updates
                 |
        Inverse Kinematics
                 |
       Servo Target Angles
                 |
       Motion Interpolation
                 |
          7 Servo Motors
```

## How to Use

1. Install the Arduino IDE.
2. Install the ESP32 board package.
3. Install the ESP32Servo library.
4. Open the Arduino sketch.
5. Select the correct ESP32 board and COM port.
6. Upload the firmware.
7. Power the robotic arm using a suitable external servo power supply.
8. Connect your laptop or mobile phone to the ESP32 Wi-Fi network.

Default Wi-Fi configuration:

```text
SSID: ESP32_Robot_Arm
Password: password123
```

9. Open the ESP32 IP address displayed in the Serial Monitor in your browser.
10. Use the joysticks or advanced controls to operate the robotic arm.

## Project Structure

```text
ESP32-Robotic-Arm/
│
├── ESP32_Robotic_Arm.ino
│
└── README.md
```

## Applications

- Robotic pick-and-place systems.
- Educational robotics.
- Embedded motion control.
- Cartesian coordinate-based manipulation.
- Wireless robotic arm operation.
- Human-machine interface development.

## Future Improvements

- Implement ROS 2 integration.
- Add MoveIt 2 motion planning.
- Integrate camera-based object detection.
- Develop autonomous pick-and-place functionality.
- Implement collision detection and joint-limit protection.
- Add inverse kinematics support for additional movement configurations.
- Integrate voice-based robotic arm control.
- Develop a 3D robotic arm visualization using RViz.

## Author

**Tamil Arasan B.**

Electronic Instrumentation and Control Engineering

Interested in Robotics, Embedded Systems, Control Engineering, and Autonomous Systems.

---

*This project represents my practical exploration of robotic kinematics, embedded motion control, wireless communication, and human-machine interface development.*

# IoT-Based Flood Monitoring and Early Warning System

## About the Project

This project is an IoT-based flood monitoring and early warning system developed using an ESP32. It monitors water levels, calculates the rate at which the water is rising, and estimates the time remaining before the danger level is reached.

The system also estimates the expected arrival time of flood water at three downstream locations and sends the monitoring data to a ThingSpeak cloud dashboard.

## Features

- Real-time water-level monitoring
- Ultrasonic distance measurement
- Independent warning and danger level detection
- Water-level rise-rate calculation
- Estimated time to reach the danger level
- Estimated flood arrival time for three downstream locations
- SAFE, WARNING and DANGER status indication
- LED and buzzer alerts
- Cloud monitoring using ThingSpeak

## Hardware Used

- ESP32 DevKit
- HC-SR04 Ultrasonic Sensor
- Two Digital Water-Level Probes
- Green, Yellow and Red LEDs
- Buzzer
- Breadboard
- Jumper Wires
- USB Power Supply

## Software and Tools

- Arduino IDE
- Embedded C/C++
- WiFi Library
- ThingSpeak Library
- ThingSpeak Cloud Platform

## How It Works

1. The HC-SR04 ultrasonic sensor measures the distance between the sensor and the water surface.
2. The ESP32 calculates the water level from the measured distance.
3. Two digital probes independently detect warning and danger water levels.
4. The system calculates the rate of water-level rise using previous readings.
5. It estimates the time remaining before the danger level is reached.
6. It calculates estimated arrival times for Village A, Village B and Village C.
7. LEDs indicate the current flood condition:
   - Green – SAFE
   - Yellow – WARNING
   - Red – DANGER
8. The buzzer sounds when the system enters the DANGER state.
9. The monitoring data is uploaded to ThingSpeak every 20 seconds.

## Pin Connections

| Component | ESP32 GPIO |
|---|---|
| HC-SR04 TRIG | GPIO 5 |
| HC-SR04 ECHO | GPIO 18 |
| Warning Level Probe | GPIO 33 |
| Danger Level Probe | GPIO 32 |
| Green LED | GPIO 2 |
| Yellow LED | GPIO 4 |
| Red LED | GPIO 27 |
| Buzzer | GPIO 13 |

## Prototype Configuration

- Prototype container height: 5 cm
- Warning level: 3 cm
- Danger level: 4 cm
- Demo rise rate: 0.20 cm/min
- Village A travel time: 10 minutes
- Village B travel time: 25 minutes
- Village C travel time: 45 minutes

*Note: These values are configured for the small-scale demonstration prototype.*

## Code

The ESP32 Arduino source code is available in the `code` folder.

Before uploading, configure your Wi-Fi credentials and ThingSpeak channel details in the code.


## Demo Video

Project demonstration video will be added here.

## Future Improvements

- SMS-based flood alerts
- Mobile application integration
- GPS-based location monitoring
- Integration with real river-level data
- Improved prediction using rainfall and weather data

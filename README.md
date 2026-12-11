# 🔥 Temperature & Fire Early Warning System

## Project Overview
This project is an Arduino-based safety system designed to monitor temperature and detect fire conditions. It provides an early warning through an alarm when potentially dangerous conditions are detected.

## Objectives
- Monitor surrounding temperature.
- Detect fire using a flame sensor.
- Provide an alert when abnormal conditions are detected.
- Demonstrate a simple, low-cost embedded safety system.

## Components Used
- Arduino Uno (ATmega328P)
- DS18B20 Temperature Sensor
- IR Flame Sensor
- Buzzer
- Connecting wires and supporting components

## Working Principle
The Arduino continuously reads temperature data from the temperature sensor and monitors the flame sensor output.

When the system detects a fire condition or temperature beyond the programmed threshold, it activates an alert through the buzzer.

## Technologies Used
- Embedded C / Arduino Programming
- Arduino IDE
- Arduino Uno

## Project Images
### Hardware Setup
![Hardware Setup](hardware.jpeg)

### Circuit Diagram
![Circuit Diagram](circuit.jpeg)

## Project Files
- `safety_first.ino` – Arduino source code.
- `safety first.pdf` – Project documentation.
- `temperature_fire_warning_system.pdf` – Additional project report.

## Applications
- Basic fire monitoring systems
- Educational embedded systems projects
- Prototype safety and alert systems

## Author
Viraj Kevane

## Note
This project was developed as an academic project to demonstrate embedded systems, sensor interfacing and basic fire detection.

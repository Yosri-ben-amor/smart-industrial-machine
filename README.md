# Smart Industrial Machine
### Intelligent Motor Monitoring & Anomaly Detection System

Embedded Systems | Industrial IoT | Predictive Maintenance
---

## 1. Project Overview

**Smart Industrial Machine** is an embedded IoT-based monitoring system designed to supervise the operating condition of a rotating electrical motor in real time.

The system collects physical parameters including temperature, vibration, electrical current, and rotational speed (RPM). An ESP32 acquires and transmits the measurements through Wi-Fi using the MQTT protocol.

A Python Backend receives and processes the data, stores measurements in an SQLite database, and provides information to a web-based monitoring dashboard.

The main objective is to detect abnormal operating conditions, monitor motor performance, and establish a foundation for predictive maintenance.

## 2. Problem Statement

Industrial motors are essential components in many production systems. Mechanical and electrical problems can progressively affect their performance and cause unexpected shutdowns.

Common warning indicators include:

- Excessive vibration.
- Abnormal temperature increase.
- Unusual electrical current consumption.
- Unexpected rotational speed variations.

Traditional maintenance approaches may not identify these problems early enough.

This project proposes an embedded monitoring solution that continuously observes motor parameters and detects abnormal behavior through real-time measurements.

## 3. Project Objectives

- Develop an embedded motor-monitoring prototype.
- Acquire temperature, vibration, current, and RPM measurements.
- Use ESP32 for sensor acquisition and motor control.
- Establish wireless communication using Wi-Fi and MQTT.
- Develop a Python Backend using FastAPI.
- Store measurements in an SQLite database.
- Create a real-time web dashboard.
- Implement threshold-based anomaly detection.
- Provide visual and audible alerts.
- Prepare the system for future Machine Learning integration.

## 4. System Architecture

```text
             ROTATING MOTOR
                   |
          +--------+--------+
          |        |        |
       Vibration Temperature Current
        Sensor     Sensor   Sensor
          |        |        |
          +--------+--------+
                   |
                Encoder
                   |
                   v
             +-----------+
             |   ESP32   |
             |           |
             | Acquisition
             | Processing
             | Motor Control
             +-----+-----+
                   |
                 Wi-Fi
                   |
                   v
           +---------------+
           |   Mosquitto   |
           |  MQTT Broker  |
           +-------+-------+
                   |
                   v
           +---------------+
           | Python Backend|
           |    FastAPI    |
           +-------+-------+
                   |
             +-----+-----+
             |           |
             v           v
          SQLite      REST API
             |           |
             +-----+-----+
                   |
                   v
            Web Dashboard
```

## 5. Hardware Components

| Component | Model / Specification | Function |
|---|---|---|
| Microcontroller | ESP32 WROOM-32 | Acquisition and communication |
| Accelerometer | GY-61 (ADXL335) | Vibration measurement |
| Temperature Sensor | DHT11 | Temperature monitoring |
| Current Sensor | ACS712 | Electrical current measurement |
| Encoder | Motor encoder | RPM measurement |
| Motor Driver | L298N | DC motor control |
| DC Motor | DC motor | Rotating machine prototype |
| Push Button | START / STOP | Motor control |
| LEDs | Red / Green | Visual status indication |
| Buzzer | Active buzzer | Audible alerts |

## 6. Software & Technologies

| Technology | Role |
|---|---|
| C++ / Arduino | ESP32 firmware |
| ESP32 | Embedded acquisition and control |
| Wi-Fi | Wireless communication |
| MQTT | Message transmission |
| Eclipse Mosquitto | MQTT Broker |
| Python | Backend development |
| FastAPI | Backend and REST API |
| SQLite | Data storage |
| HTML | Dashboard structure |
| CSS | Dashboard design |
| JavaScript | Dynamic dashboard and interactions |
| Visual Studio Code | Software development |
| Arduino IDE | Firmware compilation and upload |

## 7. Sensor Connections

### GY-61 – Accelerometer

| GY-61 | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| X | GPIO 35 |
| Y | GPIO 32 |
| Z | GPIO 33 |

### DHT11 – Temperature

| DHT11 | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| DATA | GPIO 27 |

### ACS712 – Current

| ACS712 | Connection |
|---|---|
| VCC | 5V |
| GND | Common GND |
| OUT | Voltage divider → GPIO 34 |
| IP+ / IP− | In series with motor current path |

**Voltage divider:** Two 1.2 kΩ resistors are used to adapt the ACS712 output voltage to the ESP32 ADC input.

### Encoder – RPM

| Encoder | ESP32 |
|---|---|
| Signal A | GPIO 25 |
| VCC | According to module specification |
| GND | Common GND |

### L298N – Motor Driver

| L298N | Connection |
|---|---|
| ENA | GPIO 23 |
| IN1 | GPIO 18 |
| IN2 | GPIO 19 |
| OUT1 / OUT2 | DC Motor |
| GND | Common GND |
| Motor Supply | External motor power supply |

### Control and Alerts

| Component | ESP32 |
|---|---|
| START / STOP Button | GPIO 13 |
| Red LED | GPIO 4 |
| Green LED | GPIO 14 |
| Active Buzzer | GPIO 22 |

LEDs are connected through current-limiting resistors.

**Note:** All circuit grounds must be connected appropriately. Motor power and logic power must be designed according to the components' electrical specifications.

## 8. Communication Architecture

The system uses MQTT over TCP to transfer measurements from the ESP32 to the PC.

**Communication parameters:**

- Protocol: MQTT
- Broker: Eclipse Mosquitto
- Port: 1883
- Topic: `smart-machine/sensors`
- Publisher: ESP32
- Subscriber: Python Backend

### Example JSON Message

```json
{
  "temperature": 35.6,
  "current": 1.25,
  "vibration_rms_counts": 0.42,
  "rpm": 1450
}
```

The actual transmitted payload may contain additional status and alert fields.

## 9. Backend & Database

The Backend is developed using Python and FastAPI.

Its responsibilities include:

- Receiving MQTT messages.
- Processing incoming measurements.
- Storing measurements in SQLite.
- Managing machine status and alerts.
- Providing API endpoints for the Dashboard.

The SQLite database contains measurement and alert records.

## 10. Web Dashboard

The monitoring interface is developed using HTML, CSS, and JavaScript.

It provides:

- Real-time temperature monitoring.
- Vibration monitoring.
- Electrical current monitoring.
- RPM visualization.
- Machine operating status.
- Alert visualization.
- Historical measurement information.

## 11. Anomaly Detection

The current prototype implements threshold-based anomaly detection.

The measured parameters are compared with predefined operating limits.

Possible abnormal conditions include:

- High temperature.
- Excessive vibration.
- Abnormal current consumption.
- Unexpected RPM variations.

The system uses visual and audible indicators to notify the user when an abnormal condition is detected.

**Current implementation:** Rule-based detection using predefined thresholds.

Machine Learning classification is planned for a future development phase.

## 12. Project Development Roadmap

| Phase | Description | Status |
|---|---|---|
| Phase 0 | Requirements and system architecture | Completed |
| Phase 1 | Prototype and hardware integration | In progress |
| Phase 2 | Sensor acquisition | In progress |
| Phase 3 | MQTT communication | Implemented |
| Phase 4 | Python Backend and SQLite | Implemented |
| Phase 5 | Web Dashboard | Implemented |
| Phase 6 | Anomaly detection | Initial implementation |
| Phase 7 | Signal processing and FFT | Planned |
| Phase 8 | Dataset creation | Planned |
| Phase 9 | Machine Learning | Planned |
| Phase 10 | Full validation and optimization | Planned |

## 13. Future Perspectives

Future improvements include:

- Sensor calibration and measurement accuracy improvement.
- Advanced vibration analysis using FFT.
- Detection of mechanical imbalance and overload.
- Building a labeled dataset from experimental measurements.
- Integrating Machine Learning for machine-state classification.
- Remote monitoring through Cloud services.
- Additional industrial sensors and communication protocols.

## 14. Project Structure

```text
smart-industrial-machine/
│
├── README.md
│
├── firmware/
│   └── esp32/
│       └── smart_industrial_machine.ino
│
├── backend/
│   ├── main.py
│   ├── database.py
│   ├── .env.example
│   └── requirements.txt
│
├── dashboard/
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── docs/
│   ├── architecture/
│   ├── wiring/
│   └── reports/
│
└── hardware/
    ├── schematics/
    └── components/
```

## 15. Getting Started

### Requirements

- Python
- ESP32 development board
- Arduino IDE or PlatformIO
- Eclipse Mosquitto
- Web browser
- Required Python dependencies

### Start the MQTT Broker

Start the Mosquitto service on the PC.

### Start the Backend

From the project root:

```bash
python -m uvicorn backend.main:app --reload
```

### Start the Dashboard

From the dashboard directory:

```bash
python -m http.server 5500
```

Open:

```text
http://localhost:5500
```

Configure the ESP32 Wi-Fi and MQTT credentials locally before uploading the firmware.

## 16. Project Team

**Project Members**

- Yosri Ben Amor
- [Team Member Name]

**Development Branches**

- `main` – Stable project version.
- `yosri` – Development branch.
- `binome` – Team member development branch.

## 17. Conclusion

Smart Industrial Machine combines embedded systems, IoT communication, data acquisition, and web technologies to build an intelligent motor-monitoring prototype.

The project establishes a foundation for real-time industrial monitoring and future predictive-maintenance applications.

---

Smart Industrial Machine – From Sensor Data to Intelligent Monitoring
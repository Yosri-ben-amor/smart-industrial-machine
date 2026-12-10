# Smart Industrial Machine

## 📌 Project Overview

Smart Industrial Machine is an embedded intelligent condition-monitoring system designed to monitor the behavior of a rotating industrial machine in real time.

The system acquires physical parameters such as vibration, temperature, electrical current, and rotational speed (RPM). These measurements are transmitted from an ESP32 to a PC through Wi-Fi and MQTT for storage, signal processing, anomaly detection, and Machine Learning.

The main objective is to detect abnormal machine behavior and identify its possible operating condition.

---

## 🎯 Problem Statement

Industrial rotating machines can develop abnormal behavior due to mechanical or operational problems.

If these problems are not detected early, they can lead to:

- Increased energy consumption
- Excessive vibration
- Overheating
- Performance degradation
- Mechanical damage
- Unexpected machine downtime

The project aims to answer the following question:

> **How can an embedded intelligent system monitor a rotating machine in real time, acquire its physical parameters, detect abnormal behavior, and classify the machine condition using signal processing and Machine Learning?**

---

## 💡 Project Objectives

The main objectives of the project are:

- Design and build a small rotating-machine prototype.
- Measure the main physical parameters of the machine.
- Acquire vibration data using an accelerometer.
- Measure motor temperature.
- Measure electrical current consumption.
- Measure rotational speed (RPM).
- Use an ESP32 as the main embedded acquisition and communication system.
- Transmit measurements to a PC through Wi-Fi.
- Use MQTT for machine-to-PC communication.
- Store and organize measurement data.
- Analyze vibration signals using signal-processing techniques.
- Extract relevant features from sensor data.
- Detect abnormal behavior using threshold-based methods.
- Build a labeled dataset from real machine experiments.
- Develop a Machine Learning model for machine-state classification.
- Create a dashboard for real-time monitoring and visualization.
- Evaluate the performance and reliability of the complete system.

---

## ⚙️ System Architecture

The general architecture of the system is:

```text
                    ┌──────────────────────────┐
                    │    ROTATING MACHINE      │
                    │                          │
                    │      DC Motor 12V        │
                    └────────────┬─────────────┘
                                 │
                 ┌───────────────┼───────────────┐
                 │               │               │
                 ▼               ▼               ▼
            Vibration       Temperature      Current
             Sensor           Sensor          Sensor
                 │               │               │
                 └───────────────┼───────────────┘
                                 │
                                 ▼
                           RPM / Encoder
                                 │
                                 ▼
                    ┌──────────────────────────┐
                    │          ESP32           │
                    │                          │
                    │ Sensor Acquisition       │
                    │ Data Processing          │
                    │ Wi-Fi Communication      │
                    └────────────┬─────────────┘
                                 │
                               Wi-Fi
                                 │
                                 ▼
                         ┌──────────────┐
                         │ MQTT Broker  │
                         └──────┬───────┘
                                │
                                ▼
                    ┌──────────────────────────┐
                    │           PC             │
                    │                          │
                    │ Python Backend           │
                    │ Data Storage             │
                    │ Signal Processing        │
                    │ Machine Learning         │
                    └────────────┬─────────────┘
                                 │
                                 ▼
                    ┌──────────────────────────┐
                    │        Dashboard         │
                    │                          │
                    │ Temperature              │
                    │ Current                  │
                    │ RPM                      │
                    │ Vibration                │
                    │ Machine State            │
                    │ Alerts                   │
                    └──────────────────────────┘

🔧 Hardware
The initial hardware architecture includes:
Component	Specification	Role
ESP32	ESP32 DevKit V1 / ESP32-WROOM-32	Embedded acquisition and Wi-Fi
DC Motor	12V, approximately 2500–3000 RPM, with encoder	Rotating machine
Motor Driver	BTS7960 43A	Motor control
Accelerometer	MPU6050 / GY-521	Vibration measurement
Temperature Sensor	DS18B20	Temperature monitoring
Current Sensor	INA219	Current measurement
Encoder	Integrated with motor	RPM measurement
Power Supply	12V DC, approximately 5A	Motor power
DC-DC Converter	LM2596	Electronic power supply
Display	OLED SSD1306 0.96" I2C	Local information
Buzzer	Active 5V	Alarm
LEDs	Red / Yellow / Green	Machine status
Emergency Stop	Safety switch	Emergency shutdown
Mechanical Parts	Support, shaft, bearings, rotating element	Machine prototype


The exact motor reference and mechanical components will be finalized during the design and mechanical phases.

📡 Communication
The communication architecture is based on:
ESP32
   │
   │ Wi-Fi
   ▼
MQTT Broker
   │
   ▼
PC / Python

MQTT will be used to transmit sensor measurements from the ESP32 to the PC.
Example data:
{
  "temperature": 34.2,
  "current": 1.35,
  "rpm": 2870,
  "vibration": 0.42
}

The final sampling rate and data format will be determined during the acquisition and calibration phases.
📊 Machine Parameters
The system will monitor four main physical parameters:
🌡️ Temperature
Used to monitor motor heating and detect abnormal thermal behavior.
⚡ Current
Used to observe motor electrical consumption.
An increase in mechanical load is expected to produce an increase in motor current.
🔄 RPM
Used to monitor rotational speed.
The encoder will provide pulses that can be converted into RPM.
The basic relation is:
RPM = (Pulses per second / Pulses per revolution) × 60

📳 Vibration
Vibration is one of the most important parameters of the project.
It will be used to study mechanical behavior and detect conditions such as imbalance.
🚨 Machine States
The initial project will focus on three main machine conditions:
🟢 Normal
The machine operates under normal conditions.
Expected behavior:
- Stable RPM
- Normal current
- Stable temperature
- Low and stable vibration
🟠 Imbalance
A controlled mechanical imbalance is introduced into the rotating system.
Expected behavior:
- Increased vibration
- Possible small current increase
- Possible RPM reduction
- Possible temperature increase
Vibration analysis and FFT will be particularly important for this condition.
🔴 Overload
A controlled mechanical load is applied to the motor.
Expected behavior:
- Increased current
- Reduced RPM
- Increased temperature over time
- Possible increase in vibration
🟡 Warning / Anomaly
These terms describe system status rather than necessarily representing a specific mechanical fault.
Warning means that one or more measurements are moving outside the expected normal range.
Anomaly means that the observed machine behavior differs from the learned or established normal behavior.
The system will later attempt to identify the cause of the anomaly as:
ANOMALY
   │
   ├── IMBALANCE
   │
   └── OVERLOAD

📈 Signal Processing
Raw vibration data will be analyzed using signal-processing techniques.
The planned analysis includes:
- Filtering
- RMS calculation
- Peak value
- Peak-to-peak value
- Variance
- Standard deviation
- Frequency analysis
- Fast Fourier Transform (FFT)
- Dominant frequency extraction
The objective is to identify measurable differences between the different machine conditions.
🧠 Machine Learning
Machine Learning will be introduced after reliable data acquisition and signal analysis.
The planned pipeline is:
Raw Sensor Data
       │
       ▼
Data Cleaning
       │
       ▼
Signal Processing
       │
       ▼
Feature Extraction
       │
       ▼
Labeled Dataset
       │
       ▼
Train / Test
       │
       ▼
Machine Learning Model
       │
       ▼
Machine State Classification

Possible classification results:
NORMAL
IMBALANCE
OVERLOAD

The final Machine Learning algorithm will be selected after analyzing the real dataset.
🧪 Experimental Tests
The project will use controlled experiments to generate real data.
Test 1 — Normal Operation
The machine operates without intentional fault.
Data is collected for:
- Temperature
- Current
- RPM
- Vibration
Test 2 — Imbalance
A controlled mechanical imbalance is introduced.
The system observes the changes in:
- Vibration
- RPM
- Current
- Temperature
Test 3 — Overload
A controlled mechanical load is applied.
The system observes:
- Current increase
- RPM decrease
- Temperature increase
- Vibration behavior
Test 4 — Return to Normal
The abnormal condition is removed.
The objective is to verify that the measured parameters return toward their normal behavior.
🛣️ Project Roadmap
The project is divided into several phases.
Phase 0 — Definition, Analysis & Design
- Define requirements
- Finalize architecture
- Define machine states
- Select sensors
- Study RPM measurement
- Define communication architecture
- Prepare initial BOM
Deliverable: System architecture + specifications + BOM.
Phase 1 — Mechanical Prototype
- Select the final motor
- Build the mechanical support
- Install shaft and bearings
- Install rotating element
- Prepare controlled imbalance method
- Prepare controlled overload method
- Add mechanical protection
- Add emergency stop
Deliverable: Safe and functional mechanical prototype.
Phase 2 — Motor Control & Power
- Connect 12V power supply
- Integrate BTS7960
- Control motor using ESP32
- Implement PWM
- Test different speeds
- Verify electrical stability
Deliverable: Motor controlled by ESP32.
Phase 3 — Sensor Acquisition
- Temperature acquisition
- Current acquisition
- Vibration acquisition
- Encoder acquisition
- RPM calculation
- Timestamped measurements
Deliverable: ESP32 acquisition firmware.
Phase 4 — Calibration & Measurement Validation
- Validate RPM
- Validate temperature
- Validate current
- Study vibration baseline
- Identify noise and offsets
Deliverable: Calibration and validation results.
Phase 5 — ESP32 → PC Communication
- Connect ESP32 to Wi-Fi
- Configure MQTT
- Create MQTT topics
- Receive data on PC
- Store measurement sessions
- Define data format
Deliverable: Working ESP32 → MQTT → PC pipeline.
Phase 6 — Dataset Creation
Create real datasets for:
NORMAL
IMBALANCE
OVERLOAD

Multiple experimental sessions will be performed for each condition.
Deliverable: Labeled real-world dataset.
Phase 7 — Signal Processing
- Filtering
- RMS
- Peak
- Variance
- FFT
- Frequency analysis
- Feature extraction
Deliverable: Signal-processing tools and feature dataset.
Phase 8 — Basic Anomaly Detection
Before Machine Learning, implement a rule-based baseline.
Examples:
High vibration
      ↓
Possible imbalance

High current + reduced RPM
      ↓
Possible overload

Deliverable: First anomaly-detection system.
Phase 9 — Machine Learning
- Prepare dataset
- Select features
- Train models
- Test models
- Calculate performance metrics
- Analyze confusion matrix
- Select final model
Deliverable: Trained ML model and evaluation results.
Phase 10 — Dashboard
The dashboard will display:
- Temperature
- Current
- RPM
- Vibration
- Machine state
- Alerts
- Historical data
- ML classification
Deliverable: Real-time monitoring dashboard.
Phase 11 — Full System Integration
Final architecture:
Machine
   ↓
Sensors
   ↓
ESP32
   ↓
Wi-Fi / MQTT
   ↓
PC
   ↓
Data Storage
   ↓
Signal Processing
   ↓
Machine Learning
   ↓
Dashboard
   ↓
Alarm

Deliverable: Integrated Smart Industrial Machine V1.
Phase 12 — Validation & Performance Testing
The final system will be tested under:
- Normal operation
- Imbalance
- Overload
- Return to normal
- Different speeds
- Different loads
- Communication interruptions
- Sensor noise
Performance will be evaluated using:
- Measurement accuracy
- Detection rate
- ML accuracy
- Precision
- Recall
- F1-score
- False positives
- False negatives
- Detection response time
Deliverable: Final validation report.
Phase 13 — Final Prototype & Documentation
Finalization of:
- Mechanical prototype
- Electronics
- Wiring
- Software
- ML model
- Dashboard
- Documentation
- GitHub repository
- Technical report
- Presentation
- Demonstration video
Final Deliverable:
A complete intelligent rotating-machine monitoring prototype capable of acquiring real sensor data, detecting abnormal behavior, and classifying machine conditions.

🗂️ Project Structure
The repository will progressively be organized as follows:
smart-industrial-machine/
│
├── README.md
│
├── docs/
│   ├── cahier-des-charges/
│   ├── architecture/
│   ├── roadmap/
│   └── reports/
│
├── firmware/
│   └── esp32/
│
├── communication/
│   └── mqtt/
│
├── backend/
│   └── python/
│
├── data/
│   ├── raw/
│   └── processed/
│
├── signal_processing/
│
├── machine_learning/
│
├── dashboard/
│
├── hardware/
│   ├── schematics/
│   ├── wiring/
│   └── mechanical/
│
└── tests/

The folders will be populated progressively as the project advances.
👥 Team
Project Members
- Yosri Ben Amor
- [Binôme Name]
Development Workflow
Each team member works on a dedicated branch.
main
 │
 ├── yosri
 │
 └── binome

Features and modifications will be merged into main through Pull Requests.
The main branch will represent the stable version of the project.
📊 Project Status
Current Phase
PHASE 0 — Definition, Analysis & Design

Current Progress
- [x] GitHub repository created
- [x] Project roadmap defined
- [x] Initial system architecture defined
- [x] Initial hardware list defined
- [x] Communication approach selected: Wi-Fi + MQTT
- [ ] Final motor selection
- [ ] Final mechanical design
- [ ] Final sensor specifications
- [ ] Detailed electrical architecture
- [ ] Phase 0 validation
🚀 Future Perspectives
Possible future extensions include:
- Misalignment detection
- Additional vibration sensors
- More machine fault classes
- Edge Machine Learning
- ESP32-based local anomaly detection
- Industrial communication protocols
- Cloud monitoring
- Remote notifications
- Predictive maintenance models
- Real-time industrial IoT integration
📄 Documentation
The project documentation will include:
- Cahier des charges
- System architecture
- Hardware documentation
- Electrical diagrams
- Mechanical design
- Dataset documentation
- Signal-processing analysis
- Machine Learning results
- Validation tests
- Final technical report
⚠️ Project Philosophy
The project follows a progressive development approach:
Reliable Hardware
       ↓
Reliable Measurements
       ↓
Real Dataset
       ↓
Signal Processing
       ↓
Basic Detection
       ↓
Machine Learning
       ↓
Dashboard
       ↓
Full Integration
       ↓
Validation

Machine Learning will only be introduced after obtaining reliable measurements and a sufficiently representative real-world dataset.
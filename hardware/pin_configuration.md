# ESP32 Pin Configuration

| Component | ESP32 GPIO |
|---|---|
| GY-61 X | GPIO 35 |
| GY-61 Y | GPIO 32 |
| GY-61 Z | GPIO 33 |
| DHT11 DATA | GPIO 27 |
| ACS712 OUT | GPIO 34 |
| Encoder A | GPIO 25 |
| L298N ENA | GPIO 23 |
| L298N IN1 | GPIO 18 |
| L298N IN2 | GPIO 19 |
| START/STOP Button | GPIO 13 |
| Red LED | GPIO 4 |
| Green LED | GPIO 14 |
| Active Buzzer | GPIO 22 |

## Notes
- ESP32 operates with 3.3V GPIO logic.
- ACS712 output is connected through a voltage divider.
- Button uses INPUT_PULLUP.
- Motor driver uses an external motor power supply.
- All circuit grounds must be connected together.

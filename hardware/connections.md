# Hardware Connections

![Wiring diagram](connection.png)

## Components

- ESP32
- GPS Module
- Buzzer
- Vibration Motor
- 2N2222 Transistor
- Resistor
- Flyback Diode
- Li-ion Battery

## GPS → ESP32

| GPS Pin | ESP32 |
|---|---|
| TX | GPIO16 |
| RX | GPIO17 |
| GND | GND |
| VCC | Appropriate GPS supply |

## Buzzer → ESP32

| Buzzer | ESP32 |
|---|---|
| Positive | GPIO23 |
| Negative | GND |

## Vibration Motor → 2N2222

```text
ESP32 GPIO22
     |
    1kΩ
     |
2N2222 Base

2N2222 Emitter → GND
2N2222 Collector → Motor -

Motor + → Motor supply
```

Connect a flyback diode across the motor, with its cathode (striped end) to Motor +.

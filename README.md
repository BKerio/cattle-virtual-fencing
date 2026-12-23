# Virtual-fencing 

An IoT-based smart livestock monitoring system that uses GPS, ESP32, Firebase, and a web-based map to track cattle and implement a virtual geographical boundary.

## Project Overview

Traditional livestock management often depends on physical fencing and continuous manual monitoring. These methods can be costly, difficult to maintain, and ineffective for monitoring animals over large areas.

This project introduces a **virtual fencing system** where the owner can define a geographical boundary on a map and monitor the cow's real-time location.

The system detects the cow's position using GPS and compares it with the predefined virtual boundary. When the cow approaches the boundary, a buzzer provides a warning. When the cow moves outside the boundary, a vibration motor is activated and the owner's web dashboard displays the cow's status.

## Objectives

* Track livestock location in real time.
* Create a virtual geographical boundary.
* Detect whether the cow is inside, near, or outside the boundary.
* Provide an immediate warning to the livestock.
* Allow the owner to monitor the cow through a web dashboard.
* Reduce dependence on physical fencing and manual monitoring.

## Main Features

* GPS-based cow location tracking
* Web-based live map
* Virtual boundary/geofence
* Buzzer warning near the boundary
* Vibration motor when the cow crosses the boundary
* Firebase Realtime Database
* ESP32-based IoT system
* Web dashboard for monitoring

## Repository Contents

| Path | Contents |
|---|---|
| [virtual_fencing.ino](virtual_fencing.ino) | ESP32 firmware |
| [secrets.example.h](secrets.example.h) | Template for WiFi and Firebase credentials |
| [BillOfMaterials.xlsx](BillOfMaterials.xlsx) | Parts list |
| [hardware/](hardware/) | Wiring diagram and connection notes |
| [docs/](docs/) | Firebase data structure |
| [project-abstract.md](project-abstract.md) | Project abstract |

## System Architecture

```text
                  COW
                   │
                   ▼
             ┌─────────────┐
             │ GPS Module  │
             └──────┬──────┘
                    │
                    ▼
             ┌─────────────┐
             │    ESP32    │
             └──────┬──────┘
                    │
             WiFi / Internet
                    │
                    ▼
          ┌──────────────────┐
          │ Firebase Realtime│
          │    Database      │
          └────────┬─────────┘
                   │
                   ▼
          ┌──────────────────┐
          │  Web Dashboard   │
          │   Google Maps    │
          └──────────────────┘

ESP32
 │
 ├── Buzzer → Near Boundary
 │
 └── Vibration Motor → Outside Boundary
```

## Hardware Components

### Processing and Sensing

| Image | Component | Purpose |
|---|---|---|
| <img src="images/components/esp32-devkit-v1.png" width="180"> | **ESP32 DOIT DevKit V1** (ESP-WROOM-32) | Main controller: reads the GPS, checks the boundary, drives the alerts and sends data over WiFi |
| <img src="images/components/neo6m-gps.png" width="180"> | **NEO-6M GPS module** (GY-GPS6MV2) with ceramic patch antenna | Gets the cow's latitude and longitude |
| <img src="images/components/mpu6050.png" width="180"> | **MPU-6050** accelerometer and gyroscope | Detects movement and activity (walking, resting, grazing) |

### Alerts (Outputs)

| Image | Component | Purpose |
|---|---|---|
| <img src="images/components/buzzer-module.png" width="180"> | **Buzzer module** (YL-44) | Sound warning when the cow is near the boundary |
| <img src="images/components/coin-vibration-motor.png" width="180"> | **Coin vibration motor** | Vibration alert when the cow is outside the boundary |
| <img src="images/components/mosfet-module.png" width="180"> | **MOSFET driver module** | Switches the vibration motor, since an ESP32 pin cannot supply the motor current directly (a 2N2222 transistor can be used instead) |

### Power

| Image | Component | Purpose |
|---|---|---|
| <img src="images/components/18650-battery.png" width="180"> | **18650 Li-ion battery** (3.7 V, 3000 mAh) | Main power source for the collar |
| <img src="images/components/18650-holder.png" width="180"> | **18650 battery holder** | Holds the battery securely inside the housing |
| <img src="images/components/tp4056-charger.png" width="180"> | **TP4056 USB-C charger with protection** | Charges the battery and protects it from overcharge, over-discharge and short circuit |
| <img src="images/components/buck-boost-converter.png" width="180"> | **DC-DC auto buck-boost converter** | Provides a steady supply voltage as the battery voltage drops |

> **Check the converter's input range.** The pictured board is rated for 5-30 V input, but a single 18650 cell supplies only about 3.0-4.2 V. Use a boost converter that accepts 3 V input, and set its output to 5 V before connecting the ESP32.

### Long-Range Communication

| Image | Component | Purpose |
|---|---|---|
| <img src="images/components/lora-ra02.png" width="180"> | **LoRa Ra-02** (SX1278, 433 MHz) | Long-range, low-power radio for areas without WiFi |
| <img src="images/components/lora-ra02-spring-antenna.png" width="180"> | **433 MHz spring antenna** | Compact antenna that fits inside the collar housing |
| <img src="images/components/sma-antenna.png" width="180"> | **433 MHz SMA antenna** | Larger antenna for the base station / gateway, for better range |

> **Note:** The current firmware ([virtual_fencing.ino](virtual_fencing.ino)) uses the ESP32, GPS, buzzer and vibration motor. The MPU-6050 and LoRa module are included for expansion.

### Component Dimensions

These sizes are useful when designing the collar housing.

| ESP32 DevKit V1 (27.94 x 50.80 mm) | LoRa Ra-02 (20 x 28 mm) |
|---|---|
| <img src="images/components/esp32-devkit-v1-dimensions.png" width="300"> | <img src="images/components/lora-ra02-dimensions.png" width="300"> |

### Other Views

| NEO-6M with antenna | MPU-6050 with headers | Ra-02 with antenna |
|---|---|---|
| <img src="images/components/neo6m-gps-antenna.png" width="200"> | <img src="images/components/mpu6050-headers.png" width="200"> | <img src="images/components/lora-ra02-antenna.png" width="200"> |

### Other Materials

* Connecting wires
* Resistor and flyback diode (if a 2N2222 transistor is used for the motor)
* Collar strap and housing

## Software & Technologies

### Firmware

* Arduino IDE with ESP32 board support
* [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus) by Mikal Hart
* [Firebase Arduino Client Library for ESP8266 and ESP32](https://github.com/mobizt/Firebase-ESP-Client) by Mobizt

### Web Application

* HTML
* CSS
* JavaScript
* Firebase Realtime Database
* Google Maps JavaScript API

## Basic Hardware Connections

<img src="images/components/esp32-gps-breadboard.png" width="450">

*ESP32 and NEO-6M GPS module connected on a breadboard for testing.*

### GPS → ESP32

```text
GPS TX  → ESP32 GPIO16
GPS RX  → ESP32 GPIO17
GPS GND → ESP32 GND
GPS VCC → Appropriate GPS supply
```

### Buzzer → ESP32

```text
ESP32 GPIO23 → Buzzer +
Buzzer -     → GND
```

### Vibration Motor → 2N2222

```text
ESP32 GPIO22
     │
    1kΩ
     │
2N2222 Base

2N2222 Emitter   → GND
2N2222 Collector → Motor -

Motor + → Motor supply
```

A flyback diode should be connected across the motor when using a DC motor.

## Working Principle

### 1. GPS Location

The GPS module obtains the current latitude and longitude of the cow.

### 2. ESP32 Processing

The ESP32 reads the GPS coordinates and determines the cow's position relative to the virtual boundary.

### 3. Boundary Detection

The geographical boundary is represented as a polygon with multiple points.

The system determines whether the cow is:

```text
INSIDE
NEAR BOUNDARY
OUTSIDE
```

### 4. Local Warning

When the cow approaches the boundary:

```text
Near Boundary
      ↓
Buzzer ON
```

When the cow crosses the boundary:

```text
Outside Boundary
      ↓
Vibration Motor ON
```

### 5. Cloud Monitoring

The ESP32 sends the cow's location data to Firebase through an available internet connection.

### 6. Web Dashboard

The owner can view:

* Cow location
* Virtual boundary
* Cow status
* Alerts

on the web dashboard.

## Data Flow

```text
GPS
 ↓
ESP32
 ↓
WiFi
 ↓
Firebase
 ↓
Web Dashboard
 ↓
Google Maps
```

## Setup

### Firmware

1. Install Arduino IDE.
2. Install ESP32 board support.
3. Install the required libraries.
4. Copy `secrets.example.h` to `secrets.h` and enter your WiFi credentials, Firebase API key and database URL.
5. Open [virtual_fencing.ino](virtual_fencing.ino). Arduino IDE requires the folder to be named `virtual_fencing`.
6. Select the **DOIT ESP32 DEVKIT V1** board and its port.
7. Check that the pin numbers at the top of the sketch match your wiring.
8. Upload the code to the ESP32.
9. Open Serial Monitor and verify GPS and WiFi status.

### Web Application

> **Note:** The dashboard source is not included in this repository yet.

To set up a dashboard for this firmware:

1. Connect it to the same Firebase Realtime Database as the collar.
2. Enable the Google Maps JavaScript API and configure your API key.
3. Verify that the cow location is displayed on the map.

See [Firebase Data Structure](docs/firebase-data.md) for the database paths and fields.

## Troubleshooting

Open Serial Monitor at 115200 baud and look for these messages:

| Message | What to check |
|---|---|
| `[WiFi] Connecting... FAILED` | Network name and password. The ESP32 supports only 2.4 GHz networks. |
| `[FB] Sign-up failed` | API key, and that anonymous sign-in is enabled in Firebase |
| `[GPS] No data from module` | GPS power, TX/RX wiring and baud rate |
| `[GPS] No fix` | Move outdoors with a clear view of the sky. The first fix can take several minutes. |
| `[Fence] No zones found` | That a zone exists under `/zones` in the database |
| `[Fence] Not enough points` | That the zone has at least 3 points |

## Current Implementation

The current system demonstrates:

* GPS-based location acquisition
* ESP32 processing
* WiFi-based data communication
* Firebase data storage
* Web-based cow tracking
* Virtual boundary monitoring
* Buzzer warning
* Vibration motor alert

## Wearable Device (Output)

![Wearable virtual fencing collar](Output.png)

The electronics are packaged as a wearable collar that is fastened around the cow's neck.

### Design

* **Adjustable strap:** a flexible strap with a buckle, so the collar can be fitted to different neck sizes.
* **Padded housing:** the ESP32, GPS module, battery, buzzer and vibration motor sit inside a reinforced, padded pouch on the collar.
* **Single module:** all components are in one housing, so no wires run along the strap.

### Placement of Components Inside the Housing

| Component | Placement | Reason |
|---|---|---|
| GPS module | Antenna facing outward/upward, away from the battery | Clear view of the sky for a faster, more accurate fix |
| Vibration motor | Pressed against the inner wall touching the neck | Vibration is felt directly by the cow |
| Buzzer | Behind a small opening in the housing | Sound is not muffled by the padding |
| Battery | Centered and secured | Balances the weight and stops it from shifting |
| ESP32 | Fixed on a board or mount | Protects it from movement and impact |

### Wearability Guidelines

* **Comfort:** keep the device light and use smooth edges and soft padding so it doesn't rub the cow's skin.
* **Fit:** the strap should be snug enough that the housing doesn't rotate freely, but loose enough for the animal to breathe, eat and move normally.
* **Weather protection:** seal the housing against rain, dust and mud, and seal any openings (USB charging port, buzzer hole) with covers or gaskets.
* **Durability:** use materials that resist tearing, scratching and long periods of sun exposure.
* **Safety:** don't leave any exposed wires or sharp parts, and secure the battery so it can't be punctured or overheat.
* **Maintenance:** make the battery easy to reach for charging or replacement without taking the collar apart.

### Reference Designs

Commercial livestock collars, shown for reference when designing this project's wearable device:

| | |
|---|---|
| <img src="images/wearable/reference-collar-1.png" width="380"> | <img src="images/wearable/reference-collar-2.png" width="380"> |
| <img src="images/wearable/reference-collar-3.png" width="380"> | <img src="images/wearable/reference-collar-4.png" width="380"> |

Design ideas taken from these collars:

* **GPS unit on top of the neck:** the electronics housing sits on top, where the GPS antenna has the clearest view of the sky.
* **Weight at the bottom:** a heavier part (such as the battery) hangs under the neck as a counterweight, which keeps the top unit from rotating.
* **Wide, strong strap:** a wide strap with a secure buckle spreads the weight and is comfortable for long-term wear.
* **Solar panel on the housing:** a small solar panel on top can recharge the battery and extend operating time.
* **Compact, rugged housing:** a small, sealed plastic case protects the electronics from rain, dust and impact.

## Limitations

* GPS accuracy can vary depending on environmental conditions.
* WiFi-based monitoring requires an available internet connection.
* Battery capacity limits operating time.
* GPS may take time to obtain a position after startup.
* The current prototype is designed primarily for a single monitored cow.
* The near-boundary warning is not implemented in the firmware yet. The buzzer and the vibration motor both start when the cow is outside the boundary.
* The battery level sent to Firebase is a fixed placeholder (85%), not a measurement.
* Only the first zone in the database is used, with up to 20 points.

## Future Scope

The system can be further improved by adding:

* GSM-based remote monitoring where WiFi is unavailable
* Dedicated mobile application
* Multiple-cow tracking
* Improved battery management
* Solar charging
* Historical movement tracking
* Advanced notification systems
* Cloud-based analytics
* Improved wearable enclosure for livestock
* More accurate boundary-distance detection


## Project

**Project:** IoT-Based Virtual Fencing System for Livestock Monitoring

**Domain:** IoT / Embedded Systems / Smart Agriculture

**Platform:** ESP32

**Cloud:** Firebase Realtime Database

**Interface:** Web Dashboard

---

## License

This project is intended for educational, research, and prototype development purposes.

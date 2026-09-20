# Environmental Information System for Citizens (SIAC)

**Undergraduate Thesis Project | Universidad Tecnológica de La Habana CUJAE | 2022**

---

## Abstract / Resumen

**English:** Design and implementation of a prototype environmental information system for citizens based on free hardware and software platforms. The system measures temperature, humidity, illuminance, and rain level using an Arduino Mega with connected sensors, displays data locally on an LCD, and transmits information wirelessly via MQTT protocol to a Raspberry Pi for centralized processing. The system was validated during 72 hours of continuous operation with successful data acquisition, visualization, and transmission.

**Español:** Diseño e implementación de una maqueta de un sistema de información ambiental al ciudadano basado en plataformas de hardware y software libre. El sistema mide temperatura, humedad, iluminancia y nivel de lluvia usando un Arduino Mega con sensores conectados, muestra los datos localmente en un LCD y transmite la información inalámbricamente mediante protocolo MQTT a una Raspberry Pi para procesamiento centralizado. El sistema fue validado durante 72 horas de operación continua con exitosa adquisición, visualización y transmisión de datos.

**Published as:** González Muñoz, M. Á., & Cabrera Sarmiento, A. J. (2022). Diseño e implementación de una maqueta de un sistema de información ambiental al ciudadano. *Revista Cubana de Transformación Digital*, 3(3), 4-17. ISSN-e 2708-3411. [Available at: portal.amelica.org/ameli/journal/389/3893627007/](https://portal.amelica.org/ameli/journal/389/3893627007/)

---

## Project Context

This project was developed as an undergraduate thesis in Automatic Engineering at Universidad Tecnológica de La Habana José Antonio Echeverría (CUJAE), defended in 2022. The work addresses the need for accessible environmental information systems in smart cities, particularly in the Cuban context where open-source solutions provide a viable path for technological development under resource constraints.

**Problem addressed:** Citizens lack accessible, real-time environmental information about their immediate surroundings. Commercial weather stations are expensive and proprietary, limiting deployment in educational and community settings.

**Solution approach:** A two-tier architecture using free hardware platforms:
- **Sensor node (data acquisition):** Arduino Mega 2560 with environmental sensors
- **Processing node (data aggregation):** Raspberry Pi 3B as MQTT broker
- **Communication:** WiFi with MQTT protocol for lightweight, scalable messaging

**Design constraints (2022 context):**
- Component availability in Cuba
- Budget limitations (total hardware cost: ~$108 USD)
- Educational purpose: demonstrate feasibility and potential of open-source environmental monitoring
- No intention to replace professional meteorological equipment

---

## System Architecture

### Hardware Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    SENSOR NODE (Arduino Mega 2560)          │
├─────────────────────────────────────────────────────────────┤
│  Sensors:                                                    │
│  • DHT11 - Temperature & Humidity (±2°C / ±5% RH)          │
│  • HC-SR04 - Ultrasonic (rain level measurement)           │
│  • KY-018 - LDR (illuminance, logarithmic scale)           │
│  • DS1307 - RTC (date/time, I2C interface)                 │
│                                                              │
│  User Interface:                                             │
│  • LCD 16x2 with I2C adapter (PCF8574)                      │
│  • 4x4 Matrix Keypad (local configuration)                  │
│  • 4x LED alarms (threshold exceeded indicators)            │
│  • 2x LED status (WiFi & MQTT connection)                   │
│                                                              │
│  Communication:                                              │
│  • ESP-01 WiFi module (ESP8266)                             │
│  • MB102 voltage regulator (3.3V for ESP-01)                │
└─────────────────────────────────────────────────────────────┘
                            │
                            │ WiFi + MQTT
                            ▼
┌─────────────────────────────────────────────────────────────┐
│              PROCESSING NODE (Raspberry Pi 3B)              │
├─────────────────────────────────────────────────────────────┤
│  • Mosquitto MQTT Broker                                     │
│  • Node-RED for data visualization                           │
│  • Data storage and historical analysis                      │
└─────────────────────────────────────────────────────────────┘
```

### Design Decisions

| Decision | Alternatives Considered | Justification |
|----------|------------------------|---------------|
| **Arduino Mega 2560** | Arduino Nano, Arduino UNO | Required 21+ I/O pins for all sensors and interfaces; Mega provides 54 digital I/O, 16 analog inputs, 256KB flash. Cost: $30 USD |
| **DHT11 sensor** | DHT22, LM35, TMP36 | DHT11 measures both temperature and humidity in one module, simple single-bus protocol, adequate precision for educational purposes. Available on-hand. Precision: ±2°C, ±5% RH |
| **HC-SR04 for rain level** | T1592, FC37 (conductivity sensors) | Ultrasonic measurement avoids water contact and sensor degradation. Range: 2-400cm, precision: ±3mm. Cost: $4 USD |
| **KY-018 LDR** | Commercial lux meters | Simple voltage divider circuit, logarithmic response suitable for day/night detection. Cost: included in kit |
| **DS1307 RTC** | DS1302, PCF8563 | I2C interface (only 2 pins), adequate precision (15ppm), battery backup. Available on-hand. Cost: $6 USD |
| **ESP-01 WiFi module** | NodeMCU, WeMos D1 Mini | Smallest form factor, lowest cost ($3 USD), adequate for MQTT communication. Requires level shifting (3.3V logic) |
| **Raspberry Pi 3B** | Pi Zero W, Pi 4 | Available on-hand. Sufficient processing power for MQTT broker. Cost: $40 USD (Pi Zero W would reduce cost to $10) |
| **MQTT protocol** | HTTP, CoAP, BLE | Lightweight, publish/subscribe model ideal for IoT, supports thousands of clients, minimal bandwidth. Mosquitto broker is free and open-source |
| **Matrix keypad 4x4** | Joystick, IR remote | Direct numeric input for configuration, membrane type (water/dust resistant), 16 keys with only 8 I/O pins. Cost: $3.60 USD |

### MQTT Topic Hierarchy

```
dat/
├── temp          (temperature, °C)
├── hum           (humidity, %)
├── rain          (rain level, mm)
├── light         (illuminance, logarithmic scale: 1/10/100/1000)
└── time/
    ├── hour
    ├── min
    ├── day
    ├── month
    └── year

conf/
├── tiempoMuestreo    (sampling interval, seconds)
└── tiempoEnvio       (transmission interval, seconds)
```

---

## Firmware Structure

The firmware is organized in a single `.ino` file (~850 lines) with the following modules:

- **Sensor reading:** DHT11 (temperature/humidity), HC-SR04 (ultrasonic distance → rain level), KY-018 (LDR → illuminance), DS1307 (RTC)
- **Local display:** LCD 16x2 with custom characters (°C symbol, mm symbol)
- **User input:** 4x4 keypad for configuration (threshold values, sampling/transmission intervals)
- **Alarms:** 4 LEDs indicate when variables exceed configured thresholds
- **Communication:** ESP-01 via AT commands using WiFiEsp library, PubSubClient for MQTT
- **Persistence:** EEPROM stores configuration (7 bytes: flag + 4 thresholds + 2 intervals)

**Memory usage:**
- Flash: 26,770 bytes (10% of 256KB)
- SRAM: 1,668 bytes (20% of 8KB)
- Remaining resources available for additional sensors or features

**Libraries used:**
- `DHT.h` (Adafruit) - DHT11 sensor
- `RTClib.h` (Adafruit) - DS1307 RTC
- `LiquidCrystal_I2C.h` - LCD with I2C adapter
- `Keypad.h` - Matrix keypad
- `WiFiEsp.h` - ESP-01 WiFi communication
- `PubSubClient.h` - MQTT client
- `EEPROM.h` - Configuration storage

---

## Results and Validation

### Experimental Setup

The system was validated in a 72-hour continuous operation test:
- Sampling interval: 2 seconds
- Transmission interval: 1 minute
- Total data packets transmitted: ~4,300

### Measured Variables

| Variable | Sensor | Range | Precision | Notes |
|----------|--------|-------|-----------|-------|
| Temperature | DHT11 | 0-50°C | ±2°C | Adequate for environmental monitoring |
| Humidity | DHT11 | 20-90% RH | ±5% | Suitable for indoor/outdoor conditions |
| Rain level | HC-SR04 | 0-55mm | ±3mm | Conceptual demonstration using ultrasonic distance |
| Illuminance | KY-018 LDR | 4 logarithmic levels | Qualitative | Day/night detection, not calibrated lux |
| Date/Time | DS1307 | 2000-2099 | 15ppm | Battery backup for power failures |

### System Performance

- **Stability:** 72-hour continuous operation without failures
- **Communication:** Successful MQTT transmission to Raspberry Pi broker
- **Local interface:** Real-time LCD display with keypad configuration
- **Alarms:** LED indicators respond correctly to threshold violations
- **Memory efficiency:** 90% flash and 80% SRAM remain available for expansion

### Limitations (Honest Assessment)

1. **No calibration against reference instruments:** Sensor values were not compared with professional meteorological equipment. The thesis states: "no es posible conocer si los valores tomados de los sensores son precisos, para lo cual se requeriría de sensores extras y calibrados para validar que los datos son reales" (Chapter 4, p.81)

2. **Illuminance measurement is qualitative:** The LDR provides logarithmic resistance changes, converted to 4 discrete levels (1/10/100/1000). Not suitable for precise lux measurement.

3. **Rain level is conceptual:** The HC-SR04 measures distance to water surface in a container. This is a demonstration of the principle, not a standard rain gauge.

4. **Single-node system:** Only one sensor node was implemented. MQTT scalability was not tested with multiple concurrent nodes.

5. **Power consumption:** ESP-01 draws 70mA average, 200mA peak during transmission. Not suitable for battery-only or solar-powered deployments without optimization.

---

## Bill of Materials

| Component | Model | Quantity | Cost (USD) |
|-----------|-------|----------|------------|
| Development board | Arduino Mega 2560 | 1 | $30.00 |
| Single-board computer | Raspberry Pi 3B | 1 | $40.00 |
| LCD display | LCD 16x2 with I2C adapter (PCF8574A) | 1 | $4.00 |
| Keypad | 4x4 Matrix membrane keypad | 1 | $3.60 |
| Rain level sensor | HC-SR04 ultrasonic | 1 | $4.00 |
| Temp/humidity sensor | DHT11 | 1 | $5.00 |
| Illuminance sensor | KY-018 LDR module | 1 | (included in kit) |
| RTC module | DS1307 | 1 | $6.00 |
| WiFi module | ESP-01 (ESP8266) | 1 | $3.00 |
| Power supply | MB102 regulator | 1 | $2.50 |
| Miscellaneous | Protoboard, cables, LEDs, resistors | - | $10.00 |
| **Total** | | | **$108.10** |

*Note: Costs reflect 2022 availability in Cuba. Prices may vary by region and supplier.*

---

## Visual Evidence

### System Architecture

![Hardware Block Diagram](docs/diagrams/hardware-block-diagram.png)

*System block diagram showing the two-tier architecture: Arduino Mega sensor node and Raspberry Pi processing node connected via MQTT.*

### Physical Prototype

![Complete System Assembly](docs/images/system-complete.png)

*Full system assembly with all components connected: Arduino Mega with sensors, LCD display, keypad, ESP-01 WiFi module, and LED indicators.*

### Additional Photos

More photos of the prototype are available in the [`docs/images/`](docs/images/) directory:

- [`sensor-node-detail.png`](docs/images/sensor-node-detail.png) - Close-up of Arduino Mega with sensors and wiring
- [`lcd-keypad-interface.png`](docs/images/lcd-keypad-interface.png) - LCD display showing real-time data and keypad for configuration
- [`rain-level-demo.png`](docs/images/rain-level-demo.png) - Conceptual rain level measurement setup with HC-SR04
- [`raspberry-pi-broker.png`](docs/images/raspberry-pi-broker.png) - Raspberry Pi running Mosquitto MQTT broker

### Architecture Diagrams

Additional diagrams are available in the [`docs/diagrams/`](docs/diagrams/) directory:

- [`firmware-flowchart.png`](docs/diagrams/firmware-flowchart.png) - Firmware execution flow
- [`wiring-schematic.png`](docs/diagrams/wiring-schematic.png) - Wiring schematic diagram

---

## Reproducing This Project

### Prerequisites

**Hardware:**
- Arduino Mega 2560 (or compatible)
- Raspberry Pi 3B (or any model with WiFi)
- DHT11 temperature/humidity sensor
- HC-SR04 ultrasonic sensor
- KY-018 LDR module
- DS1307 RTC module
- LCD 16x2 with I2C adapter (PCF8574)
- 4x4 matrix keypad
- ESP-01 WiFi module
- MB102 power supply module
- Protoboard, jumper wires, LEDs, resistors

**Software:**
- Arduino IDE (version 1.8.x or later)
- Raspberry Pi OS (or any Linux distribution)
- Mosquitto MQTT broker
- Node-RED (optional, for visualization)

### Setup Instructions

**1. Arduino Firmware**

```bash
# Install required libraries via Arduino Library Manager:
# - DHT sensor library (Adafruit)
# - RTClib (Adafruit)
# - LiquidCrystal_I2C
# - Keypad
# - WiFiEsp
# - PubSubClient

# Upload firmware:
# 1. Open firmware/siac.ino in Arduino IDE
# 2. Select board: Arduino Mega 2560
# 3. Select correct COM port
# 4. Upload
```

**2. WiFi Configuration**

Edit the firmware before uploading:

```cpp
#define WIFI_AP "YOUR_NETWORK_NAME"
#define WIFI_PASSWORD "YOUR_NETWORK_PASSWORD"
#define MQTT_SERVER "YOUR_RASPBERRY_PI_IP"  // e.g., "192.168.1.100"
```

**3. Raspberry Pi Setup**

```bash
# Update system
sudo apt-get update
sudo apt-get upgrade

# Install Mosquitto MQTT broker
sudo apt-get install mosquitto -y
sudo apt-get install mosquitto-clients -y

# Configure Mosquitto
sudo nano /etc/mosquitto/mosquitto.conf
```

Add these lines to the configuration file:

```
allow_anonymous true
listener 1883
```

Restart the service:

```bash
sudo systemctl restart mosquitto
```

**4. Testing the System**

```bash
# On Raspberry Pi, subscribe to all data topics:
mosquitto_sub -d -t "dat/#"

# On Raspberry Pi, publish configuration:
mosquitto_pub -d -t "conf/tiempoMuestreo" -m "5"
mosquitto_pub -d -t "conf/tiempoEnvio" -m "10"
```

**5. Local Configuration (Keypad)**

- **A** - Set maximum temperature threshold
- **B** - Set maximum humidity threshold
- **C** - Set maximum rain level threshold
- **D** - Set maximum illuminance threshold
- **\*** - Set sampling interval (seconds)
- **#** - Set transmission interval (seconds)

Press the key, enter the value using numeric keys, then press **\*** to confirm or **#** to clear.

---

## Relevance to Current Work

This project is the earliest documented work in Alejandro Cabrera Sarmiento's research line on distributed environmental sensing. As thesis advisor and co-author of the published paper, Cabrera Sarmiento directed the system architecture, sensor selection, and MQTT communication design. The design decisions, constraints, and lessons learned from this 2022 prototype directly inform his current work on low-power environmental sensors with custom PCB designs.

The continuity is explicit:
- **2022 (this project):** Arduino Mega + discrete sensors, MQTT communication, educational prototype
- **2024-2025 (current work):** Custom PCB design, low-power microcontrollers (ARM Cortex-M), optimized sensor interfaces, production-ready firmware

This repository is preserved as historical documentation of the foundational work, not as a current production system. The code, while functional, reflects 2022 constraints and knowledge. Modern implementations would use different architectures (e.g., ESP32 instead of Arduino Mega + ESP-01, integrated sensor modules, RTOS for timing-critical operations).

---

## License

### Academic Article

The published article describing this system is licensed under **Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0)**.

**Citation:**

González Muñoz, M. Á., & Cabrera Sarmiento, A. J. (2022). Diseño e implementación de una maqueta de un sistema de información ambiental al ciudadano. *Revista Cubana de Transformación Digital*, 3(3), 4-17. ISSN-e 2708-3411. Retrieved from [https://portal.amelica.org/ameli/journal/389/3893627007/](https://portal.amelica.org/ameli/journal/389/3893627007/)

### Code and Documentation in This Repository

The firmware, schematics, and documentation specific to this repository are released under the **MIT License**, unless otherwise noted.

**Copyright (c) 2022 Miguel Ángel González Muñoz**

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

### Third-Party Libraries

This project uses the following third-party libraries, each under its own license:

- **DHT sensor library** (Adafruit) - MIT License
- **RTClib** (Adafruit) - BSD License
- **LiquidCrystal_I2C** - GPL License
- **Keypad** (Mark Stanley, Alexander Brevig) - LGPL License
- **WiFiEsp** - GPL License
- **PubSubClient** (Nick O'Leary) - MIT License

---

## References

1. González Muñoz, M. Á., & Cabrera Sarmiento, A. J. (2022). Diseño e implementación de una maqueta de un sistema de información ambiental al ciudadano. *Revista Cubana de Transformación Digital*, 3(3), 4-17. [https://portal.amelica.org/ameli/journal/389/3893627007/](https://portal.amelica.org/ameli/journal/389/3893627007/)

2. Banzi, M., & Shiloh, M. (2022). *Getting started with Arduino* (3rd ed.). Maker Media, Inc.

3. Richardson, M., & Wallace, S. (2012). *Getting started with raspberry PI*. O'Reilly Media, Inc.

4. Adafruit Industries. (2022). *DHT11 Humidity & Temperature Sensor*. Retrieved from [https://www.mouser.com/datasheet/2/758/DHT11-Technical-Data-Sheet-Translated-Version-1143054.pdf](https://www.mouser.com/datasheet/2/758/DHT11-Technical-Data-Sheet-Translated-Version-1143054.pdf)

5. Sparkfun. (2022). *Ultrasonic Ranging Module HC-SR04*. Retrieved from [https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf](https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf)

---

## Contact

**Thesis Author:** Miguel Ángel González Muñoz  
**Email:** techmigue@gmail.com  

**Thesis Advisor / Research PI:** Dr. C. Alejandro José Cabrera Sarmiento  
**Email:** alex@automatica.cujae.edu.cu  
**Affiliation:** Universidad Tecnológica de La Habana "José Antonio Echeverría" (CUJAE), Cuba  
**Faculty:** Facultad de Ingeniería Automática y Biomédica

---

## Acknowledgments

This work was developed as part of the undergraduate program in Automatic Engineering at CUJAE.

---

*This repository preserves the original work as defended in 2022. For questions about the system or requests for additional documentation, please contact the author.*

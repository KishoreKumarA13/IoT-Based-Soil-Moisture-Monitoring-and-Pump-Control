# IoT Soil Moisture Monitoring & Pump Control

**Project period:** October–November 2025  
**Platform:** ESP32 · Arduino IDE · Blynk IoT

An ESP32-based irrigation controller that monitors an analog soil-moisture sensor, switches a pump through a relay, and provides monitoring and manual control through the Blynk mobile app. Automatic control uses a two-threshold hysteresis band.

> **Hardware check before powering the pump:** The current circuit image shows the pump supply connected to the relay's **NC** contact, while the firmware defines RELAY_ON as HIGH and treats that state as “pump on.” Relay module input polarity and NO/NC wiring determine the real behavior. Verify the relay module datasheet and test the contact states with the pump disconnected before operating the pump. Update the diagram or firmware if the real wiring does not match.

## Project photos and wiring

![ESP32 soil-moisture pump-control prototype](Images/Hardware_Setup.jpg)

![Circuit diagram for the ESP32 soil-moisture pump-control project](Images/Circuit_Diagram.png)

The wiring image is 850 × 440 pixels. Use it as a reference, and verify the relay contacts and power ratings against your actual module and pump.

## Features

- Reads soil moisture through the ESP32 ADC and reports a percentage to Blynk.
- Starts automatic irrigation at or below **30%** moisture and stops at or above **40%**.
- Supports manual pump control and a user-selected timer from Blynk.
- Limits continuous pump operation to **10 minutes** in either mode.
- Uses non-blocking Blynk timer callbacks for sensor polling and pump safety checks.
- Supports sensor calibration through dry and wet ADC reference values.

## Hardware and pin map

| Component / signal | ESP32 connection | Notes |
| --- | --- | --- |
| Soil sensor analog output (AO) | GPIO 34 | ADC input; check that the sensor output stays within ESP32 input limits. |
| Relay module input (IN) | GPIO 25 | Firmware currently defines RELAY_ON = HIGH and RELAY_OFF = LOW; adjust only after checking the relay module. |
| Soil sensor VCC / GND | Supply / common GND | Use the sensor's rated supply voltage. |
| Relay module VCC / GND | Supply / common GND | Follow the module's voltage and isolation requirements. |
| Pump contacts | Relay COM and verified NO/NC contact | The repository diagram currently shows NC; confirm the physical wiring before use. |

Use a suitable separate supply for the pump if required by its rating. Do not power a pump directly from an ESP32 GPIO. Keep the grounds and relay isolation arranged according to the hardware module documentation.

## Blynk datastreams

| Virtual pin | Direction | Purpose |
| --- | --- | --- |
| V0 | App → ESP32 | Manual pump switch (0 = off, 1 = on). |
| V1 | ESP32 → App | Calculated soil-moisture percentage. |
| V2 | App → ESP32 | Manual pump timer in seconds; firmware clamps it to 0–3600 seconds. |

Automatic mode starts the pump when moisture is **≤ 30%** and stops it when moisture is **≥ 40%**. Between 30% and 40%, the current automatic state is retained to prevent rapid relay switching. Manual control takes precedence while enabled.

## Safety behavior

- A maximum runtime of 10 minutes switches the pump off.
- When automatic operation reaches that limit, an automatic safety lockout prevents an immediate restart. It resets after the reading reaches the 40% stop threshold.
- When manual operation reaches the limit or its selected timer expires, the pump is switched off and the Blynk switch is reset.
- The firmware cannot protect against every electrical or plumbing fault. Use a correctly rated relay, power supply, fuse, and pump, and supervise initial tests.

## Calibration

The source file defines DRY_RAW and WET_RAW as the ADC readings for dry and wet soil. The current defaults are 4095 (dry) and 0 (wet), and may not match your sensor or ADC setup.

1. Open Source_Code/smart_pump.ino and note the raw ADC value in the Serial Monitor for dry soil.
2. Repeat with soil at the wet condition you want to represent as 100%.
3. Set DRY_RAW and WET_RAW to those measured values.
4. Confirm that the displayed percentage rises as the soil gets wetter. If it moves in the opposite direction, check the two reference values and sensor output.

## Setup and upload

1. Install the ESP32 board support package and the Blynk library in Arduino IDE.
2. Create a Blynk template, device, and datastreams for V0, V1, and V2.
3. Copy the template ID, template name, device auth token, Wi-Fi SSID, and password into the marked placeholders in Source_Code/smart_pump.ino. Keep real credentials private; do not commit them.
4. Check the sensor and relay pin definitions, calibrate the sensor, and set relay polarity based on the module datasheet and verified wiring.
5. With the pump disconnected, verify relay states and confirm that the pump would be off during startup and safety shutdown.
6. Select the correct ESP32 board and serial port, upload the sketch, and open Serial Monitor at 115200 baud.
7. Confirm Blynk connectivity, sensor readings, manual switching, automatic thresholds, timer expiry, and the runtime cutoff before connecting the pump.

## Repository structure

~~~text
IoT-Based-Soil-Moisture-Monitoring-and-Pump-Control/
├── Documentation/Project_Report.pdf
├── Images/
│   ├── Circuit_Diagram.png
│   └── Hardware_Setup.jpg
├── Source_Code/smart_pump.ino
├── Components_List.md
├── LICENSE
└── README.md
~~~

## Limitations & future work

- Moisture readings depend on the sensor, soil type, placement, and calibration; one sensor may not represent an entire planting area.
- Automatic control uses fixed thresholds and does not account for weather, plant type, or water availability.
- Remote monitoring and manual control depend on Wi-Fi and the Blynk service.
- The relay-contact wiring and active state must be verified on the actual hardware; the repository diagram and firmware settings need to agree.
- Possible extensions include data logging, alerts, weather-aware scheduling, multiple sensor zones, and a refined enclosure and power design.

## Project report

See the submitted [project report](Documentation/Project_Report.pdf).

## Author

**Kishore Kumar A**  
Electronics and Instrumentation Engineering, Madras Institute of Technology

## License

This project is available under the [MIT License](LICENSE).

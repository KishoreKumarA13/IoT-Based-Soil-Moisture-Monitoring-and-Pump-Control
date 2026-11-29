/************************************************************
 * IoT-Based Soil Moisture Monitoring & Pump Control
 * Platform: ESP32
 * IoT Dashboard: Blynk
 *
 * Features:
 * - Automatic irrigation with hysteresis
 * - Manual pump control via Blynk
 * - Configurable manual timer
 * - Automatic and manual pump runtime safety
 * - Calibratable soil moisture measurement
 * - Non-blocking timer-based operation
 ************************************************************/

// -------- BLYNK CONFIGURATION --------

#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Irrigation"
#define BLYNK_AUTH_TOKEN   "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// -------- WI-FI CONFIGURATION --------

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// -------- HARDWARE CONFIGURATION --------

#define SOIL_SENSOR_PIN 34
#define RELAY_PIN       25

// Change these if your relay module is active LOW.
const int RELAY_ON  = HIGH;
const int RELAY_OFF = LOW;

// -------- SOIL SENSOR CALIBRATION --------

// Replace these with experimentally measured values.
// These defaults preserve the direction of your original mapping.

const int DRY_RAW = 4095;
const int WET_RAW = 0;

// -------- AUTOMATIC CONTROL THRESHOLDS --------

const int PUMP_ON_THRESHOLD  = 30;
const int PUMP_OFF_THRESHOLD = 40;

// -------- SAFETY CONFIGURATION --------

// Maximum continuous pump operation in either mode.
const unsigned long MAX_PUMP_RUNTIME =
    10UL * 60UL * 1000UL;  // 10 minutes

// -------- GLOBAL VARIABLES --------

int moistureLevel = 0;
int moisturePercentage = 0;

int timerSeconds = 0;

bool manualMode = false;
bool automaticPumpRunning = false;
bool pumpRunning = false;

bool automaticSafetyLockout = false;

unsigned long pumpStartTime = 0;
unsigned long manualStartTime = 0;

unsigned long manualDuration = 0;

BlynkTimer timer;

// ==========================================================
// PUMP CONTROL
// ==========================================================

void setPump(bool state)
{
    if (state == pumpRunning)
        return;

    pumpRunning = state;

    digitalWrite(RELAY_PIN, state ? RELAY_ON : RELAY_OFF);

    if (state)
    {
        pumpStartTime = millis();

        Serial.println("Pump ON");
    }
    else
    {
        Serial.println("Pump OFF");
    }
}

// ==========================================================
// SOIL MOISTURE CONVERSION
// ==========================================================

int calculateMoisturePercentage(int rawValue)
{
    int percentage = map(rawValue, DRY_RAW, WET_RAW, 0, 100);

    percentage = constrain(percentage, 0, 100);

    return percentage;
}

// ==========================================================
// MANUAL CONTROL - BLYNK V0
// ==========================================================

BLYNK_WRITE(V0)
{
    int buttonState = param.asInt();

    if (buttonState == 1)
    {
        manualMode = true;

        manualStartTime = millis();

        // Manual timer selected from Blynk V2.
        if (timerSeconds > 0)
        {
            manualDuration =
                (unsigned long)timerSeconds * 1000UL;
        }
        else
        {
            // No user-selected timer.
            manualDuration = 0;
        }

        automaticPumpRunning = false;

        setPump(true);

        Serial.println("Manual mode activated");
    }
    else
    {
        manualMode = false;

        manualDuration = 0;

        setPump(false);

        Serial.println("Manual mode deactivated");
    }
}

// ==========================================================
// MANUAL TIMER CONFIGURATION - BLYNK V2
// ==========================================================

BLYNK_WRITE(V2)
{
    timerSeconds = param.asInt();

    // Prevent negative timer values.
    if (timerSeconds < 0)
    {
        timerSeconds = 0;
    }

    // Limit requested duration to 1 hour.
    if (timerSeconds > 3600)
    {
        timerSeconds = 3600;
    }

    Serial.print("Manual timer setting: ");
    Serial.print(timerSeconds);
    Serial.println(" seconds");
}

// ==========================================================
// SOIL MONITORING & AUTOMATIC CONTROL
// ==========================================================

void checkSoil()
{
    moistureLevel = analogRead(SOIL_SENSOR_PIN);

    moisturePercentage =
        calculateMoisturePercentage(moistureLevel);

    // Send moisture percentage to Blynk.
    Blynk.virtualWrite(V1, moisturePercentage);

    Serial.print("Raw sensor value: ");
    Serial.print(moistureLevel);

    Serial.print(" | Moisture: ");
    Serial.print(moisturePercentage);
    Serial.println("%");

    // Automatic control is disabled during manual operation.
    if (manualMode)
    {
        return;
    }

    // Reset automatic safety lockout only when
    // moisture reaches the automatic OFF threshold.
    if (automaticSafetyLockout &&
        moisturePercentage >= PUMP_OFF_THRESHOLD)
    {
        automaticSafetyLockout = false;

        Serial.println("Automatic safety lockout reset");
    }

    // Do not allow the automatic pump to restart
    // while safety lockout is active.
    if (automaticSafetyLockout)
    {
        setPump(false);

        return;
    }

    // Hysteresis-based automatic control.
    if (!automaticPumpRunning &&
        moisturePercentage <= PUMP_ON_THRESHOLD)
    {
        automaticPumpRunning = true;

        setPump(true);

        Serial.println("Automatic irrigation activated");
    }
    else if (automaticPumpRunning &&
             moisturePercentage >= PUMP_OFF_THRESHOLD)
    {
        automaticPumpRunning = false;

        setPump(false);

        Serial.println("Automatic irrigation stopped");
    }
}

// ==========================================================
// PUMP SAFETY & MANUAL TIMER
// ==========================================================

void checkPumpTimer()
{
    if (!pumpRunning)
    {
        return;
    }

    unsigned long elapsedTime =
        millis() - pumpStartTime;

    // Independent maximum runtime safety.
    if (elapsedTime >= MAX_PUMP_RUNTIME)
    {
        setPump(false);

        if (manualMode)
        {
            manualMode = false;

            manualDuration = 0;

            Blynk.virtualWrite(V0, 0);

            Serial.println("Manual runtime safety shutdown");
        }
        else
        {
            automaticPumpRunning = false;

            automaticSafetyLockout = true;

            Serial.println("Automatic runtime safety shutdown");
        }

        return;
    }

    // Manual timer check.
    if (manualMode && manualDuration > 0)
    {
        unsigned long manualElapsed =
            millis() - manualStartTime;

        if (manualElapsed >= manualDuration)
        {
            setPump(false);

            manualMode = false;

            manualDuration = 0;

            Blynk.virtualWrite(V0, 0);

            Serial.println("Manual timer expired");
        }
    }
}

// ==========================================================
// SETUP
// ==========================================================

void setup()
{
    Serial.begin(115200);

    // Initialize relay in the OFF state.
    pinMode(RELAY_PIN, OUTPUT);

    digitalWrite(RELAY_PIN, RELAY_OFF);

    pumpRunning = false;

    // Initialize sensor pin.
    pinMode(SOIL_SENSOR_PIN, INPUT);

    // Connect to Blynk and Wi-Fi.
    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

    // Periodic sensor monitoring.
    timer.setInterval(3000L, checkSoil);

    // Pump safety and timer monitoring.
    timer.setInterval(500L, checkPumpTimer);

    Serial.println("Smart irrigation system initialized");
}

// ==========================================================
// MAIN LOOP
// ==========================================================

void loop()
{
    Blynk.run();

    timer.run();
}

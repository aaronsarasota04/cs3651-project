
#include <Adafruit_BME280.h>
#include <Adafruit_LTR390.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "weather_model.h"

Adafruit_BME280 bme;
Adafruit_LTR390 ltr;
LiquidCrystal_I2C lcd(0x27, 16, 2);
HTTPClient http;

const char *ssid = "GTother";
const char *password = 
const char *serverUrl = "http://10.90.208.132:5000/bme280ltr390/data";

const float WFAC = 1.0;

// Neural network sampling
const unsigned long MODEL_INTERVAL = 600000UL;

unsigned long lastModelSample = 0;

float tempHistory[4];
float pressureHistory[4];
float humidityHistory[4];

int historyCount = 0;

float predictedTemperature = NAN;
bool forecastReady = false;


// ==================================
// SEND SENSOR DATA TO SERVER
// ==================================

void sendSensorData(float temperature,
                    float humidity,
                    float pressure,
                    float lux,
                    float uvIndex) {

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wi-Fi disconnected.");
        return;
    }

    String jsonPayload = "{";

    jsonPayload += "\"temperature\":" + String(temperature, 2) + ",";
    jsonPayload += "\"humidity\":" + String(humidity, 2) + ",";
    jsonPayload += "\"pressure\":" + String(pressure, 2) + ",";
    jsonPayload += "\"light\":" + String(lux, 2) + ",";
    jsonPayload += "\"uv_index\":" + String(uvIndex, 2) + ",";
    jsonPayload += "\"prediction_available\":";
    jsonPayload += forecastReady ? "true" : "false";
    jsonPayload += ",\"predicted_temperature\":";

    if (forecastReady) {
    jsonPayload += String(predictedTemperature, 2);
    } else {
    jsonPayload += "null";
    }

    jsonPayload += "}";

    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");

    int httpResponseCode = http.POST(jsonPayload);

    Serial.println(jsonPayload);

    if (httpResponseCode > 0) {
        Serial.print("HTTP Response: ");
        Serial.println(httpResponseCode);
        Serial.println(http.getString());
    } else {
        Serial.println(http.errorToString(httpResponseCode));
    }

    http.end();
}


// ==================================
// UPDATE WEATHER MODEL
// ==================================

void updateWeatherModel(float temperature,
                        float humidity,
                        float pressure) {

    // Shift previous observations
    for (int i = 3; i > 0; i--) {
        tempHistory[i] = tempHistory[i - 1];
        pressureHistory[i] = pressureHistory[i - 1];
        humidityHistory[i] = humidityHistory[i - 1];
    }

    // Store latest observation
    tempHistory[0] = temperature;

    // Convert pressure from mbar to inHg
    pressureHistory[0] = pressure / 33.8638867f;

    humidityHistory[0] = humidity;

    if (historyCount < 4) {
        historyCount++;
    }

    // Wait for four observations
    if (historyCount < 4) {

        forecastReady = false;

        Serial.print("Collecting data: ");
        Serial.print(historyCount);
        Serial.println("/4 observations");

        return;
    }

    // Match Python feature order exactly
    float input[12] = {

        tempHistory[0],
        pressureHistory[0],
        humidityHistory[0],

        tempHistory[1],
        tempHistory[2],
        tempHistory[3],

        pressureHistory[1],
        pressureHistory[2],
        pressureHistory[3],

        humidityHistory[1],
        humidityHistory[2],
        humidityHistory[3]
    };

    predictedTemperature = predictTemperature(input);

    forecastReady = true;

    Serial.print("Predicted temperature in 10 minutes: ");
    Serial.print(predictedTemperature);
    Serial.println(" F");
}


// ==================================
// SETUP
// ==================================

void setup() {

    // SERIAL INITIALIZATION

    Serial.begin(115200);


    // I2C INITIALIZATION

    Wire.begin(14, 21);


    // BME280 INITIALIZATION

    Serial.println("Initializing BME280...");

    if (!bme.begin(0x77, &Wire)) {

        Serial.println("BME280 not detected! Check wiring.");

        while (1) {
            delay(10);
        }
    }

    Serial.println("BME280 initialized successfully!");


    // LTR390 INITIALIZATION

    Serial.println("Initializing LTR390...");

    if (!ltr.begin()) {

        Serial.println("LTR390 not detected! Check wiring.");

        while (1) {
            delay(10);
        }
    }

    Serial.println("LTR390 initialized successfully!");

    ltr.setGain(LTR390_GAIN_3);
    ltr.setResolution(LTR390_RESOLUTION_18BIT);
    ltr.setMode(LTR390_MODE_ALS);


    // LCD INITIALIZATION

    Serial.println("Initializing LCD...");

    lcd.init();
    lcd.backlight();
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Weather Station");

    lcd.setCursor(0, 1);
    lcd.print("Initializing...");

    Serial.println("LCD initialized successfully!");


    // WIFI INITIALIZATION

    Serial.println();
    Serial.print("[WiFi] Connecting to ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);

    int tryDelay = 500;
    int numberOfTries = 20;

    bool wifiConnected = false;

    while (numberOfTries > 0) {

        if (WiFi.status() == WL_CONNECTED) {

            wifiConnected = true;

            Serial.println("[WiFi] Connected!");

            Serial.print("[WiFi] IP address: ");
            Serial.println(WiFi.localIP());

            break;
        }

        Serial.print("[WiFi] Connecting... Status: ");
        Serial.println(WiFi.status());

        delay(tryDelay);

        numberOfTries--;
    }

    if (!wifiConnected) {

        Serial.println("[WiFi] Connection timed out!");

        WiFi.disconnect();

        Serial.println("Continuing with offline operation...");
    }


    // NEURAL NETWORK INITIALIZATION

    lastModelSample = 0;

    historyCount = 0;

    forecastReady = false;

    predictedTemperature = NAN;

    Serial.println();
    Serial.println("==============================");
    Serial.println("WEATHER PREDICTION MODEL");
    Serial.println("==============================");

    Serial.println("Architecture: 12 -> 16 -> 8 -> 1");
    Serial.println("Inference: ESP32 C++");
    Serial.println("Sampling interval: 10 minutes");
    Serial.println("Warmup period: 30 minutes");

    Serial.println();
    Serial.println("Weather prediction model initialized.");
    Serial.println("Collecting first 30 minutes of data...");


    // READY

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Station Ready");

    lcd.setCursor(0, 1);
    lcd.print("Collecting data");

    Serial.println("ESP32 setup complete!");
}


// ==================================
// MAIN LOOP
// ==================================

void loop() {

    // ==================================
    // READ WEATHER SENSORS
    // ==================================

    float temperature =
        (bme.readTemperature() * 9.0 / 5.0) + 32.0;

    float humidity = bme.readHumidity();

    float pressure =
        bme.readPressure() / 100.0F;


    // ==================================
    // READ AMBIENT LIGHT (ALS MODE)
    // ==================================

    ltr.setGain(LTR390_GAIN_1); //gain=1
    ltr.setResolution(LTR390_RESOLUTION_20BIT); // INT=4
    ltr.setMode(LTR390_MODE_ALS);

    delay(500);

    uint32_t rawLight = ltr.readALS();

    float lux = (0.6 * rawLight) / (1.0 * 4.0) * WFAC;


    // ==================================
    // READ UV SENSOR (UVS MODE)
    // ==================================

    ltr.setGain(LTR390_GAIN_18);
    ltr.setResolution(LTR390_RESOLUTION_20BIT);
    ltr.setMode(LTR390_MODE_UVS);

    delay(500);

    uint32_t rawUV = ltr.readUVS();

    float uvIndex = rawUV / 2300.0;


    // Return sensor to ALS mode
    ltr.setMode(LTR390_MODE_ALS);


    // ==================================
    // SERIAL UV OUTPUT
    // ==================================

    Serial.print("Raw UV Count: ");
    Serial.println(rawUV);

    Serial.print("UV Index: ");
    Serial.println(uvIndex, 2);


    // ==================================
    // MODEL SAMPLING EVERY 10 MINUTES
    // ==================================

    if (lastModelSample == 0 ||
        millis() - lastModelSample >= MODEL_INTERVAL) {

        lastModelSample = millis();

        updateWeatherModel(
            temperature,
            humidity,
            pressure
        );
    }

    // ==================================
    // SEND EVERY SENSOR READING TO SERVER
    // ==================================

    sendSensorData(
        temperature,
        humidity,
        pressure,
        lux,
        uvIndex
    );


    // ==================================
    // SCREEN 1: TEMPERATURE + HUMIDITY
    // ==================================

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(temperature, 2);
    lcd.print(" F");

    lcd.setCursor(0, 1);
    lcd.print("Humidity: ");
    lcd.print(humidity, 1);
    lcd.print("%");

    delay(2500);


    // ==================================
    // SCREEN 2: PRESSURE
    // ==================================

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Pressure:");

    lcd.setCursor(0, 1);
    lcd.print(pressure, 2);
    lcd.print(" mBar");

    delay(2500);


    // ==================================
    // SCREEN 3: AMBIENT LIGHT
    // ==================================

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Light (lux):");

    lcd.setCursor(0, 1);
    lcd.print(lux, 2);

    delay(2500);


    // ==================================
    // SCREEN 4: UV INDEX
    // ==================================

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("UV Index:");

    lcd.setCursor(0, 1);
    lcd.print(uvIndex, 2);

    delay(2500);


    // ==================================
    // SCREEN 5: AI PREDICTION
    // ==================================

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("AI Forecast:");

    lcd.setCursor(0, 1);

    if (forecastReady) {
        lcd.print(predictedTemperature, 2);
        lcd.print(" F");
    } else {
        lcd.print("Collecting data");
    }

    delay(2500);
}
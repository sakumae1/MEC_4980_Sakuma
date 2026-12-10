#include <Arduino.h>
#include <math.h>

// NOTE: Timing values were done for Demo Video

// heater pin
const int heaterEnable = 12;

// pump pin
const int pumpEnable = 9;

// auger pin
const int augerEnable = 10;

// agitator pin
const int agitatorEnable = 11;

// thermistor pin
const int thermistorPin = 18; // A0 on Feather
const float SERIES_RESISTOR = 100000.0;
const float NOMINAL_RESISTANCE = 100000.0;
const float NOMINAL_TEMPERATURE = 298.15; // Standard temp in Kelvin

const float BETA = 3950.0;

unsigned long lastTempRead = 0;
const unsigned long TEMP_INTERVAL = 1000;
const float TARGET_TEMPERATURE = 37; // Target temp in degrees C

// temperature function
float readTemperature() {

    int adcValue = analogRead(thermistorPin);

    // Check for invalid ADC readings
    if (adcValue <= 0 || adcValue >= 4095) {
        return NAN;
    }

    // Calculate thermistor resistance
    float resistance = SERIES_RESISTOR * ((float)adcValue / (4095.0 - adcValue));

    // Calculate temperature using Beta equation
    float steinhart = resistance / NOMINAL_RESISTANCE;

    steinhart = log(steinhart);
    steinhart /= BETA;
    steinhart += 1.0 / NOMINAL_TEMPERATURE;
    steinhart = 1.0 / steinhart;

    return steinhart - 273.15;
}


// time keeping function
void timedWait(unsigned long duration, bool senseTemperature = false) {

    unsigned long startTime = millis();

    while (millis() - startTime < duration) {

        if (senseTemperature && millis() - lastTempRead >= TEMP_INTERVAL) {

            lastTempRead = millis();

            float temperature = readTemperature();

            if (isnan(temperature)) {
                Serial.println("Invalid thermistor reading");
            }
            else {
                Serial.print("Temperature: ");
                Serial.print(temperature);
                Serial.println(" C");
            }
        }
    }
}

// setup
void setup () {
    Serial.begin(115200);


    pinMode(heaterEnable, OUTPUT);
    pinMode(pumpEnable, OUTPUT);
    pinMode(augerEnable, OUTPUT);
    pinMode(agitatorEnable, OUTPUT);

    pinMode(thermistorPin, INPUT);

    analogReadResolution(12);

    analogWrite(heaterEnable, 0);

    analogWrite(pumpEnable, 0);
    analogWrite(augerEnable, 0);
    analogWrite(agitatorEnable, 0);
    delay(10000);
    Serial.println("System Ready");
}

// main loop
void loop () {

    // reset temp timer
    lastTempRead = millis();

    // turn heater on
    analogWrite(heaterEnable, 255);
    Serial.println("Heater On");

    unsigned long heatingStartTime = millis();
    float temperature = readTemperature();

    // Continue heating until target temperature or max heating time is reached
    while (temperature < TARGET_TEMPERATURE &&
           millis() - heatingStartTime < 120000) { // (Demo max heating time = 120000ms) (actual max heating time = 720000)

        if (millis() - lastTempRead >= TEMP_INTERVAL) {

            lastTempRead = millis();

            temperature = readTemperature();

            if (isnan(temperature)) {
                Serial.println("Invalid thermistor reading");
            }
            else {
                Serial.print("Temperature: ");
                Serial.print(temperature);
                Serial.println(" C");
            }
        }
    }

    // turn heater off
    analogWrite(heaterEnable, 0);
    Serial.println("Heater Off");

    if (!isnan(temperature) && temperature >= TARGET_TEMPERATURE) {
        Serial.println("Target Temperature Reached");
    }
    else {
        Serial.println("Maximum Heating Time Reached");
    }

    timedWait(2000);
    



    // turn on pump
    analogWrite(pumpEnable, 255);
    Serial.println("Pump On");
    timedWait(120000); // TIMED: for 6 oz of water run for ~240000 ms or 4 minutes (Demo uses 2 minutes for 3 oz of water)

    // turn off pump
    analogWrite(pumpEnable, 0);
    Serial.println("Pump Off");
    timedWait(2000);

    // turn on auger and agitator on
    analogWrite(augerEnable, 225);

    analogWrite(agitatorEnable, 100);
    Serial.println("Auger & Agitator On");

    timedWait(10000); // timed to dispence an appropriate amount of powder for 6 oz of water

    // turn auger off while keeping agitator on
    analogWrite(augerEnable, 0);
    Serial.println("Auger Off");
    timedWait(5000);

    // turn off agitator
    analogWrite(agitatorEnable, 0);
    Serial.println("Agitator Off");
    timedWait(10000);

    // sequence stopped afer 1 cycle
    Serial.println("Cycle Complete");

    // stop loop
    while(true) {
        // do nothing
    }
}
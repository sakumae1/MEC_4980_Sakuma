#include <Arduino.h>
#include <math.h>

// ---------------- PIN ASSIGNMENTS ----------------

// Inputs
const int buttonPin = 4;
const int thermistorPin = 18;

// Status LEDs
const int redLED = 5;
const int greenLED = 6;
const int blueLED = 9;
const int yellowLED = 10;

// Output controls

// heaterPin currently unused, will be used to contol heating element in future
const int heaterPin = 11;

const int pumpStepPin = 12;
const int pumpDirPin = 15;

const int augerStepPin = 13;
const int augerDirPin = 16;

const int agitatorStepPin = 14;
const int agitatorDirPin = 17;

unsigned long lastPumpStep = 0;
unsigned long lastAugerStep = 0;
unsigned long lastAgitatorStep = 0;

// ---------------- THERMISTOR ----------------

const float SERIES_RESISTOR = 10000.0;
const float NOMINAL_RESISTANCE = 10000.0;
const float NOMINAL_TEMPERATURE = 298.15;
const float BETA = 3950.0;
const float TARGET_TEMPERATURE = 30.0;

// mor realistic target temp
//const float TARGET_TEMPERATURE = 40.0;

// ---------------- TIMING ----------------

// just DEMO values, would need testing to confirm
const unsigned long DEBOUNCE_DELAY = 50;
const unsigned long TEMP_INTERVAL = 1000;

const unsigned long MAX_HEAT_TIME = 30000;
const unsigned long PUMP_TIME = 5000;
const unsigned long WATER_TO_POWDER_DELAY = 3000;
const unsigned long AUGER_TIME = 5000;
const unsigned long AGITATOR_TIME = 10000;


// ---------------- SYSTEM STATES ----------------

enum MachineState {
  IDLE,
  HEATING,
  PUMPING,
  WAITING,
  DISPENSING_POWDER,
  COMPLETE,
  ERROR
};

MachineState currentState = IDLE;

// ---------------- VARIABLES ----------------

unsigned long stateStartTime = 0;
unsigned long lastTempRead = 0;

float waterTemperature = NAN;

int buttonState = HIGH;
int lastButtonReading = HIGH;
unsigned long lastDebounceTime = 0;

// ---------------- TEMPERATURE FUNCTION ----------------

float readTemperature() {

  int adcValue = analogRead(thermistorPin);

  if (adcValue <= 0 || adcValue >= 4095) {
    return NAN;
  }

  float resistance = SERIES_RESISTOR *
                    ((float)adcValue / (4095.0 - adcValue));

  float steinhart = resistance / NOMINAL_RESISTANCE;

  steinhart = log(steinhart);
  steinhart /= BETA;
  steinhart += 1.0 / NOMINAL_TEMPERATURE;
  steinhart = 1.0 / steinhart;

  return steinhart - 273.15;
}

// ---------------- OUTPUT CONTROL ----------------

void allOutputsOff() {

  digitalWrite(redLED, LOW);
  digitalWrite(greenLED, LOW);
  digitalWrite(blueLED, LOW);
  digitalWrite(yellowLED, LOW);

  digitalWrite(heaterPin, LOW);

  digitalWrite(pumpStepPin, LOW);
  digitalWrite(augerStepPin, LOW);
  digitalWrite(agitatorStepPin, LOW);
}

// ---------------- START CYCLE ----------------

void startCycle() {

  allOutputsOff();

  currentState = HEATING;
  stateStartTime = millis();

  digitalWrite(redLED, HIGH);
  digitalWrite(heaterPin, HIGH);

  Serial.println("Cycle Started");
  Serial.println("Heating Reservoir");
}

// ---------------- STATE TRANSITIONS ----------------

void enterPumpingState() {

  allOutputsOff();

  currentState = PUMPING;
  stateStartTime = millis();

  digitalWrite(blueLED, HIGH);

  Serial.println("Target Temperature Reached");
  Serial.println("Water Pump ON");
}

void enterWaitingState() {

  allOutputsOff();

  currentState = WAITING;
  stateStartTime = millis();

  Serial.println("Water Dispensing Complete");
  Serial.println("Waiting 3 Seconds Before Powder Dispensing");
}

void enterPowderState() {

  allOutputsOff();

  currentState = DISPENSING_POWDER;
  stateStartTime = millis();

  digitalWrite(yellowLED, HIGH);

  Serial.println("Starting Powder Dispensing");
  Serial.println("Auger Motor ON");
  Serial.println("Agitation Motor ON");
}

void enterCompleteState() {

  allOutputsOff();

  currentState = COMPLETE;

  digitalWrite(greenLED, HIGH);

  Serial.println("Powder Dispensing Complete");
  Serial.println("Cycle Complete");
}

void enterErrorState() {

  allOutputsOff();

  currentState = ERROR;

  Serial.println("ERROR: Cycle Stopped");
  Serial.println("Check Temperature Sensor or Heating System");
}

void runStepper(int stepPin,
                unsigned long &lastStep,
                unsigned long stepInterval) {

  unsigned long currentTime = micros();

  if (currentTime - lastStep >= stepInterval) {

    digitalWrite(stepPin, HIGH);
    delayMicroseconds(3);
    digitalWrite(stepPin, LOW);

    lastStep = currentTime;
  }
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(blueLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);

  pinMode(heaterPin, OUTPUT);

  pinMode(pumpStepPin, OUTPUT);
  pinMode(pumpDirPin, OUTPUT);


  pinMode(augerStepPin, OUTPUT);
  pinMode(augerDirPin, OUTPUT);


  pinMode(agitatorStepPin, OUTPUT);
  pinMode(agitatorDirPin, OUTPUT);

  // Set rotation directions
  digitalWrite(pumpDirPin, HIGH);
  digitalWrite(augerDirPin, HIGH);
  digitalWrite(agitatorDirPin, HIGH);


  analogReadResolution(12);

  waterTemperature = readTemperature();
  lastTempRead = millis();

  allOutputsOff();

  Serial.println("System Ready");
}

// ---------------- MAIN LOOP ----------------

void loop() {

  // BUTTON CONTROL AND DEBOUNCING

  int reading = digitalRead(buttonPin);

  if (reading != lastButtonReading) {
    lastDebounceTime = millis();
  }

  if (millis() - lastDebounceTime > DEBOUNCE_DELAY) {

    if (reading != buttonState) {

      buttonState = reading;

      if (buttonState == LOW) {

        if (currentState == IDLE ||
            currentState == COMPLETE ||
            currentState == ERROR) {

          startCycle();
        }
      }
    }
  }

  lastButtonReading = reading;

  // TEMPERATURE MONITORING

  if (millis() - lastTempRead >= TEMP_INTERVAL) {

    lastTempRead = millis();

    waterTemperature = readTemperature();

    if (isnan(waterTemperature)) {
      Serial.println("Temperature Sensor: Invalid Reading");
    } else {
      Serial.print("Water Temperature: ");
      Serial.print(waterTemperature);
      Serial.println(" C");
    }
  }

  // MACHINE STATE CONTROL

  switch (currentState) {

    case IDLE:
      // Wait for start button
      break;

    case HEATING:

      if (isnan(waterTemperature)) {
        enterErrorState();
      }

      else if (waterTemperature >= TARGET_TEMPERATURE) {
        enterPumpingState();
      }

      else if (millis() - stateStartTime >= MAX_HEAT_TIME) {
        Serial.println("Heating Timeout");
        enterErrorState();
      }

      break;

    case PUMPING:

      runStepper(pumpStepPin, lastPumpStep, 1000);

      if (millis() - stateStartTime >= PUMP_TIME) {
        enterWaitingState();
      }
    
      break;

    case WAITING:

    if (millis() - stateStartTime >= WATER_TO_POWDER_DELAY) {
      enterPowderState();
    }

    break;

    case DISPENSING_POWDER:

      // Run auger for 5 seconds
      if (millis() - stateStartTime < AUGER_TIME) {
        runStepper(augerStepPin, lastAugerStep, 1000);
      }

      // Run agitator for 10 seconds
      if (millis() - stateStartTime < AGITATOR_TIME) {
        runStepper(agitatorStepPin, lastAgitatorStep, 2000);
      }

      // Finish only after both motors have completed
      if (millis() - stateStartTime >= AGITATOR_TIME) {
        enterCompleteState();
      }

      break;

    case COMPLETE:
      // Green LED stays on until another cycle starts
      break;

    case ERROR:
      // All outputs remain off until another cycle starts
      break;
  }
}
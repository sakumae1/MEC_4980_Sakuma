#include <Arduino.h>
#include <math.h>

// pump pin
const int pumpEnable = 9;

// auger pin
const int augerEnable = 10;

// agitator pin
const int agitatorEnable = 11;


void setup () {
    pinMode(pumpEnable, OUTPUT);
    pinMode(augerEnable, OUTPUT);
    pinMode(agitatorEnable, OUTPUT);
    
    analogWrite(pumpEnable, 0);
    analogWrite(augerEnable, 0);
    analogWrite(agitatorEnable, 0);
}

void loop () {
    // turn on pump
    analogWrite(pumpEnable, 200);
    delay(5000);

    // turn off pump
    analogWrite(pumpEnable, 0);
    delay(3000);

    // turn on auger and agitator on
    analogWrite(augerEnable, 100);
    analogWrite(agitatorEnable, 100);

    delay(5000);

    // turn auger off while keeping agitator on
    analogWrite(augerEnable, 0);
    delay(5000);

    // turn off agitator
    analogWrite(agitatorEnable, 0);
    
    delay(10000);
}
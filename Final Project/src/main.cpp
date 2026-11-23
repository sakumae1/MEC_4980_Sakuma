#include <Arduino.h>
#include <math.h>

// pump pin
int ch1 = 9;


void setup () {
    
}

void loop () {
    analogWrite(ch1, 100);
}
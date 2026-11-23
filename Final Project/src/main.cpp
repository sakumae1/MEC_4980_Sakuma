#include <Arduino.h>
#include <math.h>

// pump pin
int ch1 = 9;

// auger pin
int ch2 = 10;


void setup () {
    
}

void loop () {
    // turn on pump
    analogWrite(ch1, 100);

    delay(5000);

    // turn off pump
    analogWrite(ch1, 0);

    delay(1000);

    // turn on auger
    analogWrite(ch2, 100);

    delay(5000);

    // turn off auger
    analogWrite(ch2, 0);

}
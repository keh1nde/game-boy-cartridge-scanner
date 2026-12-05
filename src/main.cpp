//
// Created by Kehinde Adeoso on 11/7/26.
//


#include <Arduino.h>


void setup() { pinMode(8, OUTPUT); }

void loop() {
	digitalWrite(8, HIGH); delay(1000);
	digitalWrite(8, LOW); delay(1000);
}
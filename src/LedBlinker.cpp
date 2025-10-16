// ledblinker.cpp
#include "ledblinker.h"

void initLED(int pin) {
  pinMode(pin, OUTPUT);
}

void blinkLED(int pin, int delayMs) {
  digitalWrite(pin, HIGH);
  delay(delayMs);
  digitalWrite(pin, LOW);
  delay(delayMs);
}
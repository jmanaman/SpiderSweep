#pragma once
#include <Arduino.h>

class LedBlinker {
public:
  void begin(int pinA, int pinB) { _a=pinA; _b=pinB; pinMode(_a,OUTPUT); pinMode(_b,OUTPUT); }
  void activity(bool on) { digitalWrite(_a, on); digitalWrite(_b, !on); }
  void off() { digitalWrite(_a, LOW); digitalWrite(_b, LOW); }
private:
  int _a=-1, _b=-1;
};
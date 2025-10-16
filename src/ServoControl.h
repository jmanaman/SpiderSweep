#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>

class ServoControl {
public:
  void begin(int pin);
  void update(uint32_t nowMs);

  // live tuning
  void setEnabled(bool en);
  bool getEnabled() const { return _enabled; }

  void setCenter(int c);
  int  getCenter() const { return _center; }

  void setSwing(int s);
  int  getSwing()  const { return _swing; }

  void setStepDelayMs(uint16_t ms);
  uint16_t getStepDelayMs() const { return _stepDelayMs; }

  void setPauseMs(uint32_t ms);
  uint32_t getPauseMs() const { return _pauseMs; }

  bool isMoving() const { return _moving; }

private:
  void attachIfNeeded_();
  void detachIfIdle_();
  void setTarget_(int trg);
  void stepToward_(uint32_t nowMs);

  Servo _servo;
  int  _pin = -1;

  // motion params
  int  _center = 90;
  int  _swing  = 30;         // ± around center
  uint16_t _stepDelayMs = 12; // time between 1-degree steps
  uint32_t _pauseMs = 800;   // pause at center between passes

  // runtime
  bool _enabled = true;
  bool _moving  = false;
  bool _phaseRight = true;
  int  _pos = 90;
  int  _target = 90;

  uint32_t _nextStepAt = 0;
  uint32_t _nextPhaseAt = 0;
  uint32_t _lastMotionAt = 0;

  bool _attached = false;
};
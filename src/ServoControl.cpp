#include "ServoControl.h"
#include <Arduino.h>
void ServoControl::begin(int pin) {
  _pin = pin;
  _center = 90;
  _swing  = 30;
  _stepDelayMs = 12;
  _pauseMs = 800;
  _pos = _target = _center;
  _phaseRight = true;
  _enabled = true;
  _moving = false;
  _attached = false;
}

void ServoControl::attachIfNeeded_() {
  if (_attached) return;
  _servo.setPeriodHertz(50);
  _servo.attach(_pin, 500, 2400);
  _servo.write(_pos);
  _attached = true;
}

void ServoControl::detachIfIdle_() {
  // detach 1.2s after last movement to reduce jitter/whine
  if (_attached && (millis() - _lastMotionAt) > 1200 && !_moving && _enabled) {
    _servo.detach();
    _attached = false;
  }
}

void ServoControl::setTarget_(int trg) {
  _target = constrain(trg, 0, 180);
  _moving = true;
  _nextStepAt = 0; // step ASAP
}

void ServoControl::stepToward_(uint32_t nowMs) {
  if (!_moving) return;
  if (nowMs < _nextStepAt) return;

  int step = (_target > _pos) ? 1 : -1;
  if (_target == _pos) {
    _moving = false;
    _nextPhaseAt = nowMs + _pauseMs; // dwell at center between passes
    return;
  }

  _pos += step;
  attachIfNeeded_();
  _servo.write(_pos);
  _lastMotionAt = nowMs;
  _nextStepAt = nowMs + _stepDelayMs;
}

void ServoControl::update(uint32_t nowMs) {
  if (!_enabled) { detachIfIdle_(); return; }

  // perform step if moving
  stepToward_(nowMs);

  // if not moving, decide next phase
  if (!_moving && nowMs >= _nextPhaseAt) {
    // pattern: center -> +swing -> center -> -swing -> center ...
    if (_pos != _center) {
      setTarget_(_center);
    } else {
      int swingTarget = _phaseRight ? (_center + _swing) : (_center - _swing);
      setTarget_(swingTarget);
      _phaseRight = !_phaseRight;
    }
  }
  detachIfIdle_();
}

// live tuners
void ServoControl::setEnabled(bool en) {
  _enabled = en;
  if (!en) { _moving = false; _nextPhaseAt = millis() + 0; } // stop pattern
}

void ServoControl::setCenter(int c) {
  _center = constrain(c, 0, 180);
  // keep position reasonable relative to new center
  if (!_moving) _pos = _center;
}

void ServoControl::setSwing(int s) {
  _swing = constrain(s, 0, 90);
}

void ServoControl::setStepDelayMs(uint16_t ms) {
  _stepDelayMs = (uint16_t)constrain((int)ms, 2, 100);
}

void ServoControl::setPauseMs(uint32_t ms) {
  _pauseMs = (uint16_t)constrain((int)ms,50, 8000);
}
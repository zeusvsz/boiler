// =============================================================
// File: Relay.h
// =============================================================
#pragma once
#include <Arduino.h>


class Relay {
  public:
    void begin(uint8_t pin, bool activeLow) {
      _pin = pin; 
      _activeLow = activeLow; 
      _state = false;
      pinMode(_pin, OUTPUT);
      off();
    }
    void on() { digitalWrite(_pin, _activeLow ? LOW : HIGH); _state = true; }
    void off() { digitalWrite(_pin, _activeLow ? HIGH : LOW); _state = false; }
    void toggle(){ _state ? off() : on(); }
    bool state() const { return _state; }
  private:
    uint8_t _pin    = 255;
    bool _activeLow = true;
    bool _state     = false;
};
// #include "TempSensor.h"
// #include "Config.h"
// #include <OneWire.h>
// #include <DallasTemperature.h>
// #include <LowPower.h>

// static OneWire oneWire(ONE_WIRE_BUS);
// static DallasTemperature sensors(&oneWire);

// static inline void sensorPowerOn()  { digitalWrite(DS18B20_POWER, HIGH); }
// static inline void sensorPowerOff() { digitalWrite(DS18B20_POWER, LOW);  }

// void tempSensorBegin() {
//   pinMode(DS18B20_POWER, OUTPUT);
//   sensorPowerOff();

//   // // Power once to configure
//   // sensorPowerOn();
//   // delay(5);
//   // sensors.begin();
//   // sensors.setResolution(DS_RESOLUTION_BITS);
//   // sensors.setWaitForConversion(true);  // we'll just wait the short time
//   // sensorPowerOff();
// }

// float readTemperatureFast() {
//   sensorPowerOn();
//   delay(20);                 // rise time
//   // Start conversion (blocking for short time based on resolution)
//   sensors.requestTemperatures();   // blocks ~94ms at 9-bit
//   float tC = sensors.getTempCByIndex(0);
//   sensorPowerOff();
//   return tC;
// }





// float readTemperatureFast() {
//   sensorPowerOn();
//   delay(20);
//   sensors.begin();
//   sensors.setResolution(DS_RESOLUTION_BITS);
//   sensors.requestTemperatures();
//   // LowPower.powerDown(SLEEP_250MS, ADC_OFF, BOD_OFF);
//   float tC = sensors.getTempCByIndex(0);
//   sensorPowerOff();
//   return tC;
// }

#include "TempSensor.h"
#include "Config.h"
#include <OneWire.h>
#include <DallasTemperature.h>

static OneWire oneWire(ONE_WIRE_BUS);
static DallasTemperature sensors(&oneWire);

static inline void sensorPowerOn()  { digitalWrite(DS18B20_POWER, HIGH); }
static inline void sensorPowerOff() { digitalWrite(DS18B20_POWER, LOW);  }

void tempSensorBegin() {
  pinMode(DS18B20_POWER, OUTPUT);
  sensorPowerOff();
}

float readTemperature() {
  sensorPowerOn();
  delay(20);                          // let Vdd rise

  // Re-init AFTER power-up (since we cut power each time)
  sensors.begin();
  sensors.setResolution(DS_RESOLUTION_BITS);  // 9 or 10 for speed
  sensors.setWaitForConversion(true);         // block for short conversion

  sensors.requestTemperatures();              // blocks ~94ms @9-bit
  float tC = sensors.getTempCByIndex(0);

  // Retry if it's the power-up default (85.0) or error
  if (!dsValid(tC)) {
    delay(110);                      // small extra wait
    sensors.requestTemperatures();
    tC = sensors.getTempCByIndex(0);
  }

  sensorPowerOff();
  return tC;
}

uint16_t dsStartConversion(uint8_t resolutionBits) {
  sensorPowerOn();
  delay(3);
  sensors.begin();
  sensors.setResolution(resolutionBits);
  sensors.setWaitForConversion(false); // non-blocking
  sensors.requestTemperatures();

  // Conversion time per DS18B20 datasheet
  switch(resolutionBits) {
    case 9:  return 94;
    case 10: return 188;
    case 11: return 375;
    default: return 750; // 12-bit
  }
}

float dsFetchC() {
  float t = sensors.getTempCByIndex(0);
  sensorPowerOff();
  return t;
}

bool dsValid(float tC) {
  if (tC > 40.0) return false;
  if (tC <= -30.0) return false;
  return true;
}


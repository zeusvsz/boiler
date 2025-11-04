
#include "Logger.h"
void logger(String text, float temperature, float targetTemperature, int batteryLevel) {
  Serial.println(F("---------------------------------------")); 
  Serial.println(text); 
  Serial.print(F("Temp: ")); Serial.println(temperature, 1);
  Serial.print(F("Target: ")); Serial.println(targetTemperature, 1);
  Serial.print(F("Battery: ")); Serial.println(batteryLevel, 1);
}
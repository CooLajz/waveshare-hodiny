#pragma once

#include <cstring>

enum class TemperatureUnit : unsigned char { Unknown, Celsius, Fahrenheit, Kelvin };

inline TemperatureUnit parseTemperatureUnit(const char *symbol) {
  if (!symbol) return TemperatureUnit::Unknown;
  if (std::strcmp(symbol, "°C") == 0) return TemperatureUnit::Celsius;
  if (std::strcmp(symbol, "°F") == 0) return TemperatureUnit::Fahrenheit;
  if (std::strcmp(symbol, "K") == 0) return TemperatureUnit::Kelvin;
  return TemperatureUnit::Unknown;
}

inline const char *temperatureUnitSymbol(TemperatureUnit unit) {
  switch (unit) {
    case TemperatureUnit::Celsius: return "°C";
    case TemperatureUnit::Fahrenheit: return "°F";
    case TemperatureUnit::Kelvin: return "K";
    default: return "";
  }
}

inline float convertTemperature(float value, TemperatureUnit from, TemperatureUnit to) {
  if (from == to || from == TemperatureUnit::Unknown || to == TemperatureUnit::Unknown) return value;
  if (from == TemperatureUnit::Fahrenheit) value = (value - 32.0f) / 1.8f;
  if (from == TemperatureUnit::Kelvin) value -= 273.15f;
  if (to == TemperatureUnit::Fahrenheit) return value * 1.8f + 32.0f;
  if (to == TemperatureUnit::Kelvin) return value + 273.15f;
  return value;
}

#pragma once
#include "HourlyForecast.h"
#include "TemperatureUnit.h"
#include "WeatherUnits.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

inline ForecastHour resolveForecastCurrent(bool haEnabled, const ForecastHour &ha,
                                           float sensor, const ForecastHour &openMeteo) {
  ForecastHour result = haEnabled && ha.valid ? ha : openMeteo;
  if (!std::isfinite(result.temperature)) result.temperature = openMeteo.temperature;
  if (haEnabled && std::isfinite(sensor)) result.temperature = sensor;
  return result;
}

inline float forecastSensorTemperature(const char *state, const char *unit) {
  char *end = nullptr;
  const float value = std::strtof(state, &end);
  if (end == state || *end != '\0' || !std::isfinite(value)) return NAN;
  const TemperatureUnit sourceUnit = parseTemperatureUnit(unit);
  if (sourceUnit == TemperatureUnit::Unknown) return NAN;
  const float celsius = convertTemperature(value, sourceUnit, TemperatureUnit::Celsius);
  return celsius >= -100 && celsius <= 70 ? celsius : NAN;
}

float forecastEntityTemperature(const char *json, bool sensor);
inline const char *homeAssistantMetricName(const char *overrideName,
                                          const char *entityName, const char *fallback) {
  if (overrideName[0]) return overrideName;
  return entityName[0] ? entityName : fallback;
}
void copyHomeAssistantMetricText(const char *text, char *output, size_t capacity);
WeatherQuantity readHomeAssistantMetricLabels(const char *json, char *name, size_t nameCapacity,
                                              char *unit, size_t unitCapacity);

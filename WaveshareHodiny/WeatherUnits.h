#pragma once

#include <cstring>
#include <cstdint>

enum class WeatherUnitProfile : uint8_t { Metric, American, Legacy };
enum class WeatherQuantity : uint8_t { None, Temperature, Wind, Pressure, Rain, Snow };

struct WeatherUnitDefinition {
  const char *symbol;
  WeatherQuantity family;
  double scale;
  double zero = 0;
};

// (value - zero) * scale converts to the family reference unit: °C, km/h, hPa or mm.
inline constexpr WeatherUnitDefinition WEATHER_UNITS[] = {
    {"°C", WeatherQuantity::Temperature, 1},
    {"°F", WeatherQuantity::Temperature, 5.0 / 9.0, 32},
    {"K", WeatherQuantity::Temperature, 1, 273.15},
    {"km/h", WeatherQuantity::Wind, 1},
    {"mph", WeatherQuantity::Wind, 1.609344},
    {"m/s", WeatherQuantity::Wind, 3.6},
    {"m/min", WeatherQuantity::Wind, 0.06},
    {"mm/s", WeatherQuantity::Wind, 0.0036},
    {"ft/s", WeatherQuantity::Wind, 1.09728},
    {"in/s", WeatherQuantity::Wind, 0.09144},
    {"kn", WeatherQuantity::Wind, 1.852},
    {"hPa", WeatherQuantity::Pressure, 1},
    {"mbar", WeatherQuantity::Pressure, 1},
    {"Pa", WeatherQuantity::Pressure, 0.01},
    {"kPa", WeatherQuantity::Pressure, 10},
    {"bar", WeatherQuantity::Pressure, 1000},
    {"inHg", WeatherQuantity::Pressure, 33.8638866667},
    {"mmHg", WeatherQuantity::Pressure, 1.33322387415},
    {"psi", WeatherQuantity::Pressure, 68.9475729317},
    {"mm", WeatherQuantity::Rain, 1},
    {"cm", WeatherQuantity::Rain, 10},
    {"m", WeatherQuantity::Rain, 1000},
    {"in", WeatherQuantity::Rain, 25.4},
    {"ft", WeatherQuantity::Rain, 304.8},
};

struct WeatherProfileUnits {
  WeatherQuantity quantity;
  const char *name;
  const char *metric;
  const char *american;
};

inline constexpr WeatherProfileUnits WEATHER_PROFILE_UNITS[] = {
    {WeatherQuantity::Temperature, "temperature", "°C", "°F"},
    {WeatherQuantity::Wind, "wind", "km/h", "mph"},
    {WeatherQuantity::Pressure, "pressure", "hPa", "inHg"},
    {WeatherQuantity::Rain, "rain", "mm", "in"},
    {WeatherQuantity::Snow, "snow", "cm", "in"},
};

struct OpenMeteoMetricUnit {
  const char *field;
  const char *symbol;
  WeatherQuantity quantity = WeatherQuantity::None;
};

inline constexpr OpenMeteoMetricUnit OPEN_METEO_METRIC_UNITS[] = {
    {"temperature_2m", "°C", WeatherQuantity::Temperature},
    {"apparent_temperature", "°C", WeatherQuantity::Temperature},
    {"relative_humidity_2m", "%"},
    {"cloud_cover", "%"},
    {"pressure_msl", "hPa", WeatherQuantity::Pressure},
    {"surface_pressure", "hPa", WeatherQuantity::Pressure},
    {"wind_speed_10m", "km/h", WeatherQuantity::Wind},
    {"wind_gusts_10m", "km/h", WeatherQuantity::Wind},
    {"wind_direction_10m", "°"},
    {"precipitation", "mm", WeatherQuantity::Rain},
    {"rain", "mm", WeatherQuantity::Rain},
    {"showers", "mm", WeatherQuantity::Rain},
    {"snowfall", "cm", WeatherQuantity::Snow},
    {"uv_index", ""},
};

inline const OpenMeteoMetricUnit &openMeteoMetricUnit(const char *field) {
  for (const auto &metric : OPEN_METEO_METRIC_UNITS)
    if (std::strcmp(metric.field, field) == 0) return metric;
  static constexpr OpenMeteoMetricUnit unknown{"", ""};
  return unknown;
}

inline const WeatherUnitDefinition *weatherUnitDefinition(const char *symbol) {
  if (!symbol || !symbol[0]) return nullptr;
  for (const auto &unit : WEATHER_UNITS)
    if (std::strcmp(unit.symbol, symbol) == 0) return &unit;
  return nullptr;
}

inline const char *weatherQuantityName(WeatherQuantity quantity) {
  for (const auto &units : WEATHER_PROFILE_UNITS)
    if (units.quantity == quantity) return units.name;
  return "";
}

inline WeatherQuantity weatherQuantityForPreset(const char *preset) {
  for (const auto &units : WEATHER_PROFILE_UNITS)
    if (std::strcmp(units.name, preset) == 0) return units.quantity;
  return WeatherQuantity::None;
}

inline WeatherQuantity automaticWeatherQuantity(const char *symbol, const char *deviceClass = "") {
  const auto *unit = weatherUnitDefinition(symbol);
  if (!unit) return WeatherQuantity::None;
  if (unit->family == WeatherQuantity::Rain && std::strcmp(deviceClass, "precipitation") != 0)
    return WeatherQuantity::None;
  if (unit->family == WeatherQuantity::Temperature && std::strcmp(deviceClass, "temperature_delta") == 0)
    return WeatherQuantity::None;
  return unit->family;
}

inline WeatherQuantity homeAssistantWeatherQuantity(
    bool custom, const char *preset, const char *suffix, WeatherQuantity automaticQuantity) {
  if (!custom && std::strcmp(preset, "auto") == 0) return automaticQuantity;
  if (custom) {
    const auto *unit = weatherUnitDefinition(suffix);
    if (!unit) return WeatherQuantity::None;
    if (unit->family != WeatherQuantity::Rain) return unit->family;
    if (automaticQuantity == WeatherQuantity::Rain || automaticQuantity == WeatherQuantity::Snow)
      return automaticQuantity;
    return WeatherQuantity::None;
  }
  return weatherQuantityForPreset(preset);
}

inline bool displaysFahrenheit(WeatherUnitProfile profile, bool legacyFahrenheit) {
  return profile == WeatherUnitProfile::American ||
         (profile == WeatherUnitProfile::Legacy && legacyFahrenheit);
}

inline const char *weatherDisplayUnit(WeatherQuantity quantity, WeatherUnitProfile profile,
                                     bool legacyFahrenheit) {
  if (profile == WeatherUnitProfile::Legacy && quantity != WeatherQuantity::Temperature) return nullptr;
  for (const auto &units : WEATHER_PROFILE_UNITS)
    if (units.quantity == quantity)
      return displaysFahrenheit(profile, legacyFahrenheit) ? units.american : units.metric;
  return nullptr;
}

struct DisplayReading {
  float value;
  const char *unit;
};

inline DisplayReading weatherMetricForDisplay(float value, const char *sourceSymbol, const char *suffix,
                                              WeatherQuantity quantity, WeatherUnitProfile profile,
                                              bool legacyFahrenheit) {
  const auto *from = weatherUnitDefinition(sourceSymbol);
  const auto *to = weatherUnitDefinition(weatherDisplayUnit(quantity, profile, legacyFahrenheit));
  if (!from || !to || from->family != to->family) return {value, suffix};
  if (from != to)
    value = static_cast<float>((value - from->zero) * from->scale / to->scale + to->zero);
  return {value, to->symbol};
}

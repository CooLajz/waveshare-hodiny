#include "../WaveshareHodiny/ForecastWeatherSource.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main() {
  ForecastHour ha, om; ha.valid=om.valid=true;
  ha.temperature=14.8f; ha.weatherCode=500; ha.isDay=false;
  om.temperature=15.5f; om.weatherCode=800; om.isDay=true;
  assert(resolveForecastCurrent(true,ha,NAN,om).temperature==14.8f);
  assert(resolveForecastCurrent(true,ha,14.3f,om).temperature==14.3f);
  assert(resolveForecastCurrent(true,ha,14.3f,om).weatherCode==500);
  assert(resolveForecastCurrent(false,ha,14.3f,om).temperature==15.5f);
  ha.temperature=NAN;
  assert(resolveForecastCurrent(true,ha,NAN,om).temperature==15.5f);
  assert(resolveForecastCurrent(true,ha,NAN,om).weatherCode==500);
  ha.valid=false;
  assert(resolveForecastCurrent(true,ha,NAN,om).weatherCode==800);
  assert(resolveForecastCurrent(true,ha,14.3f,om).temperature==14.3f);
  om.temperature=NAN;assert(std::isnan(resolveForecastCurrent(true,ha,NAN,om).temperature));
  assert(forecastSensorTemperature("14.3","°C")==14.3f);
  assert(std::fabs(forecastSensorTemperature("68","°F")-20)<0.001);
  assert(std::fabs(forecastSensorTemperature("293.15","K")-20)<0.001);
  for(auto state:{"unknown","unavailable","nan","14.3 x","999"})assert(std::isnan(forecastSensorTemperature(state,"°C")));
  assert(std::isnan(forecastSensorTemperature("14.3","%")));
  assert(forecastEntityTemperature(R"({"state":"sunny","attributes":{"temperature":14.8,"temperature_unit":"\u00b0C"}})",false)==14.8f);
  assert(forecastEntityTemperature(R"({"state":"14.3","attributes":{"unit_of_measurement":"°C"}})",true)==14.3f);
  assert(std::isnan(forecastEntityTemperature(R"({"state":"804","attributes":{"unit_of_measurement":""}})",false)));
  assert(std::isnan(forecastEntityTemperature(R"({"state":"unavailable","attributes":{"unit_of_measurement":"°C"}})",true)));
  const auto metric = WeatherUnitProfile::Metric;
  const auto american = WeatherUnitProfile::American;
  const auto legacy = WeatherUnitProfile::Legacy;
  const auto temperature = WeatherQuantity::Temperature;
  const auto wind = WeatherQuantity::Wind;
  const auto pressure = WeatherQuantity::Pressure;
  const auto rain = WeatherQuantity::Rain;
  const auto snow = WeatherQuantity::Snow;
  const auto none = WeatherQuantity::None;
  assert(openMeteoMetricUnit("temperature_2m").quantity == temperature);
  assert(openMeteoMetricUnit("apparent_temperature").quantity == temperature);
  assert(openMeteoMetricUnit("relative_humidity_2m").quantity == none);
  assert(openMeteoMetricUnit("wind_gusts_10m").quantity == wind);
  assert(openMeteoMetricUnit("snowfall").quantity == snow);
  char name[24], unit[16];
  const auto haQuantity = readHomeAssistantMetricLabels(
      R"({"state":"68","attributes":{"friendly_name":"Venkovní čidlo","unit_of_measurement":"\u00b0F"}})",
      name, sizeof(name), unit, sizeof(unit));
  assert(haQuantity == temperature && std::strcmp(unit, "°F") == 0);
  assert(std::strcmp(homeAssistantMetricName("", name, "VALUE"), "Venkovní čidlo") == 0);
  assert(std::strcmp(homeAssistantMetricName("Venku", name, "VALUE"), "Venku") == 0);
  readHomeAssistantMetricLabels(R"({"attributes":{"unit_of_measurement":"%"}})",
                                name, sizeof(name), unit, sizeof(unit));
  assert(std::strcmp(unit, "%") == 0 && parseTemperatureUnit(unit) == TemperatureUnit::Unknown);
  assert(std::strcmp(homeAssistantMetricName("", name, "VALUE"), "VALUE") == 0);
  readHomeAssistantMetricLabels(R"({"attributes":{}})", name, sizeof(name), unit, sizeof(unit));
  assert(name[0] == '\0' && unit[0] == '\0');
  char shortName[5];
  copyHomeAssistantMetricText("ABCáš", shortName, sizeof(shortName));
  assert(std::strcmp(shortName, "ABC") == 0);
  const auto check = [](float value, const char *source, const char *fallback,
                        WeatherQuantity quantity, WeatherUnitProfile profile,
                        float expected, const char *symbol, bool legacyFahrenheit = false) {
    const auto reading = weatherMetricForDisplay(value, source, fallback, quantity, profile, legacyFahrenheit);
    assert(std::fabs(reading.value - expected) < 0.001f);
    assert(std::strcmp(reading.unit, symbol) == 0);
  };
  check(68, "°F", "°C", haQuantity, american, 68, "°F");
  check(68, "°F", "°C", temperature, metric, 20, "°C");
  check(40, "°C", "°C", temperature, american, 104, "°F");
  check(-40, "°C", "°C", temperature, american, -40, "°F");
  check(293.15f, "K", "K", temperature, american, 68, "°F");
  assert(std::isnan(weatherMetricForDisplay(NAN, "°C", "°C", temperature, american, false).value));
  check(20, "°C", "%", homeAssistantWeatherQuantity(false, "humidity", "%", temperature),
        american, 20, "%");
  assert(homeAssistantWeatherQuantity(false, "temperature", "°C", temperature) == temperature);
  assert(homeAssistantWeatherQuantity(false, "auto", "", wind) == wind);
  assert(homeAssistantWeatherQuantity(true, "custom", "°C", temperature) == temperature);
  assert(homeAssistantWeatherQuantity(true, "custom", "%", temperature) == none);
  assert(homeAssistantWeatherQuantity(true, "custom", "mm", temperature) == none);
  check(16.09344f, "km/h", "", wind, american, 10, "mph");
  check(10, "mph", "", wind, american, 10, "mph");
  check(10, "m/s", "", wind, metric, 36, "km/h");
  check(100000, "Pa", "", pressure, american, 29.52998f, "inHg");
  check(29.92f, "inHg", "", pressure, metric, 1013.2075f, "hPa");
  check(1013, "hPa", "hPa", pressure, legacy, 1013, "hPa", true);
  check(20, "°C", "°C", temperature, legacy, 68, "°F", true);
  check(25.4f, "mm", "", rain, american, 1, "in");
  check(2.54f, "cm", "", snow, american, 1, "in");
  check(2, "in", "", snow, metric, 5.08f, "cm");
  check(2, "°C", "hPa", pressure, american, 2, "hPa");
  check(17, "%", "%", none, american, 17, "%");
  assert(readHomeAssistantMetricLabels(
      R"({"attributes":{"device_class":"precipitation","unit_of_measurement":"in"}})",
      name, sizeof(name), unit, sizeof(unit)) == rain);
  assert(readHomeAssistantMetricLabels(
      R"({"attributes":{"device_class":"distance","unit_of_measurement":"in"}})",
      name, sizeof(name), unit, sizeof(unit)) == none);
  assert(readHomeAssistantMetricLabels(
      R"({"attributes":{"device_class":"temperature_delta","unit_of_measurement":"°F"}})",
      name, sizeof(name), unit, sizeof(unit)) == none);
  assert(homeAssistantWeatherQuantity(false, "snow", "cm", none) == snow);
  puts("PASS: weather profiles, source units, manual type priority and forecast fallback");
}

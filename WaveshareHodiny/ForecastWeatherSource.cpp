#include "ForecastWeatherSource.h"
#include <cJSON.h>
#include <cstdio>

void copyHomeAssistantMetricText(const char *text, char *output, size_t capacity) {
  if (!capacity) return;
  output[0] = '\0';
  if (!text) return;
  size_t length = std::strlen(text);
  if (length >= capacity) {
    length = capacity - 1;
    while (length && (static_cast<unsigned char>(text[length]) & 0xC0) == 0x80) --length;
  }
  for (size_t i = 0; i < length; ++i) {
    const unsigned char character = text[i];
    output[i] = character < 0x20 || character == 0x7F ? ' ' : text[i];
  }
  output[length] = '\0';
}

WeatherQuantity readHomeAssistantMetricLabels(const char *json, char *name, size_t nameCapacity,
                                              char *unit, size_t unitCapacity) {
  cJSON *root = cJSON_Parse(json);
  const cJSON *attributes = cJSON_GetObjectItemCaseSensitive(root, "attributes");
  const cJSON *label = cJSON_GetObjectItemCaseSensitive(attributes, "friendly_name");
  const cJSON *suffix = cJSON_GetObjectItemCaseSensitive(attributes, "unit_of_measurement");
  const char *deviceClass = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(attributes, "device_class"));
  copyHomeAssistantMetricText(cJSON_GetStringValue(label), name, nameCapacity);
  copyHomeAssistantMetricText(cJSON_GetStringValue(suffix), unit, unitCapacity);
  const auto quantity = automaticWeatherQuantity(unit, deviceClass ? deviceClass : "");
  cJSON_Delete(root);
  return quantity;
}

float forecastEntityTemperature(const char *json, bool sensor) {
  cJSON *root = cJSON_Parse(json);
  if (!root) return NAN;
  const cJSON *attributes = cJSON_GetObjectItemCaseSensitive(root, "attributes");
  const cJSON *unit = cJSON_GetObjectItemCaseSensitive(attributes,
      sensor ? "unit_of_measurement" : "temperature_unit");
  const cJSON *value = cJSON_GetObjectItemCaseSensitive(sensor ? root : attributes,
      sensor ? "state" : "temperature");
  char number[40];
  const char *state = nullptr;
  if (cJSON_IsString(value)) state = value->valuestring;
  else if (cJSON_IsNumber(value)) {
    snprintf(number, sizeof(number), "%.9g", value->valuedouble);
    state = number;
  }
  const float result = state && cJSON_IsString(unit)
      ? forecastSensorTemperature(state, unit->valuestring) : NAN;
  cJSON_Delete(root);
  return result;
}

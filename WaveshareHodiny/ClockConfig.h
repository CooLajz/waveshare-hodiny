#pragma once

#include <Arduino.h>
#include "ClockTimezone.h"
#include "AlarmRules.h"
#include "ClockNumberFormat.h"
#include "WeatherUnits.h"

constexpr size_t CLOCK_ROOM_NAME_LENGTH = 32;
constexpr size_t CLOCK_HA_URL_LENGTH = 192;
constexpr size_t CLOCK_HA_TOKEN_LENGTH = 256;
constexpr size_t CLOCK_ENTITY_ID_LENGTH = 128;
constexpr size_t CLOCK_METRIC_NAME_LENGTH = 24;
constexpr size_t CLOCK_METRIC_SUFFIX_LENGTH = 16;
constexpr size_t CLOCK_ROOM_ICON_LENGTH = 16;
constexpr size_t CLOCK_OPEN_METEO_CITY_LENGTH = 64;
constexpr size_t CLOCK_OPEN_METEO_VALUE_LENGTH = 32;
constexpr size_t CLOCK_TMEP_EXPORT_KEY_LENGTH = 128;
constexpr size_t CLOCK_TMEP_EXPORT_ID_LENGTH = 16;
constexpr size_t CLOCK_TMEP_SENSOR_ID_LENGTH = 16;
constexpr size_t CLOCK_TMEP_FIELD_LENGTH = 16;
constexpr size_t CLOCK_TMEP_UNIT_LENGTH = 16;
constexpr size_t CLOCK_METRIC_COLOR_POINT_COUNT = 10;
// Schema 20 is the public 1.5.5 baseline. Schema 24 added CHMI radar settings
// plus automatic clock/radar rotation. Schema 25 added the persistent UI
// language; schema 26 distinguishes an as-yet unselected language and uses
// the remaining byte for CHMI radar country availability.
// Intermediate development schemas were never released.
// Schema 27 adds optional TMEP credentials parsed from an export URL and a
// TMEP source descriptor for each of the four Open-Meteo dashboard positions.
// Schema 28 appends generic formatting and color scales for the two top Home
// Assistant values. The complete schema 27 prefix stays byte-for-byte
// unchanged so existing temperature-only configuration can be migrated safely.
// Schema 30 appends the forecast page duration; zero durations skip automatic pages.
// Schema 29 appends the IANA time zone associated with the saved location.
// Schema 31 appends the configurable daily firmware update time.
// Schema 32 appends the CHMI radar product selection.
// Schema 33 appends recurring alarms, master switch and occurrence bookkeeping.
// Schema 34 uses three reserved bytes for provider, hatching and Polish product.
// Schema 35 stores display choices in the two unused bytes before radarSource.
constexpr uint32_t CLOCK_CONFIG_SCHEMA_VERSION = 35;

enum ClockLanguage : uint8_t {
  CLOCK_LANGUAGE_UNSET = 0,
  CLOCK_LANGUAGE_CZECH = 1,
  CLOCK_LANGUAGE_ENGLISH = 2,
};

enum ClockDataSource : uint8_t {
  CLOCK_DATA_SOURCE_OPEN_METEO = 0,
  CLOCK_DATA_SOURCE_HOME_ASSISTANT = 1,
};

enum ClockRadarMode : uint8_t {
  CLOCK_RADAR_AUTO = 0,
  CLOCK_RADAR_CHMI = 1,
  CLOCK_RADAR_SHMU = 2,
  CLOCK_RADAR_OFF = 3,
  CLOCK_RADAR_IMGW = 4,
};

enum ClockRadarPalette : uint8_t {
  CLOCK_PALETTE_AUTO, CLOCK_PALETTE_CHMI, CLOCK_PALETTE_SHMU, CLOCK_PALETTE_IMGW
};

enum ClockRadarLegend : uint8_t {
  CLOCK_LEGEND_HIDDEN = 0, CLOCK_LEGEND_LEFT = 1, CLOCK_LEGEND_BOTTOM = 2, CLOCK_LEGEND_RIGHT = 3
};

enum ClockRadarSource : uint8_t {
  CLOCK_RADAR_SOURCE_MAX_Z = 0,
  CLOCK_RADAR_SOURCE_MAX_Z_MASKED = 1,
  // Derived from the selected provider. radarSource stores the Czech product.
  CLOCK_RADAR_SOURCE_SHMU = 2,
  CLOCK_RADAR_SOURCE_IMGW = 3,
  CLOCK_RADAR_SOURCE_IMGW_SRI = 4,
};

enum ClockPolishRadarProduct : uint8_t {
  CLOCK_IMGW_CMAX = 0,
  CLOCK_IMGW_SRI = 1,
};

enum ClockLocationCountry : uint8_t {
  CLOCK_LOCATION_COUNTRY_UNKNOWN = 0,
  CLOCK_LOCATION_COUNTRY_CZECHIA = 1,
  CLOCK_LOCATION_COUNTRY_OTHER = 2,
  CLOCK_LOCATION_COUNTRY_SLOVAKIA = 3,
  CLOCK_LOCATION_COUNTRY_POLAND = 4,
};

enum ClockSecondEffect : uint8_t {
  CLOCK_SECOND_EFFECT_DOTS = 0,
  CLOCK_SECOND_EFFECT_LINE = 1,
  CLOCK_SECOND_EFFECT_COMET = 2,
};

enum ClockTimeColonEffect : uint8_t {
  CLOCK_TIME_COLON_STEADY = 0,
  CLOCK_TIME_COLON_BLINK = 1,
  CLOCK_TIME_COLON_FADE = 2,
};

enum ClockWeatherIconStyle : uint8_t {
  CLOCK_WEATHER_ICON_STYLE_MONOCHROME = 0,
  CLOCK_WEATHER_ICON_STYLE_FLAT = 1,
  CLOCK_WEATHER_ICON_STYLE_LINE = 2,
};

enum ClockNightVisualMode : uint8_t {
  CLOCK_NIGHT_VISUAL_RED = 0,
  CLOCK_NIGHT_VISUAL_BRIGHTNESS_ONLY = 1,
};

enum ClockTimeFont : uint8_t {
  CLOCK_TIME_FONT_BARLOW = 0,
  CLOCK_TIME_FONT_LIBERATION_SANS = 1,
  CLOCK_TIME_FONT_LCD = 2,
  CLOCK_TIME_FONT_DOTO = 3,
};

enum ClockDateFormat : uint8_t {
  CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH = 0,
  CLOCK_DATE_FORMAT_NUMERIC = 1,
  CLOCK_DATE_FORMAT_DAY_MONTH_YEAR = 2,
  CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH_YEAR = 3,
  CLOCK_DATE_FORMAT_HIDDEN = 4,
  CLOCK_DATE_FORMAT_DAY_MONTH = 5,
};

enum ClockStyle : uint8_t {
  CLOCK_STYLE_DIGITAL = 0,
  CLOCK_STYLE_ANALOG = 1,
  CLOCK_STYLE_RETRO_LCD = 2,
  CLOCK_STYLE_FORECAST = 3,
};

struct ClockAppearanceConfig {
  uint32_t digitalDividerColor = 0x2F2F2F;
  bool use12HourFormat = false;
  bool useFahrenheit = false;
  WeatherUnitProfile unitProfile = WeatherUnitProfile::Metric;
  DecimalSeparator decimalSeparator = DecimalSeparator::Automatic;
  uint8_t retroMetricADigits = 3;
  uint8_t retroMetricBDigits = 4;
  uint32_t retroBackgroundColor = 0xB7C1A5;
  uint32_t retroForegroundColor = 0x20261C;
  uint8_t retroGhostOpacity = 5;
  bool retroWeatherRaster = true;
  bool retroFixedWeekday = false;
  uint8_t retroDateFormat = 0; // 0–6: padded DMY/MDY/YMD layouts; 7–13: same layouts with blank leading zeros.
  uint8_t retroLeftSource = 2; // Left, right, metric A, metric B, static weather icon.
  uint8_t retroRightSource = 3;
  uint8_t retroProgressSource = 4; // 0–3: existing values, 4: disabled.
  uint8_t retroProgressSegments = 10;
  float retroProgressMin = 0.0f;
  float retroProgressMax = 100.0f;
  bool animatedScreenTransitions = true;
  uint8_t style = CLOCK_STYLE_DIGITAL;
  uint32_t analogToneColor = 0x00D6FF;
  uint32_t analogBackgroundColor = 0x000A14;
  uint32_t analogHandToneColor = 0x00D6FF;
  uint32_t analogCardinalAccentColor = 0xFFAB00;
  bool analogCardinalAccentsEnabled = true;
  bool analogOutlineHandsEnabled = false;
  bool analogTintedDialEnabled = false;
  bool analogTintedHandsEnabled = false;
  bool analogMonochromeValuesEnabled = false;
  bool analogValuesAboveHandsEnabled = false;
  uint8_t analogDateFormat = CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH;
  uint32_t analogDateColor = 0xB5B5B5;
  uint32_t monochromeWeatherIconColor = 0xFFFFFF;
};

struct ClockMetricConfig {
  bool custom = false;
  char preset[16] = "co2";
  char name[CLOCK_METRIC_NAME_LENGTH] = "CO₂";
  char entityId[CLOCK_ENTITY_ID_LENGTH] = "";
  char suffix[CLOCK_METRIC_SUFFIX_LENGTH] = "ppm";
  uint8_t decimals = 0;
};

struct ClockSideConfig {
  char name[CLOCK_ROOM_NAME_LENGTH] = "MÍSTNOST";
  char temperatureEntityId[CLOCK_ENTITY_ID_LENGTH] = "";
  char icon[CLOCK_ROOM_ICON_LENGTH] = "home";
  uint32_t color = 0xFFFFFF;
};

struct ClockSideValueConfig {
  bool custom = false;
  char preset[16] = "temperature";
  char suffix[CLOCK_METRIC_SUFFIX_LENGTH] = "°C";
  uint8_t decimals = 1;
};

struct ClockMetricColorPoint {
  float value = 0.0f;
  uint32_t color = 0xFFFFFF;
};

struct ClockMetricColorScale {
  uint8_t count = 1;
  ClockMetricColorPoint points[CLOCK_METRIC_COLOR_POINT_COUNT];
};

struct ClockOpenMeteoSlotConfig {
  char value[CLOCK_OPEN_METEO_VALUE_LENGTH] = "temperature_2m";
  char name[CLOCK_METRIC_NAME_LENGTH] = "TEPLOTA";
  uint32_t color = 0xFFFFFF;
};

struct ClockTmepSlotConfig {
  bool enabled = false;
  char sensorId[CLOCK_TMEP_SENSOR_ID_LENGTH] = "";
  char field[CLOCK_TMEP_FIELD_LENGTH] = "";
  char unit[CLOCK_TMEP_UNIT_LENGTH] = "";
  uint8_t decimals = 1;
};

struct ClockConfig {
  uint32_t schemaVersion = CLOCK_CONFIG_SCHEMA_VERSION;
  char homeAssistantUrl[CLOCK_HA_URL_LENGTH] = "";
  char homeAssistantToken[CLOCK_HA_TOKEN_LENGTH] = "";
  char weatherEntityId[CLOCK_ENTITY_ID_LENGTH] = "";
  char sunEntityId[CLOCK_ENTITY_ID_LENGTH] = "sun.sun";
  ClockSideConfig leftSide;
  ClockSideConfig rightSide;
  ClockMetricConfig metricA;
  ClockMetricConfig metricB;
  ClockMetricColorScale metricAColorScale;
  ClockMetricColorScale metricBColorScale;
  uint32_t timeColor = 0xF6F6F6;
  uint32_t dateColor = 0xB5B5B5;
  uint32_t leftWeatherIconColor = 0xFFFFFF;
  uint32_t rightWeatherIconColor = 0xFFFFFF;
  bool animatedWeatherIcons = true;
  uint8_t weatherIconStyle = CLOCK_WEATHER_ICON_STYLE_MONOCHROME;
  uint8_t dayBrightness = 35;
  uint8_t nightBrightness = 10;
  bool automaticDayNight = false;
  int8_t sunsetOffsetMinutes = 0;
  bool automaticFirmwareUpdate = true;
  bool secondRingEnabled = true;
  uint8_t secondEffect = CLOCK_SECOND_EFFECT_DOTS;
  int8_t sunriseOffsetMinutes = 0;
  uint32_t secondRingBackgroundColor = 0xFFFFFF;
  uint8_t secondRingBackgroundBrightness = 0;
  uint8_t secondRingBackgroundDotSize = 3;
  uint8_t secondDotSize = 3;
  uint32_t secondDotColor = 0xFFFFFF;
  uint8_t secondDotBrightness = 175;
  char dayNightLightEntityId[CLOCK_ENTITY_ID_LENGTH] = "";
  uint8_t nightVisualMode = CLOCK_NIGHT_VISUAL_RED;
  uint8_t timeFont = CLOCK_TIME_FONT_BARLOW;
  uint8_t dataSource = CLOCK_DATA_SOURCE_OPEN_METEO;
  char openMeteoCity[CLOCK_OPEN_METEO_CITY_LENGTH] = "Brno";
  float openMeteoLatitude = 49.1951f;
  float openMeteoLongitude = 16.6068f;
  ClockOpenMeteoSlotConfig openMeteoSlots[4];
  uint8_t timeColonEffect = CLOCK_TIME_COLON_STEADY;
  bool showLeadingHourZero = true;
  uint8_t dateFormat = CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH;
  uint16_t radarRadiusKm = 0;
  uint8_t radarFrameCount = 6;
  bool automaticRadarRotation = false;
  uint16_t clockDisplaySeconds = 120;
  uint16_t radarDisplaySeconds = 20;
  uint8_t radarMapOpacity = 100;
  uint8_t radarPauseSeconds = 5;
  uint8_t language = CLOCK_LANGUAGE_UNSET;
  uint8_t openMeteoCountry = CLOCK_LOCATION_COUNTRY_CZECHIA;
  char tmepExportKey[CLOCK_TMEP_EXPORT_KEY_LENGTH] = "";
  char tmepExportId[CLOCK_TMEP_EXPORT_ID_LENGTH] = "";
  ClockTmepSlotConfig tmepSlots[4];
  ClockSideValueConfig leftValue;
  ClockSideValueConfig rightValue;
  ClockMetricColorScale leftValueColorScale;
  ClockMetricColorScale rightValueColorScale;
  char timeZone[CLOCK_TIMEZONE_LENGTH] = "Europe/Prague";
  uint16_t forecastDisplaySeconds = 20;
  uint16_t forecastReserved = 0; // Reserved alignment.
  char forecastTemperatureEntityId[CLOCK_ENTITY_ID_LENGTH] = "";
  uint16_t firmwareUpdateMinuteOfDay = 250; // Local time, default 04:10.
  uint8_t radarPalette = CLOCK_PALETTE_AUTO;
  uint8_t radarLegend = CLOCK_LEGEND_HIDDEN;
  uint8_t radarSource = CLOCK_RADAR_SOURCE_MAX_Z;
  uint8_t radarMode = CLOCK_RADAR_AUTO;
  uint8_t radarHatching = 0;
  uint8_t radarPolishProduct = CLOCK_IMGW_CMAX;
  AlarmSettings alarms;
};

static_assert(offsetof(ClockConfig, language) == 2106 &&
                  offsetof(ClockConfig, openMeteoCountry) == 2107 &&
                  offsetof(ClockConfig, tmepExportKey) == 2108 &&
                  offsetof(ClockConfig, leftValue) == 2452 &&
                  sizeof(ClockTmepSlotConfig) == 50 &&
                  sizeof(ClockSideValueConfig) == 34 &&
                  offsetof(ClockConfig, timeZone) == 2688 &&
                  offsetof(ClockConfig, forecastDisplaySeconds) == 2752 &&
                  offsetof(ClockConfig, forecastTemperatureEntityId) == 2756 &&
                  offsetof(ClockConfig, firmwareUpdateMinuteOfDay) == 2884 &&
                  offsetof(ClockConfig, radarPalette) == 2886 &&
                  offsetof(ClockConfig, radarLegend) == 2887 &&
                  offsetof(ClockConfig, radarSource) == 2888 &&
                  offsetof(ClockConfig, radarMode) == 2889 &&
                  offsetof(ClockConfig, radarHatching) == 2890 &&
                  offsetof(ClockConfig, radarPolishProduct) == 2891 &&
                  offsetof(ClockConfig, alarms) == 2892 &&
                  sizeof(ClockConfig) == 2952,
              "Schema 35 must preserve the layout of schemas 33 and 34.");

bool clockConfigBegin();
bool clockConfigLoad(ClockConfig &config);
bool clockConfigSave(const ClockConfig &config);
bool clockConfigSchemaSupported(uint32_t schema);
bool clockConfigValidate(const ClockConfig &config);
bool clockConfigDecodeRecord(const void *data, size_t size, ClockConfig &config);
void clockConfigApplyDefaults(ClockConfig &config);
ClockRadarMode clockConfigEffectiveRadarMode(const ClockConfig &config);
bool clockConfigRadarAvailable(const ClockConfig &config);
uint8_t clockConfigEffectiveRadarSource(const ClockConfig &config);
bool clockAppearanceLoad(ClockAppearanceConfig &appearance,
                         uint32_t defaultMonochromeWeatherIconColor = 0xFFFFFF,
                         uint8_t defaultAnalogDateFormat =
                             CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH,
                         uint32_t defaultAnalogDateColor = 0xB5B5B5);
bool clockAppearanceSave(const ClockAppearanceConfig &appearance);
// Persist only the clock face, preserving all other saved appearance values.
bool clockAppearanceSaveStyle(uint8_t style);

void clockConfigCopy(char *destination, size_t destinationSize,
                     const String &value);
void clockConfigCopy(char *destination, size_t destinationSize,
                     const char *value);

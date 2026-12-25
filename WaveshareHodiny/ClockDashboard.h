#pragma once

#include <Arduino.h>

#include "ClockConfig.h"

#include "ForecastWeatherSource.h"

enum ClockMetricSlot { CLOCK_METRIC_LEFT, CLOCK_METRIC_RIGHT, CLOCK_METRIC_A,
                       CLOCK_METRIC_B, CLOCK_METRIC_COUNT };

struct ClockMetricReading {
  float value = NAN;
  WeatherQuantity quantity = WeatherQuantity::None;
  char entityName[CLOCK_METRIC_NAME_LENGTH] = "";
  char sourceUnit[CLOCK_METRIC_SUFFIX_LENGTH] = "";
};

struct ClockValues {
  ForecastHour forecastWeather;
  float forecastTemperatureOverrideC = NAN;
  int weatherCode = -1;
  float weatherTemperatureC = NAN;
  bool weatherIsDay = true;
  bool sunStateAvailable = false;
  uint64_t nextSunriseTimestamp = 0;
  uint64_t nextSunsetTimestamp = 0;
  bool dayNightLightStateAvailable = false;
  bool dayNightLightOn = false;
  ClockMetricReading metrics[CLOCK_METRIC_COUNT];
  uint32_t homeAssistantMetricRevision = 0;
  bool homeAssistantOnline = false;
};

using BrightnessPreviewCallback = void (*)(uint8_t brightness);
using SettingsOpenCallback = void (*)();
using SettingsSaveCallback = void (*)(uint8_t clockStyle,
                                      uint8_t dayBrightness,
                                      uint8_t nightBrightness,
                                      bool automaticDayNight,
                                      bool secondRingEnabled,
                                      uint8_t secondEffect,
                                      bool animatedWeatherIcons,
                                      uint8_t weatherIconStyle,
                                      bool automaticFirmwareUpdate,
                                      uint8_t webMode);
using SettingsActionCallback = void (*)();
using RadarVisibilityCallback = void (*)(bool visible);
using RadarRangeCallback = void (*)(int8_t direction);

void clockDashboardInit(const ClockValues &values, uint8_t dayBrightness,
                        uint8_t nightBrightness, bool automaticDayNight,
                        BrightnessPreviewCallback brightnessPreview,
                        SettingsOpenCallback settingsOpen,
                        SettingsSaveCallback settingsSave,
                        SettingsActionCallback firmwareCheck,
                        SettingsActionCallback firmwareInstall,
                        RadarVisibilityCallback radarVisibility,
                        RadarRangeCallback radarRange);
void clockDashboardLoop();
// Interrupt any page transition/settings overlay and show a clock face immediately.
void clockDashboardShowAlarmClock(const ClockAppearanceConfig &appearance);
void clockDashboardShowSettings();
void clockDashboardShowSettingsPage(uint8_t page);
void clockDashboardSetNightMode(bool enabled);
bool clockDashboardNightModeEnabled();
uint8_t clockDashboardWeatherIconStyle(uint8_t configuredStyle);
void clockDashboardHandleShortClick();
bool clockDashboardRadarVisible();
void clockDashboardSetRadarVisible(bool visible, int8_t direction = -1);
bool clockDashboardAutomaticRotationAllowed();
bool clockDashboardTransitionActive();
void clockDashboardSetWifiAddress(const char *ipAddress);
void clockDashboardSetFirmwareVersion(const char *version,
                                      bool updateAvailable);
void clockDashboardSetFirmwareUpdateActive(bool active);
void clockDashboardSetFirmwareUpdateBlack(bool black);
void clockDashboardSetFirmwareUpdateCountdown(uint8_t seconds);
void clockDashboardSetWebActive(bool active);
void clockDashboardSetWifiConnected(bool connected);
void clockDashboardSetWebMode(uint8_t mode);
void clockDashboardApplyConfiguration(const ClockConfig &config);
void clockDashboardSwipeAppearance(const ClockAppearanceConfig &appearance,
                                   int8_t direction);
void clockDashboardSwipePage(const ClockAppearanceConfig &appearance, bool radar, int8_t direction);
void clockDashboardApplyAppearance(const ClockAppearanceConfig &appearance);
void clockDashboardUpdate(const ClockValues &values);
void clockDashboardSetDate(const char *dateText);
void clockDashboardSetSecond(uint8_t second);
void clockDashboardSetTime(const char *timeText, const char *period = "");
void clockDashboardSetRetroPreview(bool enabled);
void clockDashboardSetWeatherAnimation(const uint8_t *gifData, size_t size,
                                       const char *iconKey);
void clockDashboardSetRadarSnapshot(const uint16_t *pixels,
                                    const char *frameTime, uint16_t radiusKm,
                                    const char *message, bool loading,
                                    bool fullPreparationInProgress,
                                    bool latestFrame,
                                    uint8_t currentFrameNumber,
                                    uint8_t animationFrameCount,
                                    uint8_t pauseSeconds);

void clockDashboardSetSunnyTest(bool enabled);
bool clockDashboardSunnyTest();

size_t clockDashboardShadowCacheBytes();
size_t clockDashboardDialCacheBytes();

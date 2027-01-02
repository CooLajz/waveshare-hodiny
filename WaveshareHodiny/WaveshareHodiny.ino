#include "ConfigPsramBuffer.h"
#include "ScreenRotation.h"
#include "ClockStyleAutosave.h"
#include "DisplayNotification.h"
#include "BuzzerService.h"
#include "AlarmService.h"
#include "SettingsStore.h"
#include "ForecastDial.h"
#include "ClockTimeFormat.h"
#include "HourlyForecastService.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <esp_sntp.h>
#include <esp_task_wdt.h>
#include <freertos/idf_additions.h>
#include <time.h>

#include "ClockDashboard.h"
#include "ClockBackground.h"
#include "RetroLcd.h"
#include "ClockConfig.h"
#include "ChmiRadarService.h"
#include "RadarClientIdentity.h"
#include "ConfigurationWeb.h"
#include "DayNightLogic.h"
#include "DisplayDriver.h"
#include "Display_ST7701.h"
#include "FirmwareBuild.h"
#include "FirmwareHubCa.h"
#include "FirmwareUpdateService.h"
#include "I2C_Driver.h"
#include "ImprovSerialService.h"
#include "NetworkDiagnostics.h"
#include "NetworkCoordinator.h"
#include "TCA9554PWR.h"
#include "TmepService.h"
#include "WifiOnboarding.h"
#include "WifiProvisioning.h"
#include "WeatherAnimationService.h"

// ClockConfig is intentionally copied under a mutex so the web server and
// background data task always see a consistent snapshot. Keep enough room for
// that snapshot and the display/network calls made from Arduino's loop task.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

#if !FIRMWARE_RELEASE && __has_include("local/secrets.h")
#include "local/secrets.h"
#define HAS_WIFI_SECRETS 1
#else
#define HAS_WIFI_SECRETS 0
#endif

#if HAS_WIFI_SECRETS && defined(HOME_ASSISTANT_URL) && \
    defined(HOME_ASSISTANT_TOKEN) && defined(HA_ENTITY_WEATHER_CODE) && \
    defined(HA_ENTITY_OUTSIDE_TEMPERATURE) && \
    defined(HA_ENTITY_ROOM_TEMPERATURE) && defined(HA_ENTITY_ROOM_CO2) && \
    defined(HA_ENTITY_ROOM_HUMIDITY) && defined(HA_ENTITY_SUN)
#define HAS_HOME_ASSISTANT_SECRETS 1
#else
#define HAS_HOME_ASSISTANT_SECRETS 0
#endif

namespace {
ClockValues sampleValues;
ClockConfig runtimeConfig;
uint32_t homeAssistantMetricRevision = 1;
ClockConfig persistedConfig;
ConfigPsramBuffer<ClockConfig> configSaveStorage;
ConfigPsramBuffer<ClockConfig> dashboardConfigStorage;
bool committedSettingsApplyPending = false;
ClockAppearanceConfig persistedAppearance;
ClockAppearanceConfig activeAppearance;
ClockAppearanceConfig clockPageAppearance;
ClockAppearanceConfig pendingAppearance;
ClockStyleAutosave clockStyleAutosave;
SemaphoreHandle_t runtimeConfigMutex = nullptr;
TaskHandle_t homeAssistantTaskHandle = nullptr;
String usbCommand;
bool screenshotTransferActive = false;
unsigned long displayResyncAt = 0;
int lastDisplayedSecond = -1;
#if !FIRMWARE_RELEASE
int32_t displayTimeOffsetSeconds = 0;
#endif
bool wifiWasConnected = false;
bool timeWasSynchronized = false;
ClockValues pendingHomeAssistantValues;
portMUX_TYPE homeAssistantValuesMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool homeAssistantUpdatePending = false;
volatile bool dayNightLightRefreshRequested = false;
portMUX_TYPE dayNightLightRefreshMux = portMUX_INITIALIZER_UNLOCKED;
bool mdnsStarted = false;
String displayedWifiIp;
bool runtimeConfigurationApplyPending = false;
bool clockAppearanceApplyPending = false;
unsigned long runtimeConfigurationApplyAt = 0;
int lastAutomaticFirmwareCheckDate = -1;
unsigned long lastFirmwareDisplayRefreshAt = 0;
char displayedFirmwareVersion[24] = "";
bool displayedFirmwareUpdateAvailable = false;
bool firmwareDisplayInitialized = false;
#if !FIRMWARE_RELEASE
bool forceNightTestActive = false;
#endif
uint8_t currentDisplayBrightness = 35;
bool displayForcedOff = false;
volatile bool firmwareUpdateDisplayRequested = false;
volatile bool firmwareUpdateDisplayPresented = false;
volatile bool firmwareUpdateBlackRequested = false;
volatile bool firmwareUpdateBlackPresented = false;
volatile bool firmwareUpdateCountdownStarted = false;
volatile unsigned long firmwareUpdateCountdownStartedAt = 0;
uint8_t firmwareUpdateCountdownDisplayed = 0;
bool firmwareUpdateDisplayActive = false;
uint32_t displayedRadarGeneration = UINT32_MAX;
char displayedRadarTime[6] = "";
uint16_t displayedRadarRadiusKm = 50;
bool radarRadiusApplyPending = false;
unsigned long radarRadiusApplyAt = 0;
#if !FIRMWARE_RELEASE
unsigned long radarPreviewStartedAt = 0;
#endif
bool automaticRadarRotationPaused = true;
unsigned long displayModeStartedAt = 0;
bool radarRotationWaitingForCycle = false;
uint32_t radarRotationCycleAtTimeout = 0;
bool radarRedNightModeApplied = false;

constexpr uint32_t LOOP_WATCHDOG_TIMEOUT_MS = 20UL * 1000UL;
constexpr uint32_t NTP_SYNC_INTERVAL_MS = 60UL * 60UL * 1000UL;
constexpr uint32_t HOME_ASSISTANT_REFRESH_MS = 60UL * 1000UL;
constexpr uint32_t HOME_ASSISTANT_RETRY_MS = 5UL * 1000UL;
constexpr uint32_t HOME_ASSISTANT_CONNECT_TIMEOUT_MS = 5000;
constexpr uint32_t HOME_ASSISTANT_RESPONSE_TIMEOUT_MS = 8000;
constexpr uint8_t HOME_ASSISTANT_REQUEST_ATTEMPTS = 2;
constexpr uint32_t HOME_ASSISTANT_REQUEST_RETRY_DELAY_MS = 250;
constexpr uint32_t OPEN_METEO_REFRESH_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t TMEP_REFRESH_MS = 60UL * 1000UL;
constexpr uint32_t EXTERNAL_DATA_RETRY_MS = 60UL * 1000UL;
constexpr time_t VALID_TIME_THRESHOLD = 1700000000;

const char *CZECH_WEEKDAYS[] = {
    "NEDĚLE", "PONDĚLÍ", "ÚTERÝ", "STŘEDA",
    "ČTVRTEK", "PÁTEK", "SOBOTA",
};
const char *CZECH_MONTHS[] = {
    "LEDNA", "ÚNORA", "BŘEZNA", "DUBNA", "KVĚTNA", "ČERVNA",
    "ČERVENCE", "SRPNA", "ZÁŘÍ", "ŘÍJNA", "LISTOPADU", "PROSINCE",
};
const char *ENGLISH_WEEKDAYS[] = {
    "SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY",
    "THURSDAY", "FRIDAY", "SATURDAY",
};
const char *ENGLISH_MONTHS[] = {
    "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
    "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER",
};

void applyDevelopmentDefaults(ClockConfig &config);

ClockConfig runtimeConfigSnapshot(uint32_t *metricRevision = nullptr) {
  ClockConfig config;
  // A single named return allows construction in the caller's destination.
  // Returning runtimeConfig in a separate branch forced another ~3 KiB copy.
  if (runtimeConfigMutex == nullptr) {
    config = runtimeConfig;
    if (metricRevision) *metricRevision = homeAssistantMetricRevision;
  } else {
    xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
    config = runtimeConfig;
    if (metricRevision) *metricRevision = homeAssistantMetricRevision;
    xSemaphoreGive(runtimeConfigMutex);
  }
  return config;
}

// Volá se pod zámkem konfigurace. Starší odpověď HA nesmí určit jednotku nového čidla.
void setRuntimeConfig(const ClockConfig &config) {
  if (runtimeConfig.dataSource != config.dataSource ||
      strcmp(runtimeConfig.homeAssistantUrl, config.homeAssistantUrl) ||
      strcmp(runtimeConfig.homeAssistantToken, config.homeAssistantToken) ||
      strcmp(runtimeConfig.leftSide.temperatureEntityId, config.leftSide.temperatureEntityId) ||
      strcmp(runtimeConfig.rightSide.temperatureEntityId, config.rightSide.temperatureEntityId) ||
      strcmp(runtimeConfig.metricA.entityId, config.metricA.entityId) ||
      strcmp(runtimeConfig.metricB.entityId, config.metricB.entityId)) {
    ++homeAssistantMetricRevision;
  }
  runtimeConfig = config;
  applyDevelopmentDefaults(runtimeConfig);
}

const char *homeAssistantMetricUnitForWeb(size_t slot, WeatherQuantity &quantity) {
  if (sampleValues.homeAssistantMetricRevision != homeAssistantMetricRevision) return nullptr;
  const ClockMetricReading &reading = sampleValues.metrics[slot];
  if (!std::isfinite(reading.value) && !reading.sourceUnit[0]) return nullptr;
  quantity = reading.quantity;
  return reading.sourceUnit;
}

bool runtimeRadarAvailable() {
  if (runtimeConfigMutex == nullptr) return clockConfigRadarAvailable(runtimeConfig);
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  const bool available = clockConfigRadarAvailable(runtimeConfig);
  xSemaphoreGive(runtimeConfigMutex);
  return available;
}

void loadRuntimeConfigForWeb(ClockConfig &config) {
  if (runtimeConfigMutex == nullptr) {
    config = runtimeConfig;
    return;
  }
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  config = runtimeConfig;
  xSemaphoreGive(runtimeConfigMutex);
}

bool digitalAppearanceApplyPending = false;

bool previewDigitalAppearanceFromWeb(const ClockConfig &config) {
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  runtimeConfig = config;
  xSemaphoreGive(runtimeConfigMutex);
  digitalAppearanceApplyPending = true;
  return true;
}

void applyPendingDigitalAppearance() {
  if (!digitalAppearanceApplyPending) return;
  ClockConfig *storage = dashboardConfigStorage.get();
  if (storage == nullptr) return;
  ClockConfig &dashboardConfigBuffer = *storage;
  digitalAppearanceApplyPending = false;
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  dashboardConfigBuffer = runtimeConfig;
  xSemaphoreGive(runtimeConfigMutex);
  lastDisplayedSecond = -1;
  clockDashboardApplyConfiguration(dashboardConfigBuffer);
}

bool saveRuntimeConfig(const ClockConfig &config, bool tokenWasSubmitted) {
  ClockConfig *storage = configSaveStorage.get();
  if (storage == nullptr) return false;
  ClockConfig &configSaveBuffer = *storage;
  configSaveBuffer = config;
  if (!tokenWasSubmitted) {
    clockConfigCopy(configSaveBuffer.homeAssistantToken,
                    sizeof(configSaveBuffer.homeAssistantToken),
                    persistedConfig.homeAssistantToken);
  }
  if (!clockConfigSave(configSaveBuffer)) return false;
  radarRadiusApplyPending = false;
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  persistedConfig = configSaveBuffer;
  setRuntimeConfig(configSaveBuffer);
  xSemaphoreGive(runtimeConfigMutex);
  runtimeConfigurationApplyPending = true;
  runtimeConfigurationApplyAt = millis() + 250;
  if (homeAssistantTaskHandle != nullptr) xTaskNotifyGive(homeAssistantTaskHandle);
  return true;
}

void loadClockAppearanceForWeb(ClockAppearanceConfig &saved,
                               ClockAppearanceConfig &active) {
  saved = persistedAppearance;
  active = activeAppearance;
}

bool previewClockAppearanceFromWeb(const ClockAppearanceConfig &appearance) {
  clockStyleAutosave.cancel();
  activeAppearance = appearance;
  activeAppearance.style = constrain(
      activeAppearance.style, static_cast<uint8_t>(CLOCK_STYLE_DIGITAL),
      static_cast<uint8_t>(CLOCK_STYLE_FORECAST));
  activeAppearance.analogBackgroundColor &= 0xFFFFFF;
  activeAppearance.analogToneColor &= 0xFFFFFF;
  activeAppearance.analogHandToneColor &= 0xFFFFFF;
  activeAppearance.analogCardinalAccentColor &= 0xFFFFFF;
  activeAppearance.analogDateFormat = constrain(
      activeAppearance.analogDateFormat,
      static_cast<uint8_t>(CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH),
      static_cast<uint8_t>(CLOCK_DATE_FORMAT_DAY_MONTH));
  activeAppearance.analogDateColor &= 0xFFFFFF;
  activeAppearance.monochromeWeatherIconColor &= 0xFFFFFF;
  if (activeAppearance.style != CLOCK_STYLE_FORECAST)
    clockPageAppearance = activeAppearance;
  clockPageAppearance.unitProfile = activeAppearance.unitProfile;
  clockPageAppearance.useFahrenheit = activeAppearance.useFahrenheit;
  clockPageAppearance.decimalSeparator = activeAppearance.decimalSeparator;
  pendingAppearance = activeAppearance;
  clockAppearanceApplyPending = true;
  return true;
}

// Updating saved clock settings must not navigate away from the forecast page.
void applySavedClockAppearance() {
  clockStyleAutosave.cancel();
  const bool forecastVisible = activeAppearance.style == CLOCK_STYLE_FORECAST;
  clockPageAppearance = persistedAppearance;
  activeAppearance = persistedAppearance;
  if (forecastVisible) activeAppearance.style = CLOCK_STYLE_FORECAST;
  pendingAppearance = activeAppearance;
  clockAppearanceApplyPending = true;
}

bool saveClockAppearanceFromWeb(const ClockAppearanceConfig &appearance) {
  ClockAppearanceConfig normalized = appearance;
  normalized.style = constrain(
      normalized.style, static_cast<uint8_t>(CLOCK_STYLE_DIGITAL),
      static_cast<uint8_t>(CLOCK_STYLE_FORECAST));
  normalized.analogBackgroundColor &= 0xFFFFFF;
  normalized.analogToneColor &= 0xFFFFFF;
  normalized.analogHandToneColor &= 0xFFFFFF;
  normalized.analogCardinalAccentColor &= 0xFFFFFF;
  normalized.analogDateFormat = constrain(
      normalized.analogDateFormat,
      static_cast<uint8_t>(CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH),
      static_cast<uint8_t>(CLOCK_DATE_FORMAT_DAY_MONTH));
  normalized.analogDateColor &= 0xFFFFFF;
  normalized.monochromeWeatherIconColor &= 0xFFFFFF;
  if (!clockAppearanceSave(normalized)) return false;
  persistedAppearance = normalized;
  applySavedClockAppearance();
  return true;
}

// Called only after the complete settings transaction has committed.
void applyCommittedSettingsFromWeb() {
  clockStyleAutosave.cancel();
  committedSettingsApplyPending = true;
  ClockConfig *storage = configSaveStorage.get();
  if (storage == nullptr) return;
  ClockConfig &saved = *storage;
  if (!clockConfigLoad(saved)) return;
  committedSettingsApplyPending = false;
  clockAppearanceLoad(persistedAppearance, saved.leftWeatherIconColor,
                      saved.dateFormat, saved.dateColor);
  applySavedClockAppearance();
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  persistedConfig = saved;
  setRuntimeConfig(saved);
  xSemaphoreGive(runtimeConfigMutex);
  radarRadiusApplyPending = false;
  runtimeConfigurationApplyPending = true;
  runtimeConfigurationApplyAt = millis() + 750;
  if (homeAssistantTaskHandle != nullptr) xTaskNotifyGive(homeAssistantTaskHandle);
}

void applyPendingClockAppearance() {
  if (!clockAppearanceApplyPending) return;
  clockAppearanceApplyPending = false;
  clockDashboardApplyAppearance(pendingAppearance);
  lastDisplayedSecond = -1;
}

void applyPendingRuntimeConfiguration() {
  if (!runtimeConfigurationApplyPending ||
      static_cast<long>(millis() - runtimeConfigurationApplyAt) < 0) {
    return;
  }
  ClockConfig *storage = dashboardConfigStorage.get();
  if (storage == nullptr) return;
  ClockConfig &dashboardConfigBuffer = *storage;
  runtimeConfigurationApplyPending = false;
  runtimeConfigurationApplyAt = 0;
  automaticRadarRotationPaused = true;
  radarRotationWaitingForCycle = false;
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  dashboardConfigBuffer = runtimeConfig;
  xSemaphoreGive(runtimeConfigMutex);
  clockTimezoneSet(dashboardConfigBuffer.timeZone);
  lastDisplayedSecond = -1;
  clockDashboardApplyConfiguration(dashboardConfigBuffer);
  const bool radarAvailable =
      clockConfigRadarAvailable(dashboardConfigBuffer);
  chmiRadarServiceSetActive(
      radarAvailable && clockDashboardRadarVisible(),
      radarAvailable && dashboardConfigBuffer.automaticRadarRotation && dashboardConfigBuffer.radarDisplaySeconds > 0,
      dashboardConfigBuffer);
  // Zápis do flash může na ESP32-S3 rozhodit vertikální synchronizaci RGB
  // panelu. Provádíme ji až po dokončení obsluhy HTTP požadavku.
  LCD_Resync();
  displayResyncAt = millis() + 750;
}

void applyDevelopmentDefaults(ClockConfig &config) {
#if HAS_HOME_ASSISTANT_SECRETS && defined(WAVESHARE_DEVELOPMENT_BUILD)
  if (config.homeAssistantUrl[0] == '\0') {
    clockConfigCopy(config.homeAssistantUrl, sizeof(config.homeAssistantUrl),
                    HOME_ASSISTANT_URL);
  }
  if (config.homeAssistantToken[0] == '\0') {
    clockConfigCopy(config.homeAssistantToken,
                    sizeof(config.homeAssistantToken), HOME_ASSISTANT_TOKEN);
  }
  if (config.weatherEntityId[0] == '\0') {
    clockConfigCopy(config.weatherEntityId, sizeof(config.weatherEntityId),
                    HA_ENTITY_WEATHER_CODE);
  }
  if (config.leftSide.temperatureEntityId[0] == '\0') {
    clockConfigCopy(config.leftSide.temperatureEntityId,
                    sizeof(config.leftSide.temperatureEntityId),
                    HA_ENTITY_OUTSIDE_TEMPERATURE);
  }
  if (config.rightSide.temperatureEntityId[0] == '\0') {
    clockConfigCopy(config.rightSide.temperatureEntityId,
                    sizeof(config.rightSide.temperatureEntityId),
                    HA_ENTITY_ROOM_TEMPERATURE);
  }
  if (config.metricA.entityId[0] == '\0') {
    clockConfigCopy(config.metricA.entityId, sizeof(config.metricA.entityId),
                    HA_ENTITY_ROOM_CO2);
  }
  if (config.metricB.entityId[0] == '\0') {
    clockConfigCopy(config.metricB.entityId, sizeof(config.metricB.entityId),
                    HA_ENTITY_ROOM_HUMIDITY);
  }
  if (config.sunEntityId[0] == '\0') {
    clockConfigCopy(config.sunEntityId, sizeof(config.sunEntityId), HA_ENTITY_SUN);
  }
#endif
}

void handleBrightnessPreview(uint8_t brightness) {
  currentDisplayBrightness = constrain(brightness, 1, 100);
  Set_Backlight(displayForcedOff ? 0 : currentDisplayBrightness);
}

void handleDisplayPower(bool forcedOff) {
  if (displayForcedOff == forcedOff) return;
  displayForcedOff = forcedOff;
  if (displayForcedOff) {
    Set_Backlight(0);
    LCD_Sleep();
    return;
  }
  LCD_Wake();
  displayDriverRefresh();
  Set_Backlight(currentDisplayBrightness);
}

bool displayPowerForcedOff() {
  return displayForcedOff;
}

void handleSettingsOpen() {
  configurationWebEnsureActive();
  clockDashboardSetWebMode(configurationWebMode());
}

void handleRadarVisibility(bool visible) {
#if !FIRMWARE_RELEASE
  if (radarPreviewStartedAt) {
    if (visible) return;  // USB starts the requested provider directly.
    radarPreviewStartedAt = 0;
    digitalAppearanceApplyPending = true;
  }
#endif
  displayModeStartedAt = millis();
  automaticRadarRotationPaused = false;
  radarRotationWaitingForCycle = false;
  const ClockConfig config = runtimeConfigSnapshot();
  const bool radarAvailable = clockConfigRadarAvailable(config);
  chmiRadarServiceSetActive(radarAvailable && visible,
                            radarAvailable && config.automaticRadarRotation && config.radarDisplaySeconds > 0,
                            config);
}

void handleRadarRangeChange(int8_t direction) {
  static constexpr uint16_t RADAR_RADII[] = {25, 50, 100, 200, 0};
  // Read/modify only the radar fields under the same lock. A full configuration
  // snapshot here nested with the gesture and loop snapshots exhausted stack.
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  if (!clockConfigRadarAvailable(runtimeConfig)) {
    xSemaphoreGive(runtimeConfigMutex);
    return;
  }
  size_t index = 1;
  for (size_t candidate = 0; candidate < 5; ++candidate) {
    if (RADAR_RADII[candidate] == runtimeConfig.radarRadiusKm) {
      index = candidate;
      break;
    }
  }
  if (direction > 0 && index + 1 < 5)
    ++index;
  else if (direction < 0 && index > 0)
    --index;
  else {
    xSemaphoreGive(runtimeConfigMutex);
    return;
  }
  runtimeConfig.radarRadiusKm = RADAR_RADII[index];
  xSemaphoreGive(runtimeConfigMutex);
  radarRadiusApplyPending = true;
  radarRadiusApplyAt = millis() + 350;
  displayModeStartedAt = millis();
  radarRotationWaitingForCycle = false;
}

void maintainRadarRangeChange() {
  if (radarRadiusApplyPending &&
      static_cast<long>(millis() - radarRadiusApplyAt) >= 0) {
    radarRadiusApplyPending = false;
    radarRadiusApplyAt = 0;
    const ClockConfig config = runtimeConfigSnapshot();
    if (clockConfigRadarAvailable(config) &&
        (clockDashboardRadarVisible() || (config.automaticRadarRotation && config.radarDisplaySeconds > 0))) {
      chmiRadarServiceSetActive(clockDashboardRadarVisible(),
                                config.automaticRadarRotation && config.radarDisplaySeconds > 0,
                                config);
    }
  }
}

void loadRadarRangeStateForWeb(uint16_t &savedRadiusKm,
                               uint16_t &activeRadiusKm) {
  savedRadiusKm = persistedConfig.radarRadiusKm;
  activeRadiusKm = runtimeConfigSnapshot().radarRadiusKm;
}

bool previewRadarRangeFromWeb(uint16_t radiusKm) {
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  if (!clockConfigRadarAvailable(runtimeConfig)) {
    xSemaphoreGive(runtimeConfigMutex);
    return false;
  }
  runtimeConfig.radarRadiusKm = radiusKm;
  const ClockConfig config = runtimeConfig;
  xSemaphoreGive(runtimeConfigMutex);
  radarRadiusApplyPending = false;
  radarRadiusApplyAt = 0;
  displayModeStartedAt = millis();
  radarRotationWaitingForCycle = false;
  if (clockDashboardRadarVisible() || (config.automaticRadarRotation && config.radarDisplaySeconds > 0)) {
    chmiRadarServiceSetActive(clockDashboardRadarVisible(),
                              config.automaticRadarRotation && config.radarDisplaySeconds > 0,
                              config);
  }
  return true;
}

void showDisplayPage(uint8_t page, int8_t direction) {
  if (!clockDashboardRadarVisible() && activeAppearance.style != CLOCK_STYLE_FORECAST)
    clockPageAppearance = activeAppearance;
  if (clockPageAppearance.style == CLOCK_STYLE_FORECAST) clockPageAppearance.style = CLOCK_STYLE_DIGITAL;
  if (page != 2) {
    activeAppearance = clockPageAppearance;
    if (page == 1) activeAppearance.style = CLOCK_STYLE_FORECAST;
  }
  clockDashboardSwipePage(activeAppearance, page == 2, direction);
  displayModeStartedAt = millis();
  radarRotationWaitingForCycle = false;
  lastDisplayedSecond = -1;
}

void maintainAutomaticRadarRotation() {
#if !FIRMWARE_RELEASE
  if (radarPreviewStartedAt) {
    if (millis() - radarPreviewStartedAt >= 120000UL) clockDashboardSetRadarVisible(false);
    return;
  }
#endif
  const ClockConfig config = runtimeConfigSnapshot();
  const bool allowed = config.automaticRadarRotation &&
      WiFi.status() == WL_CONNECTED && timeWasSynchronized &&
      !displayForcedOff && !alarmServiceActive() && !displayNotificationActive() &&
      clockDashboardAutomaticRotationAllowed();
  if (!allowed) {
    automaticRadarRotationPaused = true;
    radarRotationWaitingForCycle = false;
    return;
  }
  const unsigned long now = millis();
  if (automaticRadarRotationPaused) {
    automaticRadarRotationPaused = false;
    displayModeStartedAt = now;
    radarRotationWaitingForCycle = false;
    return;
  }
  const uint8_t current = clockDashboardRadarVisible() ? 2 :
      (activeAppearance.style == CLOCK_STYLE_FORECAST ? 1 : 0);
  uint16_t seconds[3] = {config.clockDisplaySeconds, config.forecastDisplaySeconds,
      static_cast<uint16_t>(clockConfigRadarAvailable(config) ? config.radarDisplaySeconds : 0)};
  if (!seconds[0] && !seconds[1] && !seconds[2]) return;
  if (now - displayModeStartedAt < static_cast<unsigned long>(seconds[current]) * 1000UL) return;
  ChmiRadarSnapshot snapshot;
  chmiRadarServiceSnapshot(snapshot);
  if (current != 2 && !snapshot.readyForRotation)
    seconds[2] = 0; // A loading/unavailable radar must not stall the other pages.
  const uint8_t next = nextRotationPage(current, seconds);
  if (next == current) return;
  if (current == 2 && seconds[2] && snapshot.ready && snapshot.animationFrameCount > 1) {
    if (!radarRotationWaitingForCycle) {
      radarRotationWaitingForCycle = true;
      radarRotationCycleAtTimeout = snapshot.completedAnimationCycles;
      return;
    }
    if (snapshot.completedAnimationCycles == radarRotationCycleAtTimeout) return;
  }
  showDisplayPage(next, -1);
}

void maintainDisplayGestures() {
  if (alarmServiceBlocksTouch() || displayNotificationActive()) {
    displayDriverTakeSwipe(false, false);
    if (displayDriverTakeSingleClick()) {
      if (alarmServiceActive()) {
        alarmServiceDismiss();
        displayDriverDiscardTouchUntilRelease();
      }
      else displayNotificationDismiss();
    }
    return;
  }
  const DisplaySwipe swipe = displayDriverTakeSwipe(
      clockDashboardAutomaticRotationAllowed(), clockDashboardTransitionActive());
  const bool radarAvailable = swipe.direction != 0 && runtimeRadarAvailable();
  const int8_t horizontalSwipeDirection = swipe.vertical ? 0 : swipe.direction;
  if (horizontalSwipeDirection != 0) {
    const uint8_t pageCount = radarAvailable ? 3 : 2;
    const uint8_t page = clockDashboardRadarVisible() ? 2 :
        (activeAppearance.style == CLOCK_STYLE_FORECAST ? 1 : 0);
    const uint8_t next = (page + (horizontalSwipeDirection < 0 ? 1 : pageCount - 1)) % pageCount;
    showDisplayPage(next, horizontalSwipeDirection);
  }
  const int8_t verticalSwipeDirection = swipe.vertical ? swipe.direction : 0;
  if (verticalSwipeDirection != 0) {
    if (clockDashboardRadarVisible()) {
      if (radarAvailable) handleRadarRangeChange(verticalSwipeDirection);
    } else if (activeAppearance.style != CLOCK_STYLE_FORECAST) {
      // Fyzický test panelu ukázal opačný svislý směr než názvy CST820 gest.
      // Normalizujeme pouze ciferníky; zavedené ovládání radaru zůstává stejné.
      const int8_t clockSwipeDirection = -verticalSwipeDirection;
      ClockAppearanceConfig appearance = activeAppearance;
      constexpr uint8_t styleCount = CLOCK_STYLE_RETRO_LCD + 1;
      appearance.style = (appearance.style +
          (clockSwipeDirection < 0 ? 1 : styleCount - 1)) % styleCount;
      activeAppearance = appearance;
      clockPageAppearance = appearance;
      clockStyleAutosave.select(appearance.style, persistedAppearance.style, millis());
      clockDashboardSwipeAppearance(appearance, clockSwipeDirection);
      lastDisplayedSecond = -1;
      displayModeStartedAt = millis();
      radarRotationWaitingForCycle = false;
    }
  }
  if (displayDriverTakeSingleClick()) clockDashboardHandleShortClick();
}

void maintainClockStyleAutosave() {
  if (!clockStyleAutosave.due(millis()) || clockDashboardTransitionActive() ||
      screenshotTransferActive || committedSettingsApplyPending ||
      firmwareUpdateDisplayActive) return;
  const uint8_t style = clockStyleAutosave.style();
  const bool saved = clockAppearanceSaveStyle(style);
  clockStyleAutosave.completed(saved, millis());
  if (saved) persistedAppearance.style = style;
  // One small NVS scalar write: no UI rebuild, configuration apply or resync.
}

void maintainRadarDisplay() {
  ChmiRadarSnapshot snapshot;
  chmiRadarServiceSnapshot(snapshot);
  if (snapshot.generation == displayedRadarGeneration &&
      strcmp(snapshot.frameTime, displayedRadarTime) == 0)
    return;
  displayedRadarGeneration = snapshot.generation;
  displayedRadarRadiusKm = snapshot.radiusKm;
  strlcpy(displayedRadarTime, snapshot.frameTime,
          sizeof(displayedRadarTime));
  clockDashboardSetRadarSnapshot(snapshot.pixels, snapshot.frameTime,
                                 displayedRadarRadiusKm,
                                 snapshot.message, snapshot.loading,
                                 snapshot.fullPreparationInProgress,
                                 snapshot.latestFrame,
                                 snapshot.currentFrameNumber,
                                 snapshot.animationFrameCount,
                                 snapshot.pauseSeconds);
}

void maintainRadarNightVisual() {
  const ClockConfig config = runtimeConfigSnapshot();
  const bool enabled =
      clockDashboardNightModeEnabled() &&
      config.nightVisualMode == CLOCK_NIGHT_VISUAL_RED;
  if (radarRedNightModeApplied == enabled) return;
  radarRedNightModeApplied = enabled;
  chmiRadarServiceSetRedNightMode(enabled);
}

void handleConfigurationWebStatus(bool active) {
  clockDashboardSetWebActive(active);
}

void loadSunTransitionTimesForWeb(uint64_t &nextSunriseTimestamp,
                                  uint64_t &nextSunsetTimestamp) {
  nextSunriseTimestamp = sampleValues.nextSunriseTimestamp;
  nextSunsetTimestamp = sampleValues.nextSunsetTimestamp;
}

bool requestHomeAssistantRefreshFromWeb() {
  if (homeAssistantTaskHandle == nullptr) return false;
  portENTER_CRITICAL(&dayNightLightRefreshMux);
  dayNightLightRefreshRequested = true;
  portEXIT_CRITICAL(&dayNightLightRefreshMux);
  xTaskNotifyGive(homeAssistantTaskHandle);
  return true;
}

bool consumeDayNightLightRefreshRequest() {
  portENTER_CRITICAL(&dayNightLightRefreshMux);
  const bool requested = dayNightLightRefreshRequested;
  dayNightLightRefreshRequested = false;
  portEXIT_CRITICAL(&dayNightLightRefreshMux);
  return requested;
}

void loadDayNightStatusForWeb(bool &sunAvailable, bool &sunIsDay,
                              bool &lightAvailable, bool &lightOn,
                              bool &nightMode) {
  sunAvailable = sampleValues.sunStateAvailable;
  sunIsDay = sampleValues.weatherIsDay;
  lightAvailable = sampleValues.dayNightLightStateAvailable;
  lightOn = sampleValues.dayNightLightOn;
  nightMode = clockDashboardNightModeEnabled();
}

bool saveAlarmSettings(const AlarmSettings &alarms) {
  if (settingsTransactionActive()) return false;
  const AlarmSettings &old = persistedConfig.alarms;
  if (memcmp(old.entries, alarms.entries, sizeof(old.entries)) != 0) return false;
  const uint32_t before[] = {old.enabled, old.skippedEpoch, old.lastMinuteKey};
  const uint32_t after[] = {alarms.enabled, alarms.skippedEpoch, alarms.lastMinuteKey};
  unsigned changed = 0, field = 0;
  for (unsigned i = 0; i < 3; ++i) if (before[i] != after[i]) { ++changed; field = i; }
  // Each quick action changes one scalar, never the complete configuration.
  if (changed > 1 || (changed && !settingsSaveAlarmValue(field, after[field]))) return false;
  persistedConfig.alarms = alarms;
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  runtimeConfig.alarms = alarms;
  xSemaphoreGive(runtimeConfigMutex);
  return true;
}

void handleSettingsSave(uint8_t clockStyle, uint8_t dayBrightness,
                        uint8_t nightBrightness,
                        bool automaticDayNight, bool secondRingEnabled,
                        uint8_t selectedSecondEffect,
                        bool animatedWeatherIcons, uint8_t weatherIconStyle,
                        bool automaticFirmwareUpdate, uint8_t webMode) {
  ClockConfig config = runtimeConfigSnapshot();
  config.dayBrightness = constrain(dayBrightness, 1, 100);
  config.nightBrightness = constrain(nightBrightness, 1, 100);
  config.automaticDayNight = automaticDayNight;
  config.secondRingEnabled = secondRingEnabled;
  config.secondEffect = selectedSecondEffect;
  config.animatedWeatherIcons = animatedWeatherIcons;
  config.weatherIconStyle = weatherIconStyle;
  config.automaticFirmwareUpdate = automaticFirmwareUpdate;
  if (saveRuntimeConfig(config, false)) {
    clockStyleAutosave.cancel();
    ClockAppearanceConfig appearance = persistedAppearance;
    appearance.style = constrain(
        clockStyle, static_cast<uint8_t>(CLOCK_STYLE_DIGITAL),
        static_cast<uint8_t>(CLOCK_STYLE_FORECAST));
    if (appearance.style != persistedAppearance.style)
      saveClockAppearanceFromWeb(appearance);
    configurationWebSetMode(static_cast<ConfigurationWebMode>(webMode));
    clockDashboardSetWebMode(configurationWebMode());
  }
}

void handleSettingsFirmwareCheck() {
  firmwareUpdateServiceRequestCheck(false);
}

void handleSettingsFirmwareInstall() {
  firmwareUpdateServiceRequestCheck(true);
}

#if !FIRMWARE_RELEASE
// USB-only preview: no writes to the weather location, radar settings or NVS.
// RADARTEST PL 0, RADARTEST PL 50 SRI, RADARTEST SK 50, RADARTEST CZ 200, RADARTESTOFF.
void previewRadarOverUsb(const String &command) {
  ClockConfig *config = dashboardConfigStorage.get();
  if (!config || !timeWasSynchronized) {
    Serial.println("RADAR_TEST_NOT_READY");
    return;
  }
  xSemaphoreTake(runtimeConfigMutex, portMAX_DELAY);
  *config = runtimeConfig;
  xSemaphoreGive(runtimeConfigMutex);
  if (command == "RADARTESTOFF") {
    radarPreviewStartedAt = 0;
    clockDashboardSetRadarVisible(false);
    clockDashboardApplyConfiguration(*config);
    Serial.println("RADAR_TEST_OFF");
    return;
  }
  // Optional display overrides exercise the real renderer without changing saved preferences.
  char country[3] = {}, product[5] = {}, extra = 0;
  unsigned km = 0, palette = config->radarPalette, legend = config->radarLegend;
  const int fields = sscanf(command.c_str(), "RADARTEST %2[A-Z] %u %4[A-Z] %u %u%c",
                            country, &km, product, &palette, &legend, &extra);
  const bool validProduct = (!strcmp(country, "PL") && (!strcmp(product, "SRI") || !strcmp(product, "CMAX"))) ||
                            (!strcmp(country, "CZ") && (!strcmp(product, "MAX") || !strcmp(product, "MASK"))) ||
                            (!strcmp(country, "SK") && !strcmp(product, "ZMAX"));
  if ((fields != 2 && fields != 3 && fields != 5) || (fields >= 3 && !validProduct) ||
      palette > CLOCK_PALETTE_IMGW || legend > CLOCK_LEGEND_RIGHT ||
      (km != 0 && km != 25 && km != 50 && km != 100 && km != 200)) {
    Serial.println("RADAR_TEST_INVALID");
    return;
  }
  config->radarPalette = palette;
  config->radarLegend = legend;
  if (!strcmp(country, "PL")) {
    config->openMeteoCountry = CLOCK_LOCATION_COUNTRY_POLAND;
    config->radarPolishProduct = !strcmp(product, "SRI") ? CLOCK_IMGW_SRI : CLOCK_IMGW_CMAX;
    config->openMeteoLatitude = 50.89973f;
    config->openMeteoLongitude = 15.72899f;
  } else if (!strcmp(country, "SK")) {
    config->openMeteoCountry = CLOCK_LOCATION_COUNTRY_SLOVAKIA;
    config->openMeteoLatitude = 48.736f;
    config->openMeteoLongitude = 19.146f;
  } else if (!strcmp(country, "CZ")) {
    if (fields >= 3) config->radarSource = !strcmp(product, "MASK") ?
        CLOCK_RADAR_SOURCE_MAX_Z_MASKED : CLOCK_RADAR_SOURCE_MAX_Z;
    config->openMeteoCountry = CLOCK_LOCATION_COUNTRY_CZECHIA;
    config->openMeteoLatitude = 49.1951f;
    config->openMeteoLongitude = 16.6068f;
  } else {
    Serial.println("RADAR_TEST_INVALID");
    return;
  }
  config->radarMode = CLOCK_RADAR_AUTO;
  config->radarRadiusKm = km;
  clockDashboardApplyConfiguration(*config);
  radarPreviewStartedAt = millis();
  clockDashboardSetRadarVisible(true);
  if (clockDashboardRadarVisible()) {
    chmiRadarServiceSetActive(true, false, *config);
    Serial.println("RADAR_TEST_ON");
  } else {
    radarPreviewStartedAt = 0;
    digitalAppearanceApplyPending = true;
    Serial.println("RADAR_TEST_BUSY");
  }
}
#endif

void handleUsbCommands() {
#if !FIRMWARE_RELEASE
  while (Serial.available() > 0) {
    const char character = static_cast<char>(Serial.read());
    if (character == '\n' || character == '\r') {
      usbCommand.trim();
      if (usbCommand == "SCREENSHOT" && !screenshotTransferActive) {
        Serial.println("WSFB1_BEGIN");
        if (!displayDriverBeginFramebufferCapture(Serial)) {
          Serial.println("WSFB1_ERROR");
        } else {
          screenshotTransferActive = true;
        }
      } else if (usbCommand.startsWith("RADARTEST") && !screenshotTransferActive) {
        previewRadarOverUsb(usbCommand);
      } else if (usbCommand == "DISPLAYSTATS" && !screenshotTransferActive) {
        displayDriverPrintRenderStats(Serial);
      } else if ((usbCommand == "PANELCLOCK30" || usbCommand == "PANELCLOCK12") &&
                 !screenshotTransferActive) {
        const uint32_t frequency = usbCommand == "PANELCLOCK30" ? 30000000U : 12000000U;
        if (Touch_GetController() != TouchController::GT911 || LCD_IsSleeping() ||
            !LCD_SetPixelClock(frequency)) {
          Serial.println("PANEL_CLOCK_ERROR");
        } else {
          Serial.printf("PANEL_CLOCK_HZ=%lu\n", static_cast<unsigned long>(LCD_GetPixelClock()));
        }
      } else if ((usbCommand == "PANELGAMMA21" || usbCommand == "PANELGAMMA28") &&
                 !screenshotTransferActive) {
        const bool reference21 = usbCommand == "PANELGAMMA21";
        if (!LCD_SetDiagnosticGamma(reference21)) {
          Serial.println("PANEL_GAMMA_ERROR");
        } else {
          Serial.println(reference21 ? "PANEL_GAMMA_21_REFERENCE" : "PANEL_GAMMA_28_FACTORY");
        }
      } else if (usbCommand == "SUNTEST" || usbCommand == "SUNTESTOFF") {
        clockDashboardSetSunnyTest(usbCommand == "SUNTEST");
        Serial.println(clockDashboardSunnyTest() ? "SUN_TEST_ON" : "SUN_TEST_OFF");
      } else if (usbCommand == "FORECAST" && !screenshotTransferActive) {
        ClockAppearanceConfig appearance = activeAppearance;
        appearance.style = CLOCK_STYLE_FORECAST;
        previewClockAppearanceFromWeb(appearance);
        Serial.println("FORECAST_ON");
      } else if (usbCommand == "RETRO" && !screenshotTransferActive) {
        clockDashboardSetRetroPreview(true);
        Serial.println("RETRO_ON");
      } else if (usbCommand == "RETROOFF" && !screenshotTransferActive) {
        clockDashboardSetRetroPreview(false);
        Serial.println("RETRO_OFF");
      } else if (usbCommand == "SETTINGS" && !screenshotTransferActive) {
        clockDashboardShowSettings();
        Serial.println("SETTINGS_OPEN");
      } else if (usbCommand == "SETTINGS2" && !screenshotTransferActive) {
        clockDashboardShowSettingsPage(1);
        Serial.println("SETTINGS_OPEN");
      } else if (usbCommand == "SETTINGS3" && !screenshotTransferActive) {
        clockDashboardShowSettingsPage(2);
        Serial.println("SETTINGS_OPEN");
      } else if (usbCommand == "SETTINGS4" && !screenshotTransferActive) {
        clockDashboardShowSettingsPage(3);
        Serial.println("SETTINGS_OPEN");
      } else if (usbCommand == "SETTINGS5" && !screenshotTransferActive) {
        clockDashboardShowSettingsPage(4);
        Serial.println("SETTINGS_OPEN");
      } else if (usbCommand == "NIGHT" && !screenshotTransferActive) {
        clockDashboardSetNightMode(true);
        Serial.println("NIGHT_OPEN");
      } else if (usbCommand == "NIGHTTEST" && !screenshotTransferActive) {
        forceNightTestActive = true;
        sampleValues.weatherIsDay = false;
        sampleValues.sunStateAvailable = true;
        clockDashboardUpdate(sampleValues);
        Serial.println("NIGHT_TEST_ON");
      } else if (usbCommand == "NIGHTTESTOFF" && !screenshotTransferActive) {
        forceNightTestActive = false;
        if (homeAssistantTaskHandle != nullptr)
          xTaskNotifyGive(homeAssistantTaskHandle);
        Serial.println("NIGHT_TEST_OFF");
      } else if (usbCommand == "WEBLOCK" && !screenshotTransferActive) {
        configurationWebLockForTest();
        Serial.println("WEB_CONFIG_LOCKED");
      } else if (usbCommand == "WEBUNLOCK" && !screenshotTransferActive) {
        configurationWebUnlockForTest();
        Serial.println("WEB_CONFIG_UNLOCKED");
      } else if (usbCommand.startsWith("TIMEOFFSET") &&
                 !screenshotTransferActive) {
        const String minutesText = usbCommand.substring(10);
        char *end = nullptr;
        const long minutes = strtol(minutesText.c_str(), &end, 10);
        if (end != minutesText.c_str() && *end == '\0' &&
            minutes >= -720 && minutes <= 720) {
          displayTimeOffsetSeconds = static_cast<int32_t>(minutes * 60L);
          lastDisplayedSecond = -1;
          Serial.printf("TIME_OFFSET_MINUTES=%ld\n", minutes);
        } else {
          Serial.println("TIME_OFFSET_ERROR");
        }
      }
      usbCommand = "";
    } else if (usbCommand.length() < 32) {
      usbCommand += character;
    } else {
      usbCommand = "";
    }
  }
#endif
}

void streamScreenshot() {
#if !FIRMWARE_RELEASE
  if (!screenshotTransferActive) return;
  if (!displayDriverStreamFramebufferChunk(Serial)) return;

  Serial.println();
  Serial.println("WSFB1_END");
  screenshotTransferActive = false;
  LCD_Resync();
#endif
}

void maintainDisplaySync() {
  if (displayResyncAt == 0 ||
      static_cast<long>(millis() - displayResyncAt) < 0) {
    return;
  }
  LCD_Resync();
  displayResyncAt = 0;
}

void initializeNetworkTime() {
  clockTimezoneSet(runtimeConfig.timeZone);
  configTzTime("UTC0", "pool.ntp.org",
               "time.cloudflare.com");
  sntp_set_sync_interval(NTP_SYNC_INTERVAL_MS);
#if !FIRMWARE_RELEASE
#if HAS_WIFI_SECRETS
  Serial.println("Wi-Fi a NTP inicializovany");
#else
  Serial.println("Wi-Fi konfigurace chybi; cas zustava demonstracni");
#endif
#endif
}

void maintainNetworkTime() {
  const bool wifiConnected = WiFi.status() == WL_CONNECTED;
  // The radar task uses a PSRAM stack and must not write NVS itself.
  static bool radarIdentityReady = false;
  static unsigned long radarIdentityAttemptAt = 0;
  if (wifiConnected && !radarIdentityReady &&
      (radarIdentityAttemptAt == 0 ||
       millis() - radarIdentityAttemptAt >= 60000UL)) {
    radarIdentityAttemptAt = millis();
    radarIdentityReady = prepareRadarClientIdentity();
    if (radarIdentityReady) {
      LCD_Resync();
      displayResyncAt = millis() + 2000;
    }
  }
  if (!wifiConnected) {
    if (!displayedWifiIp.isEmpty()) {
      displayedWifiIp = "";
      clockDashboardSetWifiAddress("");
    }
    if (wifiWasConnected) clockDashboardSetWifiConnected(false);
    wifiWasConnected = false;
  }

  const String wifiIp = wifiConnected ? WiFi.localIP().toString() : String();
  if (wifiIp != displayedWifiIp) {
    displayedWifiIp = wifiIp;
    clockDashboardSetWifiAddress(displayedWifiIp.c_str());
  }

  if (wifiConnected && !wifiWasConnected) {
    wifiWasConnected = true;
    clockDashboardSetWifiConnected(true);
    displayResyncAt = millis() + 2000;
#if !FIRMWARE_RELEASE
    Serial.println("Wi-Fi pripojena, cekam na NTP");
#endif
    if (!mdnsStarted) {
      mdnsStarted = MDNS.begin("waveshare-hodiny");
      if (mdnsStarted) {
        MDNS.addService("http", "tcp", 80);
#if !FIRMWARE_RELEASE
        Serial.println("Nastaveni: http://waveshare-hodiny.local/");
#endif
      }
    }
  }

  time_t now;
  time(&now);
  if (now < VALID_TIME_THRESHOLD) return;
  if (!timeWasSynchronized) {
    timeWasSynchronized = true;
    if (homeAssistantTaskHandle != nullptr) {
      xTaskNotifyGive(homeAssistantTaskHandle);
    }
    const ClockConfig config = runtimeConfigSnapshot();
    const bool radarAvailable = clockConfigRadarAvailable(config);
    chmiRadarServiceSetActive(
        radarAvailable && clockDashboardRadarVisible(),
        radarAvailable && config.automaticRadarRotation && config.radarDisplaySeconds > 0,
        config);
#if !FIRMWARE_RELEASE
    Serial.println("NTP synchronizovano");
#endif
  }

  time_t displayedNow = now;
#if !FIRMWARE_RELEASE
  displayedNow += displayTimeOffsetSeconds;
#endif
  struct tm localTime;
  clockLocaltime(&displayedNow, &localTime);
  if (localTime.tm_sec == lastDisplayedSecond) return;
  lastDisplayedSecond = localTime.tm_sec;
  retroLcdSetTime(localTime);

  const ClockConfig config = runtimeConfigSnapshot();
  char timeText[6];
  snprintf(timeText, sizeof(timeText), config.showLeadingHourZero ? "%02d:%02d"
                                                                  : "%d:%02d",
           clockDisplayHour(localTime.tm_hour, activeAppearance.use12HourFormat), localTime.tm_min);
  clockDashboardSetTime(timeText, activeAppearance.use12HourFormat ? clockTimePeriod(localTime.tm_hour) : "");
  clockDashboardSetSecond(static_cast<uint8_t>(localTime.tm_sec));

  char dateText[64];
  const bool english = config.language == CLOCK_LANGUAGE_ENGLISH;
  const char *const *weekdays = english ? ENGLISH_WEEKDAYS : CZECH_WEEKDAYS;
  const char *const *months = english ? ENGLISH_MONTHS : CZECH_MONTHS;
  const uint8_t displayedDateFormat =
      activeAppearance.style == CLOCK_STYLE_ANALOG
          ? activeAppearance.analogDateFormat
          : config.dateFormat;
  switch (displayedDateFormat) {
    case CLOCK_DATE_FORMAT_HIDDEN:
      dateText[0] = '\0';
      break;
    case CLOCK_DATE_FORMAT_NUMERIC:
      if (english) {
        snprintf(dateText, sizeof(dateText), "%04d-%02d-%02d",
                 localTime.tm_year + 1900, localTime.tm_mon + 1,
                 localTime.tm_mday);
      } else {
        snprintf(dateText, sizeof(dateText), "%02d.%02d.%04d",
                 localTime.tm_mday, localTime.tm_mon + 1,
                 localTime.tm_year + 1900);
      }
      break;
    case CLOCK_DATE_FORMAT_DAY_MONTH:
      snprintf(dateText, sizeof(dateText), "%02d.%02d.",
               localTime.tm_mday, localTime.tm_mon + 1);
      break;
    case CLOCK_DATE_FORMAT_DAY_MONTH_YEAR:
      if (english)
        snprintf(dateText, sizeof(dateText), "%s %d, %d",
                 months[localTime.tm_mon], localTime.tm_mday,
                 localTime.tm_year + 1900);
      else
        snprintf(dateText, sizeof(dateText), "%d. %s %d", localTime.tm_mday,
                 months[localTime.tm_mon], localTime.tm_year + 1900);
      break;
    case CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH_YEAR:
      if (english)
        snprintf(dateText, sizeof(dateText), "%s, %s %d, %d",
                 weekdays[localTime.tm_wday], months[localTime.tm_mon],
                 localTime.tm_mday, localTime.tm_year + 1900);
      else
        snprintf(dateText, sizeof(dateText), "%s, %d. %s %d",
                 weekdays[localTime.tm_wday], localTime.tm_mday,
                 months[localTime.tm_mon], localTime.tm_year + 1900);
      break;
    case CLOCK_DATE_FORMAT_WEEKDAY_DAY_MONTH:
    default:
      if (english)
        snprintf(dateText, sizeof(dateText), "%s, %s %d",
                 weekdays[localTime.tm_wday], months[localTime.tm_mon],
                 localTime.tm_mday);
      else
        snprintf(dateText, sizeof(dateText), "%s, %d. %s",
                 weekdays[localTime.tm_wday], localTime.tm_mday,
                 months[localTime.tm_mon]);
      break;
  }
  clockDashboardSetDate(dateText);
}

void handleFirmwareUpdateLifecycle(bool updating) {
  weatherAnimationServiceSetFirmwareUpdateActive(updating);
  if (homeAssistantTaskHandle != nullptr) {
    if (updating) {
      vTaskSuspend(homeAssistantTaskHandle);
    } else {
      vTaskResume(homeAssistantTaskHandle);
    }
  }
  firmwareUpdateDisplayRequested = updating;
  if (updating) {
    displayResyncAt = 0;
    firmwareUpdateDisplayPresented = false;
    const unsigned long deadline = millis() + 1000;
    while (!firmwareUpdateDisplayPresented &&
           static_cast<long>(deadline - millis()) > 0) {
      delay(5);
    }
    firmwareUpdateBlackPresented = false;
    firmwareUpdateCountdownStartedAt = millis();
    firmwareUpdateCountdownStarted = true;
    const unsigned long blackDeadline = millis() + 7000;
    while (!firmwareUpdateBlackPresented &&
           static_cast<long>(blackDeadline - millis()) > 0) {
      delay(5);
    }
    // Necháme několik obnovovacích cyklů naplnit framebuffer i RGB bounce
    // buffery čistou černou ještě před prvním zápisem OTA do flash.
    delay(500);
    chmiRadarServicePrepareForFirmwareUpdate();
  } else {
    chmiRadarServiceBegin();
    firmwareUpdateCountdownStarted = false;
    firmwareUpdateBlackRequested = false;
    displayResyncAt = millis() + 500;
  }
}

void applyFirmwareUpdateDisplayRequest() {
  const bool requested = firmwareUpdateDisplayRequested;
  if (firmwareUpdateDisplayActive == requested) return;
  firmwareUpdateDisplayActive = requested;
  clockDashboardSetFirmwareUpdateActive(requested);
  if (!requested) clockDashboardSetFirmwareUpdateBlack(false);
}

void maintainAutomaticFirmwareUpdate() {
  if (!IS_RELEASE_FIRMWARE || !timeWasSynchronized ||
      WiFi.status() != WL_CONNECTED) {
    return;
  }
  const ClockConfig config = runtimeConfigSnapshot();
  if (!config.automaticFirmwareUpdate || config.timeZone[0] == '\0') return;
  time_t now;
  time(&now);
  struct tm localTime;
  clockLocaltime(&now, &localTime);
  if (localTime.tm_hour * 60 + localTime.tm_min < config.firmwareUpdateMinuteOfDay) {
    return;
  }
  const int dateKey = (localTime.tm_year + 1900) * 1000 + localTime.tm_yday;
  if (dateKey == lastAutomaticFirmwareCheckDate) return;
  if (firmwareUpdateServiceRequestCheck(true)) {
    lastAutomaticFirmwareCheckDate = dateKey;
  }
}

void maintainFirmwareDisplayStatus() {
  const unsigned long now = millis();
  if (firmwareDisplayInitialized &&
      now - lastFirmwareDisplayRefreshAt < 250) {
    return;
  }
  lastFirmwareDisplayRefreshAt = now;
  const FirmwareUpdateSnapshot snapshot = firmwareUpdateServiceSnapshot();
  if (firmwareDisplayInitialized &&
      strcmp(displayedFirmwareVersion, snapshot.currentVersion) == 0 &&
      displayedFirmwareUpdateAvailable == snapshot.updateAvailable) {
    return;
  }
  strlcpy(displayedFirmwareVersion, snapshot.currentVersion,
          sizeof(displayedFirmwareVersion));
  displayedFirmwareUpdateAvailable = snapshot.updateAvailable;
  firmwareDisplayInitialized = true;
  clockDashboardSetFirmwareVersion(displayedFirmwareVersion,
                                   displayedFirmwareUpdateAvailable);
}

bool extractJsonStringField(const String &payload, const char *key,
                            String &value) {
  const String quotedKey = String('"') + key + '"';
  const int keyPosition = payload.indexOf(quotedKey);
  if (keyPosition < 0) return false;
  const int colonPosition = payload.indexOf(':', keyPosition + quotedKey.length());
  const int openingQuote = payload.indexOf('"', colonPosition + 1);
  if (colonPosition < 0 || openingQuote < 0) return false;
  value = "";
  bool escaped = false;
  for (int index = openingQuote + 1; index < payload.length(); ++index) {
    const char character = payload[index];
    if (escaped) {
      value += character;
      escaped = false;
    } else if (character == '\\') {
      escaped = true;
    } else if (character == '"') {
      return true;
    } else {
      value += character;
    }
  }
  return false;
}

bool extractJsonNumberField(const String &payload, const char *key,
                            double &value) {
  const String quotedKey = String('"') + key + '"';
  int searchFrom = 0;
  while (true) {
    const int keyPosition = payload.indexOf(quotedKey, searchFrom);
    if (keyPosition < 0) return false;
    const int colonPosition =
        payload.indexOf(':', keyPosition + quotedKey.length());
    if (colonPosition < 0) return false;
    const char *start = payload.c_str() + colonPosition + 1;
    while (*start == ' ' || *start == '\t' || *start == '\r' ||
           *start == '\n' || *start == '[')
      ++start;
    char *end = nullptr;
    value = strtod(start, &end);
    if (end != start && std::isfinite(value)) return true;
    searchFrom = keyPosition + quotedKey.length();
  }
}

bool stateAsFloat(const String &state, float &value);
int weatherCodeForState(const String &state);

int openMeteoWeatherCode(int wmoCode) {
  if (wmoCode == 0) return 800;
  if (wmoCode == 1 || wmoCode == 2) return 801;
  if (wmoCode == 3) return 804;
  if (wmoCode == 45 || wmoCode == 48) return 741;
  if (wmoCode == 51 || wmoCode == 53 || wmoCode == 55) return 300;
  if (wmoCode == 56 || wmoCode == 57) return 511;
  if (wmoCode == 61 || wmoCode == 63 || wmoCode == 80 || wmoCode == 81)
    return 500;
  if (wmoCode == 65 || wmoCode == 82) return 502;
  if (wmoCode == 66 || wmoCode == 67) return 511;
  if (wmoCode == 71 || wmoCode == 73 || wmoCode == 77 || wmoCode == 85)
    return 600;
  if (wmoCode == 75 || wmoCode == 86) return 602;
  if (wmoCode == 95) return 200;
  if (wmoCode == 96 || wmoCode == 99) return 202;
  return -1;
}

bool fetchOpenMeteo(const ClockConfig &config, ClockValues &values) {
  networkDiagnosticsBegin(NetworkDiagnosticKind::OpenMeteoRuntime);
  NetworkOperationGuard networkGuard(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
  if (!networkGuard) {
    networkDiagnosticsEnd(NetworkDiagnosticKind::OpenMeteoRuntime, false,
                          HTTPC_ERROR_CONNECTION_REFUSED);
    return false;
  }
  String url = F("https://api.open-meteo.com/v1/forecast?latitude=");
  url += String(config.openMeteoLatitude, 5);
  url += F("&longitude=");
  url += String(config.openMeteoLongitude, 5);
  url += F("&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,precipitation,rain,showers,snowfall,weather_code,cloud_cover,pressure_msl,surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m,uv_index&daily=sunrise,sunset&temperature_unit=celsius&wind_speed_unit=kmh&precipitation_unit=mm&timeformat=unixtime&timezone=auto&forecast_days=1");
  WiFiClientSecure client;
  client.setCACert(FIRMWARE_RELEASE_ROOT_CA);
  HTTPClient http;
  http.setConnectTimeout(HOME_ASSISTANT_CONNECT_TIMEOUT_MS);
  http.setTimeout(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
  int status = HTTPC_ERROR_CONNECTION_REFUSED;
  String payload;
  if (http.begin(client, url)) {
    status = http.GET();
    if (status == HTTP_CODE_OK) payload = http.getString();
    http.end();
  }
  if (status != HTTP_CODE_OK) {
    networkDiagnosticsEnd(NetworkDiagnosticKind::OpenMeteoRuntime, false,
                          status);
    return false;
  }
  double number = 0;
  values.weatherTemperatureC = extractJsonNumberField(payload, "temperature_2m", number) ? static_cast<float>(number) : NAN;
  bool ok = extractJsonNumberField(payload, "weather_code", number);
  if (ok) values.weatherCode = openMeteoWeatherCode(lround(number));
  if (extractJsonNumberField(payload, "is_day", number)) {
    values.weatherIsDay = number >= 0.5;
    values.sunStateAvailable = true;
  }
  if (extractJsonNumberField(payload, "sunrise", number))
    values.nextSunriseTimestamp = static_cast<uint64_t>(number);
  if (extractJsonNumberField(payload, "sunset", number))
    values.nextSunsetTimestamp = static_cast<uint64_t>(number);
  if (values.nextSunriseTimestamp > 0 && values.nextSunsetTimestamp > 0) {
    const time_t now = time(nullptr);
    if (now >= VALID_TIME_THRESHOLD) {
      const time_t dayStarts =
          static_cast<time_t>(values.nextSunriseTimestamp) +
          config.sunriseOffsetMinutes * 60;
      const time_t dayEnds = static_cast<time_t>(values.nextSunsetTimestamp) +
                             config.sunsetOffsetMinutes * 60;
      values.weatherIsDay = now >= dayStarts && now < dayEnds;
      values.sunStateAvailable = true;
    }
  }
  for (size_t index = 0; index < CLOCK_METRIC_COUNT; ++index) {
    if (config.tmepSlots[index].enabled) continue;
    const char *field = config.openMeteoSlots[index].value;
    const bool available = extractJsonNumberField(payload, field, number);
    const auto &unit = openMeteoMetricUnit(field);
    auto &reading = values.metrics[index];
    reading = {available ? static_cast<float>(number) : NAN, unit.quantity};
    clockConfigCopy(reading.sourceUnit, sizeof(reading.sourceUnit), unit.symbol);
    ok = ok && available;
  }
  values.homeAssistantOnline = false;
  networkDiagnosticsSetDetail(NetworkDiagnosticKind::OpenMeteoRuntime,
                              ok ? F("Aktuální data načtena")
                                 : F("Odpověď neobsahuje všechny hodnoty"));
  networkDiagnosticsEnd(NetworkDiagnosticKind::OpenMeteoRuntime, ok, status);
  return ok;
}

bool tmepSlotsEnabled(const ClockConfig &config) {
  for (const ClockTmepSlotConfig &slot : config.tmepSlots) {
    if (slot.enabled) return true;
  }
  return false;
}

struct TmepValuesContext {
  const ClockConfig &config;
  ClockValues &values;
  bool complete = true;
};

void applyTmepValues(const TmepCatalog &catalog, void *rawContext) {
  TmepValuesContext &context =
      *static_cast<TmepValuesContext *>(rawContext);
  for (size_t index = 0; index < CLOCK_METRIC_COUNT; ++index) {
    const ClockTmepSlotConfig &slot = context.config.tmepSlots[index];
    if (!slot.enabled) continue;
    const TmepSensor *sensor = tmepFindSensor(catalog, slot.sensorId);
    const TmepValue *value =
        sensor == nullptr ? nullptr : tmepFindValue(*sensor, slot.field);
    const bool available = value != nullptr && value->available;
    const char *unit = value != nullptr && value->unit[0] ? value->unit : slot.unit;
    auto &reading = context.values.metrics[index];
    reading = {available ? value->value : NAN, automaticWeatherQuantity(unit)};
    clockConfigCopy(reading.sourceUnit, sizeof(reading.sourceUnit), unit);
    context.complete = context.complete && available;
  }
}

bool fetchTmepValues(const ClockConfig &config, ClockValues &values) {
  TmepValuesContext context{config, values};
  int status = HTTPC_ERROR_CONNECTION_REFUSED;
  String error;
  if (!tmepFetchCatalog(config.tmepExportId, config.tmepExportKey,
                        applyTmepValues, &context,
                        NetworkDiagnosticKind::TmepRuntime, status, error)) {
    return false;
  }

  if (!context.complete) {
    networkDiagnosticsSetDetail(
        NetworkDiagnosticKind::TmepRuntime,
        F("Export neobsahuje všechny vybrané hodnoty."));
  }
  return context.complete;
}

bool applyDayNightLightState(const String &state, ClockValues &values) {
  if (state != "on" && state != "off") return false;
  values.dayNightLightOn = state == "on";
  values.dayNightLightStateAvailable = true;
  return true;
}

bool shouldRetryHomeAssistantRequest(int status) {
  return status <= 0 || status == 408 || status == 429 ||
         status >= 500;
}

bool requestHomeAssistantState(NetworkClient &client,
                               const ClockConfig &config,
                               const char *entityId, String &payload,
                               int &lastStatus) {
  if (entityId[0] == '\0') return false;
  NetworkOperationGuard networkGuard(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
  if (!networkGuard) {
    lastStatus = HTTPC_ERROR_CONNECTION_REFUSED;
    return false;
  }
  const String url = String(config.homeAssistantUrl) + "/api/states/" + entityId;
  for (uint8_t attempt = 0; attempt < HOME_ASSISTANT_REQUEST_ATTEMPTS;
       ++attempt) {
    HTTPClient http;
    http.setConnectTimeout(HOME_ASSISTANT_CONNECT_TIMEOUT_MS);
    http.setTimeout(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
    http.setReuse(true);
    if (!http.begin(client, url)) {
      lastStatus = HTTPC_ERROR_CONNECTION_REFUSED;
    } else {
      http.addHeader("Authorization",
                     String("Bearer ") + config.homeAssistantToken);
      http.addHeader("Accept", "application/json");
      lastStatus = http.GET();
      if (lastStatus == HTTP_CODE_OK) payload = http.getString();
      http.end();
      if (lastStatus == HTTP_CODE_OK) return true;
    }
    if (!shouldRetryHomeAssistantRequest(lastStatus) ||
        attempt + 1 >= HOME_ASSISTANT_REQUEST_ATTEMPTS) {
      break;
    }
    delay(HOME_ASSISTANT_REQUEST_RETRY_DELAY_MS);
  }
  return false;
}

bool parseIso8601Timestamp(const String &value, time_t &timestamp) {
  if (value.length() < 19) return false;
  int year = 0;
  int month = 0;
  int day = 0;
  int hour = 0;
  int minute = 0;
  int second = 0;
  if (sscanf(value.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d", &year, &month, &day,
             &hour, &minute, &second) != 6) {
    return false;
  }
  const char *end = value.c_str() + 19;
  while ((*end >= '0' && *end <= '9') || *end == '.') ++end;
  long offsetSeconds = 0;
  if (*end == '+' || *end == '-') {
    const int direction = *end == '+' ? 1 : -1;
    int hours = 0;
    int minutes = 0;
    if (sscanf(end + 1, "%2d:%2d", &hours, &minutes) != 2) return false;
    offsetSeconds = direction * (hours * 3600L + minutes * 60L);
  } else if (*end != 'Z' && *end != '\0') {
    return false;
  }
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
  const unsigned dayOfYear =
      (153U * static_cast<unsigned>(month + (month > 2 ? -3 : 9)) + 2U) /
          5U +
      static_cast<unsigned>(day - 1);
  const unsigned dayOfEra =
      yearOfEra * 365U + yearOfEra / 4U - yearOfEra / 100U + dayOfYear;
  const int64_t daysSinceEpoch =
      static_cast<int64_t>(era) * 146097 + dayOfEra - 719468;
  timestamp = static_cast<time_t>(daysSinceEpoch * 86400 + hour * 3600 +
                                  minute * 60 + second - offsetSeconds);
  return timestamp > 0;
}

bool previousLocalDayTimestamp(time_t nextTimestamp,
                               time_t &previousTimestamp) {
  return clockPreviousLocalDay(nextTimestamp, previousTimestamp);
}

bool applySunState(const ClockConfig &config, const String &payload,
                   const String &state, ClockValues &values) {
  values.sunStateAvailable = false;
  if (state != "above_horizon" && state != "below_horizon") return false;
  String sunriseText;
  String sunsetText;
  time_t sunrise = 0;
  time_t sunset = 0;
  if (extractJsonStringField(payload, "next_rising", sunriseText) &&
      parseIso8601Timestamp(sunriseText, sunrise)) {
    values.nextSunriseTimestamp = static_cast<uint64_t>(sunrise);
  }
  if (extractJsonStringField(payload, "next_setting", sunsetText) &&
      parseIso8601Timestamp(sunsetText, sunset)) {
    values.nextSunsetTimestamp = static_cast<uint64_t>(sunset);
  }
  const bool horizonIsDay = state == "above_horizon";
  String lastChangedText;
  time_t lastChanged = 0;
  time_t expectedCompletedTransition = 0;
  const time_t nextSameTransition = horizonIsDay ? sunrise : sunset;
  const time_t nextUpcomingTransition = horizonIsDay ? sunset : sunrise;
  const time_t now = time(nullptr);
  const bool lastChangedAvailable =
      extractJsonStringField(payload, "last_changed", lastChangedText) &&
      parseIso8601Timestamp(lastChangedText, lastChanged);
  const bool expectedCompletedTransitionAvailable = previousLocalDayTimestamp(
      nextSameTransition, expectedCompletedTransition);
  int64_t completedTransition = 0;
  const bool completedTransitionAvailable =
      clockSelectCompletedTransitionTimestamp(
          lastChangedAvailable, static_cast<int64_t>(lastChanged),
          expectedCompletedTransitionAvailable,
          static_cast<int64_t>(expectedCompletedTransition),
          completedTransition);
  const bool nextTransitionAvailable = nextUpcomingTransition > 0;
  const ClockSunDecision decision = clockEvaluateSunDecision(
      horizonIsDay, config.sunriseOffsetMinutes, config.sunsetOffsetMinutes,
      static_cast<int64_t>(now), completedTransitionAvailable,
      completedTransition, nextTransitionAvailable,
      static_cast<int64_t>(nextUpcomingTransition));
  if (decision == ClockSunDecision::Unavailable) return false;
  values.weatherIsDay = decision == ClockSunDecision::Day;
  values.sunStateAvailable = true;
  return true;
}

bool fetchHomeAssistantStates(NetworkClient &client, const ClockConfig &config,
                              ClockValues &values) {
  networkDiagnosticsBegin(NetworkDiagnosticKind::HomeAssistantRuntime);
  constexpr size_t firstMetric = 1;
  constexpr size_t sun = firstMetric + CLOCK_METRIC_COUNT;
  constexpr size_t dayNightLight = sun + 1;
  const char *entityIds[] = {
      config.weatherEntityId,
      config.leftSide.temperatureEntityId,
      config.rightSide.temperatureEntityId,
      config.metricA.entityId,
      config.metricB.entityId,
      config.sunEntityId,
      config.dayNightLightEntityId,
      config.forecastTemperatureEntityId,
  };
  values.sunStateAvailable = false;
  values.dayNightLightStateAvailable = false;
  uint8_t configuredCount = 0;
  uint8_t successfulCount = 0;
  int lastStatus = 0;
  values.forecastWeather = ForecastHour{};
  values.forecastTemperatureOverrideC = NAN;
  for (size_t index = 0; index < sizeof(entityIds) / sizeof(entityIds[0]); ++index) {
    if (entityIds[index][0] == '\0') continue;
    ++configuredCount;
    String payload;
    if (!requestHomeAssistantState(client, config, entityIds[index], payload,
                                   lastStatus)) {
      continue;
    }
    String state;
    if (!extractJsonStringField(payload, "state", state)) continue;
    bool applied = false;
    if (index == 0) {
      values.weatherCode = weatherCodeForState(state);
      values.weatherTemperatureC = forecastEntityTemperature(payload.c_str(), false);
      values.forecastWeather.temperature = values.weatherTemperatureC;
      values.forecastWeather.weatherCode = values.weatherCode;
      values.forecastWeather.valid = values.weatherCode >= 0;
      applied = true;
    } else if (index < sun) {
      const size_t slot = index - firstMetric;
      ClockMetricReading reading;
      reading.quantity = readHomeAssistantMetricLabels(
          payload.c_str(), reading.entityName, sizeof(reading.entityName),
          reading.sourceUnit, sizeof(reading.sourceUnit));
      if (stateAsFloat(state, reading.value)) {
        values.metrics[slot] = reading;
        applied = true;
      } else {
        ClockMetricReading &cached = values.metrics[slot];
        if (reading.entityName[0])
          clockConfigCopy(cached.entityName, sizeof(cached.entityName), reading.entityName);
        if (reading.sourceUnit[0]) {
          if (strcmp(reading.sourceUnit, cached.sourceUnit) != 0) cached.value = NAN;
          cached.quantity = reading.quantity;
          clockConfigCopy(cached.sourceUnit, sizeof(cached.sourceUnit), reading.sourceUnit);
        }
      }
    } else if (index == sun) {
      applied = applySunState(config, payload, state, values);
    } else if (index == dayNightLight) {
      applied = applyDayNightLightState(state, values);
    } else {
      values.forecastTemperatureOverrideC = forecastEntityTemperature(payload.c_str(), true);
      applied = std::isfinite(values.forecastTemperatureOverrideC);
    }
    if (applied) ++successfulCount;
  }
  values.forecastWeather.isDay = values.weatherIsDay;
  const bool apiResponded = successfulCount > 0;
  String detail = String(successfulCount) + '/' + configuredCount +
                  F(" entit načteno");
  if (!apiResponded && lastStatus != 0) {
    detail += F(", poslední výsledek ");
    detail += lastStatus;
  }
  networkDiagnosticsSetDetail(NetworkDiagnosticKind::HomeAssistantRuntime,
                              detail);
  networkDiagnosticsEnd(NetworkDiagnosticKind::HomeAssistantRuntime,
                        apiResponded,
                        apiResponded ? HTTP_CODE_OK : lastStatus);
  return apiResponded;
}

bool fetchHomeAssistantStates(const ClockConfig &config, ClockValues &values) {
  if (config.homeAssistantUrl[0] == '\0' ||
      config.homeAssistantToken[0] == '\0') {
    return false;
  }
  if (String(config.homeAssistantUrl).startsWith("https://")) {
    WiFiClientSecure client;
    client.setInsecure();
    return fetchHomeAssistantStates(client, config, values);
  }
  WiFiClient client;
  return fetchHomeAssistantStates(client, config, values);
}

bool fetchDayNightStates(NetworkClient &client, const ClockConfig &config,
                         ClockValues &values) {
  values.sunStateAvailable = false;
  values.dayNightLightStateAvailable = false;
  bool sunUpdated = false;
  bool lightUpdated = false;
  String payload;
  int status = 0;
  if (requestHomeAssistantState(client, config, config.sunEntityId, payload,
                                status)) {
    String state;
    if (extractJsonStringField(payload, "state", state)) {
      sunUpdated = applySunState(config, payload, state, values);
    }
  }
  payload = "";
  if (requestHomeAssistantState(client, config,
                                config.dayNightLightEntityId, payload,
                                status)) {
    String state;
    if (extractJsonStringField(payload, "state", state)) {
      lightUpdated = applyDayNightLightState(state, values);
    }
  }
  return sunUpdated || lightUpdated;
}

bool fetchDayNightStates(const ClockConfig &config, ClockValues &values) {
  if (config.homeAssistantUrl[0] == '\0' ||
      config.homeAssistantToken[0] == '\0') {
    return false;
  }
  if (String(config.homeAssistantUrl).startsWith("https://")) {
    WiFiClientSecure client;
    client.setInsecure();
    return fetchDayNightStates(client, config, values);
  }
  WiFiClient client;
  return fetchDayNightStates(client, config, values);
}


bool stateAsFloat(const String &state, float &value) {
  char *end = nullptr;
  value = strtof(state.c_str(), &end);
  return end != state.c_str() && *end == '\0' && std::isfinite(value);
}

void publishHomeAssistantValues(const ClockValues &values) {
  portENTER_CRITICAL(&homeAssistantValuesMux);
  pendingHomeAssistantValues = values;
  homeAssistantUpdatePending = true;
  portEXIT_CRITICAL(&homeAssistantValuesMux);
}

int weatherCodeForState(const String &state) {
  char *end = nullptr;
  const long numericCode = strtol(state.c_str(), &end, 10);
  if (end != state.c_str() && *end == '\0') return numericCode;
  if (state == "sunny" || state == "clear-night") return 800;
  if (state == "partlycloudy") return 801;
  if (state == "cloudy") return 804;
  if (state == "fog") return 741;
  if (state == "rainy") return 500;
  if (state == "pouring") return 502;
  if (state == "lightning") return 200;
  if (state == "lightning-rainy") return 202;
  if (state == "exceptional") return 200;
  if (state == "snowy") return 600;
  if (state == "snowy-rainy") return 616;
  if (state == "hail") return 511;
  if (state == "windy" || state == "windy-variant") return 771;
  return -1;
}

// Resolve legacy locations even when Home Assistant supplies the weather.
// Network work stays in the worker; only loopTask persists/applies a result.
portMUX_TYPE resolvedTimezoneMux = portMUX_INITIALIZER_UNLOCKED;
char resolvedTimezone[CLOCK_TIMEZONE_LENGTH] = "";
float resolvedTimezoneLatitude = 0;
float resolvedTimezoneLongitude = 0;
bool resolvedTimezonePending = false;

bool resolveLocationTimezone(const ClockConfig &config) {
  NetworkOperationGuard networkGuard(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
  if (!networkGuard) return false;
  String url = F("https://api.open-meteo.com/v1/forecast?latitude=");
  url += String(config.openMeteoLatitude, 5);
  url += F("&longitude=");
  url += String(config.openMeteoLongitude, 5);
  url += F("&timezone=auto&forecast_days=1");
  WiFiClientSecure client;
  client.setCACert(FIRMWARE_RELEASE_ROOT_CA);
  HTTPClient http;
  http.setConnectTimeout(HOME_ASSISTANT_CONNECT_TIMEOUT_MS);
  http.setTimeout(HOME_ASSISTANT_RESPONSE_TIMEOUT_MS);
  if (!http.begin(client, url)) return false;
  const int status = http.GET();
  String payload;
  if (status == HTTP_CODE_OK) payload = http.getString();
  http.end();
  String name;
  if (status != HTTP_CODE_OK ||
      !extractJsonStringField(payload, "timezone", name) ||
      !clockTimezoneSupported(name.c_str())) return false;
  portENTER_CRITICAL(&resolvedTimezoneMux);
  clockConfigCopy(resolvedTimezone, sizeof(resolvedTimezone), name);
  resolvedTimezoneLatitude = config.openMeteoLatitude;
  resolvedTimezoneLongitude = config.openMeteoLongitude;
  resolvedTimezonePending = true;
  portEXIT_CRITICAL(&resolvedTimezoneMux);
  return true;
}

void applyResolvedTimezone() {
  portENTER_CRITICAL(&resolvedTimezoneMux);
  const bool hasPending = resolvedTimezonePending;
  portEXIT_CRITICAL(&resolvedTimezoneMux);
  if (!hasPending) return;
  static ConfigPsramBuffer<ClockConfig> buffer;
  ClockConfig *storage = buffer.get();
  if (storage == nullptr) return;
  ClockConfig &config = *storage;
  char name[CLOCK_TIMEZONE_LENGTH];
  float latitude, longitude;
  portENTER_CRITICAL(&resolvedTimezoneMux);
  const bool pending = resolvedTimezonePending;
  if (pending) {
    memcpy(name, resolvedTimezone, sizeof(name));
    latitude = resolvedTimezoneLatitude;
    longitude = resolvedTimezoneLongitude;
    resolvedTimezonePending = false;
  }
  portEXIT_CRITICAL(&resolvedTimezoneMux);
  if (!pending) return;
  loadRuntimeConfigForWeb(config);
  // Discard stale replies after the user selects another city or imports settings.
  if (config.timeZone[0] != '\0' ||
      config.openMeteoLatitude != latitude ||
      config.openMeteoLongitude != longitude) return;
  clockConfigCopy(config.timeZone, sizeof(config.timeZone), name);
  saveRuntimeConfig(config, false);
}

void homeAssistantTask(void *) {
  ClockValues lastAvailableValues;
  unsigned long nextOpenMeteoRefreshAt = 0;
  unsigned long nextTmepRefreshAt = 0;
  bool tmepCatalogPrimed = false;
  unsigned long nextTimezoneResolveAt = 0;
  float timezoneLatitude = 1000, timezoneLongitude = 1000;
  for (;;) {
    uint32_t metricRevision;
    const ClockConfig config = runtimeConfigSnapshot(&metricRevision);
    hourlyForecastRefresh(config);
    ClockValues values = lastAvailableValues;
    if (WiFi.status() != WL_CONNECTED) {
      nextOpenMeteoRefreshAt = 0;
      nextTmepRefreshAt = 0;
      tmepCatalogPrimed = false;
      publishHomeAssistantValues(ClockValues{});
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(HOME_ASSISTANT_RETRY_MS));
      continue;
    }

    if (config.openMeteoLatitude != timezoneLatitude ||
        config.openMeteoLongitude != timezoneLongitude) {
      timezoneLatitude = config.openMeteoLatitude;
      timezoneLongitude = config.openMeteoLongitude;
      nextTimezoneResolveAt = 0;
    }
    if (config.timeZone[0] == '\0' &&
        (nextTimezoneResolveAt == 0 ||
         static_cast<long>(millis() - nextTimezoneResolveAt) >= 0)) {
      resolveLocationTimezone(config);
      nextTimezoneResolveAt = millis() + 60000;
    }

    if (config.dataSource == CLOCK_DATA_SOURCE_OPEN_METEO) {
      if (values.homeAssistantMetricRevision != 0) {
        for (auto &metric : values.metrics) metric = {};
        values.homeAssistantMetricRevision = 0;
      }
      const auto deadlineReached = [](unsigned long now,
                                      unsigned long deadline) {
        return deadline == 0 || static_cast<long>(now - deadline) >= 0;
      };
      unsigned long now = millis();
      bool valuesUpdated = false;
      if (deadlineReached(now, nextOpenMeteoRefreshAt)) {
        const bool responded = fetchOpenMeteo(config, values);
        nextOpenMeteoRefreshAt =
            millis() +
            (responded ? OPEN_METEO_REFRESH_MS : EXTERNAL_DATA_RETRY_MS);
        valuesUpdated = true;
      }

      const bool tmepEnabled = tmepSlotsEnabled(config);
      const bool tmepConfigured = config.tmepExportId[0] != '\0' &&
                                  config.tmepExportKey[0] != '\0';
      now = millis();
      const bool tmepRefreshDue =
          tmepConfigured && deadlineReached(now, nextTmepRefreshAt) &&
          (tmepEnabled || !tmepCatalogPrimed);
      if (tmepRefreshDue) {
        const bool responded = fetchTmepValues(config, values);
        tmepCatalogPrimed = responded;
        nextTmepRefreshAt =
            millis() + (responded ? TMEP_REFRESH_MS : EXTERNAL_DATA_RETRY_MS);
        valuesUpdated = valuesUpdated || tmepEnabled;
      } else if (!tmepConfigured) {
        nextTmepRefreshAt = 0;
        tmepCatalogPrimed = false;
      }

      if (valuesUpdated) {
        lastAvailableValues = values;
        publishHomeAssistantValues(values);
      }

      now = millis();
      unsigned long waitMs =
          deadlineReached(now, nextOpenMeteoRefreshAt)
              ? 0
              : nextOpenMeteoRefreshAt - now;
      if (tmepConfigured && (tmepEnabled || !tmepCatalogPrimed)) {
        const unsigned long tmepWaitMs =
            deadlineReached(now, nextTmepRefreshAt)
                ? 0
                : nextTmepRefreshAt - now;
        if (tmepWaitMs < waitMs) waitMs = tmepWaitMs;
      }
      if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs)) > 0) {
        nextOpenMeteoRefreshAt = 0;
        nextTmepRefreshAt = 0;
        tmepCatalogPrimed = false;
      }
      continue;
    }

    nextOpenMeteoRefreshAt = 0;
    nextTmepRefreshAt = 0;
    tmepCatalogPrimed = false;

    if (config.homeAssistantUrl[0] == '\0' ||
        config.homeAssistantToken[0] == '\0') {
      publishHomeAssistantValues(ClockValues{});
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(HOME_ASSISTANT_RETRY_MS));
      continue;
    }

    if (values.homeAssistantMetricRevision != metricRevision) {
      for (auto &metric : values.metrics) metric = {};
      values.homeAssistantMetricRevision = metricRevision;
    }
    const bool apiResponded = fetchHomeAssistantStates(config, values);
    values.homeAssistantOnline = apiResponded;
    if (apiResponded) {
      lastAvailableValues = values;
    }
    publishHomeAssistantValues(values);
    if (!apiResponded) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(HOME_ASSISTANT_RETRY_MS));
      continue;
    }

    const unsigned long fullRefreshAt = millis() + HOME_ASSISTANT_REFRESH_MS;
    while (static_cast<long>(millis() - fullRefreshAt) < 0) {
      const unsigned long remaining = fullRefreshAt - millis();
      if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(remaining)) == 0) break;
      if (!consumeDayNightLightRefreshRequest()) break;

      static ConfigPsramBuffer<ClockConfig> lightConfigStorage;
      ClockConfig *storage = lightConfigStorage.get();
      if (storage == nullptr) break;
      ClockConfig &lightConfig = *storage;
      static ClockValues lightValues;
      lightConfig = runtimeConfigSnapshot();
      lightValues = lastAvailableValues;
      fetchDayNightStates(lightConfig, lightValues);
      lastAvailableValues.weatherIsDay = lightValues.weatherIsDay;
      lastAvailableValues.sunStateAvailable = lightValues.sunStateAvailable;
      lastAvailableValues.dayNightLightStateAvailable =
          lightValues.dayNightLightStateAvailable;
      lastAvailableValues.dayNightLightOn = lightValues.dayNightLightOn;
      publishHomeAssistantValues(lightValues);
    }
  }
}

void applyPendingHomeAssistantValues() {
  if (!homeAssistantUpdatePending) return;
  ClockValues values;
  portENTER_CRITICAL(&homeAssistantValuesMux);
  values = pendingHomeAssistantValues;
  homeAssistantUpdatePending = false;
  portEXIT_CRITICAL(&homeAssistantValuesMux);
  if (values.homeAssistantMetricRevision != 0 &&
      values.homeAssistantMetricRevision != homeAssistantMetricRevision) return;
#if !FIRMWARE_RELEASE
  if (forceNightTestActive) {
    values.weatherIsDay = false;
    values.sunStateAvailable = true;
  }
#endif
  sampleValues = values;
  clockDashboardUpdate(sampleValues);
}
}  // namespace

void setup() {
  Serial.setTxBufferSize(4096);
  Serial.begin(FIRMWARE_RELEASE ? 115200 : 921600);
  delay(300);
#if !FIRMWARE_RELEASE
  Serial.println("Waveshare Hodiny startuji");
#endif

  I2C_Init();
  Set_EXIOS(0x0C);
  TCA9554PWR_Init(0x70);
  buzzerServiceBegin();
  alarmServiceBegin(saveAlarmSettings);
  runtimeConfigMutex = xSemaphoreCreateMutex();
  // Případná migrace konfigurace zapisuje do flash. Proveďte ji dříve, než
  // spustíme RGB panel nad framebufferem v PSRAM, jinak může první start po
  // OTA rozhodit řádkovou synchronizaci displeje.
  if (!clockConfigBegin() || !clockConfigLoad(persistedConfig)) {
    clockConfigApplyDefaults(persistedConfig);
#if !FIRMWARE_RELEASE
    Serial.println("Konfiguracni pamet se nepodarilo nacist");
#endif
  }
  uint32_t legacyWeatherIconColor = persistedConfig.leftWeatherIconColor;
  if (persistedConfig.dataSource == CLOCK_DATA_SOURCE_OPEN_METEO) {
    legacyWeatherIconColor = persistedConfig.openMeteoSlots[0].color;
  } else if (strcmp(persistedConfig.leftSide.icon, "weather") != 0 &&
             strcmp(persistedConfig.rightSide.icon, "weather") == 0) {
    legacyWeatherIconColor = persistedConfig.rightWeatherIconColor;
  }
  clockAppearanceLoad(persistedAppearance, legacyWeatherIconColor,
                      persistedConfig.dateFormat, persistedConfig.dateColor);
  activeAppearance = persistedAppearance;
  clockPageAppearance = persistedAppearance;
  runtimeConfig = persistedConfig;
  applyDevelopmentDefaults(runtimeConfig);
#if !FIRMWARE_RELEASE
  networkCoordinatorBegin();
  tmepServiceBegin();
#endif
  LCD_Init();
  currentDisplayBrightness = runtimeConfig.dayBrightness;
  Set_Backlight(currentDisplayBrightness);
  displayDriverInit();
#if FIRMWARE_RELEASE
  improvSerialServiceInit(wifiProvisioningStart);
  wifiProvisioningBegin();
  wifiOnboardingRequireConnection();
  networkCoordinatorBegin();
  tmepServiceBegin();
#endif
  clockDashboardApplyAppearance(activeAppearance);
  clockDashboardInit(sampleValues, runtimeConfig.dayBrightness,
                       runtimeConfig.nightBrightness,
                       runtimeConfig.automaticDayNight,
                       handleBrightnessPreview, handleSettingsOpen,
                       handleSettingsSave, handleSettingsFirmwareCheck,
                       handleSettingsFirmwareInstall, handleRadarVisibility,
                       handleRadarRangeChange);
  clockDashboardApplyConfiguration(runtimeConfig);
  chmiRadarServiceBegin();
  chmiRadarServiceSetActive(false, false, runtimeConfig);
  clockDashboardSetSecond(60);
  displayResyncAt = millis() + 2000;
#if !FIRMWARE_RELEASE
  wifiProvisioningBegin();
#endif
  initializeNetworkTime();
  xTaskCreatePinnedToCoreWithCaps(
      homeAssistantTask, "home-assistant", 12288, nullptr, 1,
      &homeAssistantTaskHandle, 0,
      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  firmwareUpdateServiceBegin(handleFirmwareUpdateLifecycle);
  maintainFirmwareDisplayStatus();
  configurationWebBegin(loadRuntimeConfigForWeb, saveRuntimeConfig,
                        handleConfigurationWebStatus,
                        loadSunTransitionTimesForWeb,
                        requestHomeAssistantRefreshFromWeb,
                        loadDayNightStatusForWeb, handleDisplayPower,
                        displayPowerForcedOff, loadRadarRangeStateForWeb,
                        previewRadarRangeFromWeb, loadClockAppearanceForWeb,
                        previewClockAppearanceFromWeb,
                        saveClockAppearanceFromWeb, applyCommittedSettingsFromWeb,
                        previewDigitalAppearanceFromWeb, homeAssistantMetricUnitForWeb);
  clockDashboardSetWebMode(configurationWebMode());

  const esp_task_wdt_config_t watchdogConfig = {
      .timeout_ms = LOOP_WATCHDOG_TIMEOUT_MS,
      .idle_core_mask = 0,
      .trigger_panic = true,
  };
  if (esp_task_wdt_reconfigure(&watchdogConfig) == ESP_OK) enableLoopWDT();
}

void loop() {
  // Large image transfers keep HTTP/Wi-Fi alive but leave LVGL, gestures and
  // clock/radar transitions untouched until the last flash operation settles.
  alarmServiceApply(persistedConfig.alarms, persistedConfig.language == CLOCK_LANGUAGE_ENGLISH);
  const bool wasRinging = alarmServiceActive();
  alarmServiceLoop();
  if (!wasRinging && alarmServiceActive()) {
    handleDisplayPower(false);
    if (activeAppearance.style != CLOCK_STYLE_FORECAST && !clockDashboardRadarVisible())
      clockPageAppearance = activeAppearance;
    activeAppearance = clockPageAppearance;
    if (activeAppearance.style == CLOCK_STYLE_FORECAST) activeAppearance.style = CLOCK_STYLE_DIGITAL;
    clockDashboardShowAlarmClock(activeAppearance);
    lastDisplayedSecond = -1;
  }
  clockBackgroundLoop();
  if (displayDriverStorageTransferActive()) {
    configurationWebLoop();
    delay(2);
    return;
  }
#if FIRMWARE_RELEASE
  improvSerialServiceLoop();
#else
  handleUsbCommands();
#endif
  wifiProvisioningLoop();
  if (committedSettingsApplyPending) applyCommittedSettingsFromWeb();
  applyFirmwareUpdateDisplayRequest();
  applyResolvedTimezone();
  maintainNetworkTime();
  maintainAutomaticFirmwareUpdate();
  maintainFirmwareDisplayStatus();
  applyPendingHomeAssistantValues();
  const ClockConfig animationConfig = runtimeConfigSnapshot();
  const uint8_t weatherIconStyle =
      clockDashboardWeatherIconStyle(animationConfig.weatherIconStyle);
  const ForecastHour forecastCurrent = resolveForecastCurrent(
      animationConfig.dataSource == CLOCK_DATA_SOURCE_HOME_ASSISTANT &&
          animationConfig.homeAssistantUrl[0] && animationConfig.homeAssistantToken[0],
      sampleValues.forecastWeather, sampleValues.forecastTemperatureOverrideC,
      hourlyForecastSnapshot().current);
  const bool forecastPage = activeAppearance.style == CLOCK_STYLE_FORECAST;
  weatherAnimationServiceLoop(clockDashboardSunnyTest() ? 800 : (forecastPage ? forecastCurrent.weatherCode : sampleValues.weatherCode),
                              clockDashboardSunnyTest() ? true : (forecastPage ? forecastCurrent.isDay : sampleValues.weatherIsDay),
                              weatherIconStyle,
                              !clockDashboardRadarVisible() &&
                                  animationConfig.animatedWeatherIcons &&
                                  (activeAppearance.style == CLOCK_STYLE_FORECAST ||
                                   activeAppearance.style ==
                                       CLOCK_STYLE_ANALOG ||
                                   animationConfig.dataSource ==
                                       CLOCK_DATA_SOURCE_OPEN_METEO ||
                                   strcmp(animationConfig.leftSide.icon,
                                          "weather") == 0 ||
                                   strcmp(animationConfig.rightSide.icon,
                                          "weather") == 0));
  configurationWebLoop();
  if (displayDriverStorageTransferActive()) {
    delay(2);
    return;
  }
  displayNotificationLoop();
  applyPendingRuntimeConfiguration();
  applyPendingClockAppearance();
  applyPendingDigitalAppearance();
  if (alarmServiceActive() && (clockDashboardRadarVisible() || activeAppearance.style == CLOCK_STYLE_FORECAST)) {
    activeAppearance = clockPageAppearance;
    if (activeAppearance.style == CLOCK_STYLE_FORECAST) activeAppearance.style = CLOCK_STYLE_DIGITAL;
    clockDashboardShowAlarmClock(activeAppearance);
    lastDisplayedSecond = -1;
  }
  maintainDisplayGestures();
  maintainClockStyleAutosave();
  maintainRadarNightVisual();
  maintainRadarRangeChange();
  maintainRadarDisplay();
  maintainAutomaticRadarRotation();
  // Během DEV screenshotu už přenášíme neměnnou kopii framebufferu. Dočasné
  // pozastavení LVGL timerů zabrání tomu, aby GIF dekodér soupeřil s USB CDC;
  // po dokončení přenosu se animace plynule rozběhne od dalšího snímku.
  if (!screenshotTransferActive) {
    // Změna ciferníku/formátu musí mít správné datum už v prvním snímku,
    // včetně cílového snapshotu swipu; nečekáme na příští celou sekundu.
    if (lastDisplayedSecond == -1) maintainNetworkTime();
    clockDashboardLoop();
    displayDriverLoop();
    // Consume freshly read input before the next web/network/UI iteration.
    maintainDisplayGestures();
  }
  if (firmwareUpdateDisplayRequested && firmwareUpdateDisplayActive) {
    firmwareUpdateDisplayPresented = true;
  }
  if (firmwareUpdateCountdownStarted && !firmwareUpdateBlackPresented) {
    const unsigned long elapsed = millis() - firmwareUpdateCountdownStartedAt;
    if (elapsed < 5000) {
      const uint8_t seconds = 5 - static_cast<uint8_t>(elapsed / 1000);
      if (seconds != firmwareUpdateCountdownDisplayed) {
        firmwareUpdateCountdownDisplayed = seconds;
        clockDashboardSetFirmwareUpdateCountdown(seconds);
      }
    } else {
      firmwareUpdateBlackRequested = true;
      firmwareUpdateCountdownStarted = false;
    }
  }
  if (firmwareUpdateBlackRequested && !firmwareUpdateBlackPresented) {
    clockDashboardSetFirmwareUpdateBlack(true);
    displayDriverLoop();
    firmwareUpdateBlackPresented = true;
  }
#if !FIRMWARE_RELEASE
  streamScreenshot();
#endif
  maintainDisplaySync();
  delay(5);
}

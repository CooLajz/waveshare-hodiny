#include "AlarmStatusIcon.h"
#include "ClockDashboard.h"
#include "AlarmService.h"
#include "ClockBackground.h"
#include "OpenWeatherIcons.h"
#include "WeatherIconMapping.h"
#include "RetroLcd.h"
#include "ForecastDial.h"
#include "HourlyForecastService.h"

#include <lvgl.h>

#include <cmath>
#include <cctype>
#include <cstring>
#include <esp_heap_caps.h>

#include "ClockFonts.h"
#include "DisplayDriver.h"
#include "ChmiRadarService.h"
#include "FirmwareUpdateService.h"
#include "DisplayNotification.h"
#include "BuzzerService.h"

namespace {
const lv_color_t COLOR_BACKGROUND = LV_COLOR_MAKE(0, 0, 0);
const lv_color_t COLOR_TEXT = LV_COLOR_MAKE(246, 246, 246);
const lv_color_t COLOR_MUTED = LV_COLOR_MAKE(181, 181, 181);
const lv_color_t COLOR_DIVIDER = LV_COLOR_MAKE(47, 47, 47);
const lv_color_t COLOR_OUTSIDE = LV_COLOR_MAKE(76, 203, 236);
const lv_color_t COLOR_ROOM = LV_COLOR_MAKE(255, 184, 67);
const lv_color_t COLOR_AIR = LV_COLOR_MAKE(101, 199, 68);
const lv_color_t COLOR_HUMIDITY = LV_COLOR_MAKE(63, 151, 219);
const lv_color_t COLOR_ERROR = LV_COLOR_MAKE(255, 72, 72);
constexpr int SECOND_DOT_COUNT = 60;
constexpr float SECOND_RING_RADIUS = 226.0f;
constexpr float PI_VALUE = 3.14159265358979323846f;
constexpr unsigned long SECOND_DOT_FADE_TOTAL_MS = 2000;
constexpr unsigned long SECOND_LINE_FADE_TOTAL_MS = 4000;
constexpr unsigned long SECOND_FADE_DOT_MS = 200;
constexpr unsigned long SECOND_FADE_START_SPAN_MS =
    SECOND_DOT_FADE_TOTAL_MS - SECOND_FADE_DOT_MS;
// Plynulé efekty držíme pod fyzickou obnovovací frekvencí panelu, aby se do
// jednoho snímku zbytečně neposílalo více různých stavů.
constexpr unsigned long SMOOTH_EFFECT_FRAME_MS = 40;
constexpr float SECOND_COMET_TRAIL_SECONDS = 12.0f;
constexpr unsigned long WEATHER_ANIMATION_REVEAL_DELAY_MS = 100;
constexpr float ANALOG_PI = 3.14159265358979323846f;
constexpr int ANALOG_CENTER_X = 240;
constexpr int ANALOG_CENTER_Y = 240;
constexpr int ANALOG_RING_RADIUS = 239;
// Jediný osový obdélník kolem šikmé ručičky může pokrýt desítky tisíc
// pixelů. Pevné pásy omezí překreslení na okolí skutečného tahu a současně
// udrží i starou a novou polohu všech ručiček pod 32 dirty oblastmi LVGL.
constexpr lv_coord_t ANALOG_HAND_INVALIDATION_STRIP = 96;
uint8_t activeClockStyle = CLOCK_STYLE_DIGITAL;
uint32_t digitalDividerColor = 0x2F2F2F;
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
uint32_t analogDateColor = 0xB5B5B5;
uint32_t monochromeWeatherIconColor = 0xFFFFFF;
ClockConfig dashboardRuntimeConfig;
bool dashboardRuntimeConfigAvailable = false;

bool analogLayoutEnabled() { return activeClockStyle == CLOCK_STYLE_ANALOG; }

lv_obj_t *timeLabel = nullptr;
lv_obj_t *timePeriodLabel = nullptr;
char displayedTimePeriod[3] = {};
lv_obj_t *dateLabel = nullptr;
lv_obj_t *outsideTitleLabel = nullptr;
lv_obj_t *outsideIntegerLabel = nullptr;
lv_obj_t *outsideDecimalLabel = nullptr;
lv_obj_t *outsideUnitLabel = nullptr;
lv_obj_t *roomTitleLabel = nullptr;
lv_obj_t *roomIntegerLabel = nullptr;
lv_obj_t *roomDecimalLabel = nullptr;
lv_obj_t *roomUnitLabel = nullptr;
lv_obj_t *outsideIconLabel = nullptr;
lv_obj_t *roomIconLabel = nullptr;
lv_obj_t *co2TitleLabel = nullptr;
lv_obj_t *co2ValueLabel = nullptr;
lv_obj_t *co2UnitLabel = nullptr;
lv_obj_t *humidityTitleLabel = nullptr;
lv_obj_t *humidityValueLabel = nullptr;
lv_obj_t *humidityUnitLabel = nullptr;
lv_obj_t *weatherImage = nullptr;
lv_obj_t *roomWeatherImage = nullptr;
lv_obj_t *weatherAnimation = nullptr;
lv_obj_t *roomWeatherAnimation = nullptr;
lv_obj_t *wifiStatusLabel = nullptr;
lv_obj_t *statusLabel = nullptr;
lv_obj_t *webStatusLabel = nullptr;
lv_obj_t *dashboardContent = nullptr;
lv_obj_t *clockPage = nullptr;
bool pageSlideActive = false;
bool animatedScreenTransitions = true;
int8_t pageSlideDirection = -1;
bool pageSlideVertical = false;
lv_obj_t *pageSlideOverlay = nullptr;
lv_color_t *pageSlideOld = nullptr;
lv_color_t *pageSlideNew = nullptr;
int32_t pageSlideDistance = 0;
bool pageSlidePreparing = false;
uint32_t pageSlidePrepareAt = 0;
uint32_t pageSlideStartedAt = 0;
lv_obj_t *radarPage = nullptr;
lv_obj_t *radarCanvas = nullptr;
lv_obj_t *radarTitleLabel = nullptr;
lv_obj_t *radarProgressBar = nullptr;
bool radarFullPreparationInProgress = false;
lv_obj_t *radarStatusLabel = nullptr;
lv_obj_t *settingsPage = nullptr;
lv_obj_t *dayBrightnessSlider = nullptr;
lv_obj_t *nightBrightnessSlider = nullptr;
lv_obj_t *dayBrightnessValueLabel = nullptr;
lv_obj_t *nightBrightnessValueLabel = nullptr;
lv_obj_t *automaticDayNightSwitch = nullptr;
lv_obj_t *secondModeDropdown = nullptr;
lv_obj_t *weatherIconModeDropdown = nullptr;
lv_obj_t *automaticUpdateSwitch = nullptr;
lv_obj_t *webModeDropdown = nullptr;
constexpr uint8_t SETTINGS_PAGE_COUNT = 5;
lv_obj_t *alarmStatusLabel = nullptr;
lv_obj_t *alarmNextLabel = nullptr;
lv_obj_t *alarmTitleLabel = nullptr;
lv_obj_t *alarmToggleLabel = nullptr;
lv_obj_t *alarmSkipLabel = nullptr;
lv_obj_t *alarmHintLabel = nullptr;
bool alarmArmed = false;
bool alarmSkipVisible = false;
lv_obj_t *settingsContent[SETTINGS_PAGE_COUNT] = {};
lv_obj_t *settingsPreviousButton = nullptr;
lv_obj_t *settingsNextButton = nullptr;
lv_obj_t *settingsPageNumberLabel = nullptr;
lv_obj_t *clockStyleTitleLabel = nullptr;
lv_obj_t *retroClockStyleCard = nullptr;
lv_obj_t *digitalClockStyleCard = nullptr;
lv_obj_t *analogClockStyleCard = nullptr;
lv_obj_t *digitalClockStyleLabel = nullptr;
lv_obj_t *analogClockStyleLabel = nullptr;
lv_obj_t *deviceInfoLabel = nullptr;
lv_obj_t *firmwareStatusLabel = nullptr;
lv_obj_t *firmwareCheckButton = nullptr;
lv_obj_t *firmwareInstallButton = nullptr;
lv_obj_t *dayBrightnessTitleLabel = nullptr;
lv_obj_t *nightBrightnessTitleLabel = nullptr;
lv_obj_t *automaticDayNightTitleLabel = nullptr;
lv_obj_t *weatherIconModeTitleLabel = nullptr;
lv_obj_t *secondModeTitleLabel = nullptr;
lv_obj_t *webModeTitleLabel = nullptr;
lv_obj_t *automaticUpdateTitleLabel = nullptr;
lv_obj_t *firmwareCheckLabel = nullptr;
lv_obj_t *firmwareInstallLabel = nullptr;
lv_obj_t *wifiAddressLabel = nullptr;
lv_obj_t *firmwareVersionLabel = nullptr;
lv_obj_t *firmwareUpdateOverlay = nullptr;
lv_obj_t *firmwareUpdateTitleLabel = nullptr;
lv_obj_t *firmwareUpdateCountdownLabel = nullptr;
lv_obj_t *analogDialLayer = nullptr;
lv_obj_t *analogHandsLayer = nullptr;
lv_obj_t *analogOutsideTitleLabel = nullptr;
lv_obj_t *analogOutsideValueLabel = nullptr;
lv_obj_t *analogOutsideDecimalLabel = nullptr;
lv_obj_t *analogOutsideUnitLabel = nullptr;
lv_obj_t *analogRoomTitleLabel = nullptr;
lv_obj_t *analogRoomValueLabel = nullptr;
lv_obj_t *analogRoomDecimalLabel = nullptr;
lv_obj_t *analogRoomUnitLabel = nullptr;
lv_obj_t *analogMetricATitleLabel = nullptr;
lv_obj_t *analogMetricAValueLabel = nullptr;
lv_obj_t *analogMetricAUnitLabel = nullptr;
lv_obj_t *analogMetricBTitleLabel = nullptr;
lv_obj_t *analogMetricBValueLabel = nullptr;
lv_obj_t *analogMetricBUnitLabel = nullptr;
lv_obj_t *analogMetricDivider = nullptr;

struct AnalogDialRun {
  uint16_t length;
  lv_color_t color;
  uint8_t opacity;
};

struct AnalogDialCache {
  uint32_t *rowOffsets = nullptr;
  AnalogDialRun *runs = nullptr;
  uint32_t runCount = 0;
  uint32_t key = 0;
};

AnalogDialCache analogDialCache;
lv_obj_t *digitalAirArc = nullptr;
lv_obj_t *digitalAirStem = nullptr;
lv_obj_t *digitalAirLeftLeg = nullptr;
lv_obj_t *digitalAirRightLeg = nullptr;
lv_obj_t *digitalMetricDivider = nullptr;
lv_obj_t *digitalBottomDivider = nullptr;
lv_obj_t *secondDots[SECOND_DOT_COUNT] = {};
lv_obj_t *secondLineBackgroundArc = nullptr;
lv_obj_t *secondLineFadeArc = nullptr;
lv_obj_t *secondLineActiveArc = nullptr;
lv_obj_t *secondLineActiveBridge = nullptr;
lv_obj_t *secondCometHead = nullptr;
int16_t secondDotCenterX[SECOND_DOT_COUNT] = {};
int16_t secondDotCenterY[SECOND_DOT_COUNT] = {};
lv_point_t secondLineActiveBridgePoints[2] = {};
uint8_t displayedSecond = 255;
unsigned long secondTickStartedAt = 0;
bool secondFadeActive = false;
unsigned long secondFadeStartedAt = 0;
unsigned long lastSecondFadeFrameAt = 0;
bool settingsVisible = false;
bool suppressNextDashboardClick = false;
unsigned long suppressDashboardClickUntil = 0;
bool radarVisible = false;
bool sunnyAnimationTest = false;
bool forecastHomeAssistantEnabled = false;
bool partialLayoutEnabled() {
  return !radarVisible && (analogLayoutEnabled() || activeClockStyle == CLOCK_STYLE_FORECAST);
}
bool radarFeatureAvailable = true;
bool nightModeEnabled = false;
uint8_t nightVisualMode = CLOCK_NIGHT_VISUAL_RED;
bool automaticDayNightEnabled = true;
uint8_t savedDayBrightness = 35;
uint8_t savedNightBrightness = 10;
bool secondRingEnabled = true;
uint8_t secondEffect = CLOCK_SECOND_EFFECT_DOTS;
uint32_t secondRingBackgroundColor = 0xFFFFFF;
uint8_t secondRingBackgroundBrightness = 0;
uint8_t secondRingBackgroundDotSize = 3;
uint8_t secondDotSize = 3;
uint32_t secondDotColor = 0xFFFFFF;
uint32_t leftWeatherIconColor = 0xFFFFFF;
uint32_t rightWeatherIconColor = 0xFFFFFF;
uint8_t secondDotBrightness = 175;
uint32_t timeColor = 0xF6F6F6;
uint32_t dateColor = 0xB5B5B5;
uint8_t timeFont = CLOCK_TIME_FONT_BARLOW;
uint8_t language = CLOCK_LANGUAGE_CZECH;
bool outsideUsesWeatherIcon = true;
bool roomUsesWeatherIcon = false;
bool homeAssistantStatusRelevant = true;
char outsideUnit[16] = "°C";
char roomUnit[16] = "°C";
WeatherUnitProfile displayUnitProfile = WeatherUnitProfile::Metric;
bool displayFahrenheit = false;
uint8_t outsideDecimals = 1;
uint8_t roomDecimals = 1;
bool weatherConfigured = false;
bool outsideConfigured = false;
bool roomConfigured = false;
bool metricAConfigured = false;
bool metricBConfigured = false;
bool weatherAnimationAvailable = false;
bool animatedWeatherIconsEnabled = true;
uint8_t configuredWeatherIconStyle = CLOCK_WEATHER_ICON_STYLE_MONOCHROME;

uint8_t selectedSecondMode() {
  return secondRingEnabled ? secondEffect + 1 : 0;
}

void applySelectedSecondMode(uint8_t selected) {
  secondRingEnabled = selected != 0;
  if (secondRingEnabled) {
    secondEffect = constrain(
        static_cast<uint8_t>(selected - 1),
        static_cast<uint8_t>(CLOCK_SECOND_EFFECT_DOTS),
        static_cast<uint8_t>(CLOCK_SECOND_EFFECT_COMET));
  }
}

uint8_t selectedWeatherIconMode() {
  if (!animatedWeatherIconsEnabled) return 0;
  if (configuredWeatherIconStyle == CLOCK_WEATHER_ICON_STYLE_FLAT) return 1;
  if (configuredWeatherIconStyle == CLOCK_WEATHER_ICON_STYLE_LINE) return 2;
  return 3;
}

void applySelectedWeatherIconMode(uint8_t selected) {
  animatedWeatherIconsEnabled = selected != 0;
  if (selected == 1) {
    configuredWeatherIconStyle = CLOCK_WEATHER_ICON_STYLE_FLAT;
  } else if (selected == 2) {
    configuredWeatherIconStyle = CLOCK_WEATHER_ICON_STYLE_LINE;
  } else {
    configuredWeatherIconStyle = CLOCK_WEATHER_ICON_STYLE_MONOCHROME;
  }
}
bool weatherAnimationRevealPending = false;
unsigned long weatherAnimationRevealAt = 0;
bool firmwareUpdateActive = false;
uint8_t settingsPageIndex = 0;
uint8_t settingsSelectedClockStyle = CLOCK_STYLE_DIGITAL;
uint8_t selectedWebMode = 0;
bool automaticFirmwareUpdateEnabled = false;
bool displayedCanInstall = false;
unsigned long lastSettingsInfoRefreshAt = 0;
char displayedDeviceInfo[64] = "";
char displayedFirmwareStatus[160] = "";
char weatherAnimationKey[48] = "";
char leftWeatherDecoderKey[48] = "";
char rightWeatherDecoderKey[48] = "";
lv_img_dsc_t weatherAnimationSource = {};
bool webActive = false;
bool wifiConnected = false;
uint8_t timeColonEffect = CLOCK_TIME_COLON_STEADY;
char displayedTimeText[6] = "--:--";
uint32_t lastRenderedTimeColonColor = UINT32_MAX;
ClockValues currentValues;
ClockSideValueConfig leftValueConfig;
ClockSideValueConfig rightValueConfig;
uint8_t retroSources[2] = {2, 3};
uint8_t retroProgressSource = 4;
uint8_t retroProgressSegments = 10;
float retroProgressMin = 0.0f, retroProgressMax = 100.0f;
ClockMetricConfig retroSideConfigs[2];
ClockMetricConfig metricAConfig;
ClockMetricConfig metricBConfig;
ClockMetricColorScale leftValueColorScale;
ClockMetricColorScale rightValueColorScale;
ClockMetricColorScale metricAColorScale;
ClockMetricColorScale metricBColorScale;
BrightnessPreviewCallback brightnessPreviewCallback = nullptr;
SettingsOpenCallback settingsOpenCallback = nullptr;
SettingsSaveCallback settingsSaveCallback = nullptr;
SettingsActionCallback firmwareCheckCallback = nullptr;
SettingsActionCallback firmwareInstallCallback = nullptr;
RadarVisibilityCallback radarVisibilityCallback = nullptr;
RadarRangeCallback radarRangeCallback = nullptr;

bool redNightVisualEnabled() {
  return nightModeEnabled && nightVisualMode == CLOCK_NIGHT_VISUAL_RED;
}

bool analogClockOnly() {
  const auto &options = clockBackgroundActiveOptions();
  return analogLayoutEnabled() && !retroLcdEnabled() && options.enabled && options.clockOnly;
}

bool backgroundVisible() {
  const auto &options = clockBackgroundActiveOptions();
  return !redNightVisualEnabled() &&
      (activeClockStyle == CLOCK_STYLE_ANALOG || activeClockStyle == CLOCK_STYLE_DIGITAL) &&
      options.enabled && options.opacity && clockBackgroundPixels();
}
lv_opa_t backgroundShadowOpacity() {
  return backgroundVisible() ? clockBackgroundActiveOptions().shadow * 255 / 100 : 0;
}
lv_coord_t backgroundShadowSize() { return clockBackgroundActiveOptions().shadowSize; }
lv_coord_t backgroundShadowSpread() { return clockBackgroundActiveOptions().shadowSpread; }
lv_img_dsc_t backgroundImage = {};
void drawClockBackground(lv_event_t *event) {
  if (clockDashboardRadarVisible() || !backgroundVisible()) return;
  // A swipe can snapshot the page before the regular dashboard loop runs.
  // Invalidate here as well so replacement never reuses the old pixel buffer.
  if (backgroundImage.data != clockBackgroundPixels())
    lv_img_cache_invalidate_src(&backgroundImage);
  backgroundImage.header.cf = LV_IMG_CF_TRUE_COLOR;
  backgroundImage.header.w = 480; backgroundImage.header.h = 480;
  backgroundImage.data_size = CLOCK_BACKGROUND_BYTES; backgroundImage.data = clockBackgroundPixels();
  lv_draw_img_dsc_t descriptor;
  lv_draw_img_dsc_init(&descriptor);
  descriptor.opa = clockBackgroundActiveOptions().opacity * 255 / 100;
  lv_area_t area; lv_obj_get_coords(lv_event_get_target(event), &area);
  // Clip in page coordinates so swipe snapshots and translated pages retain
  // the circular silhouette instead of exposing the RGB565 image corners.
  lv_draw_mask_radius_param_t circle;
  lv_draw_mask_radius_init(&circle, &area, LV_RADIUS_CIRCLE, false);
  const int16_t mask = lv_draw_mask_add(&circle, nullptr);
  if (mask >= 0) {
    lv_draw_img(lv_event_get_draw_ctx(event), &descriptor, &area, &backgroundImage);
    lv_draw_mask_remove_id(mask);
  }
  lv_draw_mask_free_param(&circle);
}
// Build one expanded alpha mask, then composite once. Repeated translucent
// glyph copies would unintentionally make the strength depend on the spread.
constexpr int SHADOW_MASK_SIDE = 490;
uint8_t *shadowMask = nullptr;
uint8_t *shadowMaskScratch = nullptr;
lv_obj_t *shadowMaskCanvas = nullptr;
constexpr size_t SHADOW_CACHE_BUDGET = 64U * 1024U;
struct ShadowCacheEntry {
  lv_img_dsc_t image = {};
  const lv_obj_t *owner = nullptr;
  uint32_t key = 0, used = 0;
};
ShadowCacheEntry shadowCache[12];
size_t shadowCacheBytes = 0;
uint32_t shadowCacheTick = 0;
void releaseShadowEntry(ShadowCacheEntry &entry) {
  if (entry.image.data) {
    lv_img_cache_invalidate_src(&entry.image);
    shadowCacheBytes -= entry.image.data_size;
    heap_caps_free(const_cast<uint8_t *>(entry.image.data));
  }
  entry = {};
}
void releaseShadowCache() {
  for (auto &entry : shadowCache) releaseShadowEntry(entry);
}
uint32_t shadowHash(uint32_t hash, const void *bytes, size_t size) {
  const auto *data = static_cast<const uint8_t *>(bytes);
  while (size--) { hash ^= *data++; hash *= 16777619U; }
  return hash;
}
void expandShadowMask(int width, int height, int spread) {
  int16_t queue[SHADOW_MASK_SIDE];
  auto pass = [&](const uint8_t *source, uint8_t *destination, int lines,
                  int length, int stride, int lineStride) {
    for (int line = 0; line < lines; ++line) {
      int head = 0, tail = 0, next = 0;
      const int base = line * lineStride;
      for (int position = 0; position < length; ++position) {
        const int last = min(length - 1, position + spread);
        while (next <= last) {
          while (tail > head && source[base + queue[tail - 1] * stride] <= source[base + next * stride]) --tail;
          queue[tail++] = next++;
        }
        while (tail > head && queue[head] < position - spread) ++head;
        destination[base + position * stride] = source[base + queue[head] * stride];
      }
    }
  };
  pass(shadowMask, shadowMaskScratch, height, width, 1, width);
  pass(shadowMaskScratch, shadowMask, width, height, width, 1);
}
bool drawExpandedShadow(lv_draw_ctx_t *context, const lv_area_t &area,
                        lv_draw_label_dsc_t *label, const char *text,
                        lv_draw_img_dsc_t *image, const void *source,
                        lv_opa_t opacity, const lv_obj_t *owner) {
  const int spread = backgroundShadowSpread();
  if (!spread) return false;
  const int width = lv_area_get_width(&area) + 2 * spread;
  const int height = lv_area_get_height(&area) + 2 * spread;
  if (width > SHADOW_MASK_SIDE || height > SHADOW_MASK_SIDE || width <= 0 || height <= 0) return false;
  const size_t capacity = static_cast<size_t>(width) * height;
  if (capacity > SHADOW_CACHE_BUDGET) return false;
  uint32_t key = shadowHash(2166136261U, &spread, sizeof(spread));
  key = shadowHash(key, &width, sizeof(width));
  key = shadowHash(key, &height, sizeof(height));
  // GIF frames share a pixel pointer; include the decoder frame timestamp.
  const bool cacheable = true;
  if (label) {
    auto normalized = *label; normalized.color = lv_color_white(); normalized.opa = LV_OPA_COVER;
    key = shadowHash(key, &normalized, sizeof(normalized));
    key = shadowHash(key, text, strlen(text));
  } else {
    key = shadowHash(key, &source, sizeof(source));
    auto normalized = *image; normalized.recolor = lv_color_white();
    normalized.recolor_opa = LV_OPA_COVER; normalized.opa = LV_OPA_COVER;
    key = shadowHash(key, &normalized, sizeof(normalized));
    if (lv_obj_has_class(owner, &lv_gif_class)) {
      const auto *gif = reinterpret_cast<const lv_gif_t *>(owner);
      key = shadowHash(key, &gif->last_call, sizeof(gif->last_call));
    }
  }
  ShadowCacheEntry temporary;
  ShadowCacheEntry *entry = &temporary;
  if (cacheable) {
    for (auto &item : shadowCache)
      if (item.owner == owner) { entry = &item; break; }
    if (entry == &temporary) {
      entry = &shadowCache[0];
      for (auto &item : shadowCache) if (!item.image.data || item.used < entry->used) entry = &item;
    }
    if (entry->owner != owner || entry->key != key) releaseShadowEntry(*entry);
  }
  if (!entry->image.data) {
    while (shadowCacheBytes + capacity > SHADOW_CACHE_BUDGET) {
      ShadowCacheEntry *oldest = nullptr;
      for (auto &item : shadowCache) if (item.image.data && (!oldest || item.used < oldest->used)) oldest = &item;
      if (!oldest) break;
      releaseShadowEntry(*oldest);
    }
    shadowMask = static_cast<uint8_t *>(heap_caps_malloc(capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    shadowMaskScratch = static_cast<uint8_t *>(heap_caps_malloc(capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!shadowMask || !shadowMaskScratch) {
      heap_caps_free(shadowMask); heap_caps_free(shadowMaskScratch);
      shadowMask = shadowMaskScratch = nullptr; return false;
    }
    if (!shadowMaskCanvas) shadowMaskCanvas = lv_canvas_create(nullptr);
    if (!shadowMaskCanvas) {
      heap_caps_free(shadowMask); heap_caps_free(shadowMaskScratch);
      shadowMask = shadowMaskScratch = nullptr; return false;
    }
    memset(shadowMask, 0, capacity);
    lv_canvas_set_buffer(shadowMaskCanvas, shadowMask, width, height, LV_IMG_CF_ALPHA_8BIT);
    if (label) {
      auto maskDescriptor = *label;
      maskDescriptor.color = lv_color_white(); maskDescriptor.opa = LV_OPA_COVER;
      lv_canvas_draw_text(shadowMaskCanvas, spread, spread, lv_area_get_width(&area), &maskDescriptor, text);
    } else {
      auto maskDescriptor = *image;
      maskDescriptor.recolor = lv_color_white(); maskDescriptor.recolor_opa = LV_OPA_COVER;
      maskDescriptor.opa = LV_OPA_COVER;
      lv_canvas_draw_img(shadowMaskCanvas, spread, spread, source, &maskDescriptor);
    }
    expandShadowMask(width, height, spread);
    entry->image = *lv_canvas_get_img(shadowMaskCanvas);
    entry->image.data_size = capacity;
    entry->owner = owner; entry->key = key;
    shadowCacheBytes += capacity;
    lv_img_cache_invalidate_src(lv_canvas_get_img(shadowMaskCanvas));
    lv_obj_del(shadowMaskCanvas); shadowMaskCanvas = nullptr;
    heap_caps_free(shadowMaskScratch); shadowMask = shadowMaskScratch = nullptr;
  }
  entry->used = ++shadowCacheTick;
  lv_draw_img_dsc_t descriptor; lv_draw_img_dsc_init(&descriptor);
  descriptor.recolor = lv_color_black(); descriptor.recolor_opa = LV_OPA_COVER;
  descriptor.opa = opacity;
  const lv_area_t expanded = {static_cast<lv_coord_t>(area.x1 - spread), static_cast<lv_coord_t>(area.y1 - spread),
                              static_cast<lv_coord_t>(area.x2 + spread), static_cast<lv_coord_t>(area.y2 + spread)};
  lv_draw_img(context, &descriptor, &expanded, &entry->image);
  if (!cacheable) releaseShadowEntry(temporary);
  return true;
}

void drawForegroundShadow(lv_event_t *event) {
  const lv_opa_t opacity = backgroundShadowOpacity();
  if (!opacity) return;
  lv_obj_t *object = lv_event_get_target(event);
  lv_area_t area; lv_obj_get_coords(object, &area);
  const lv_coord_t offset = backgroundShadowSize();
  area.x1 += offset; area.x2 += offset; area.y1 += offset; area.y2 += offset;
  if (lv_obj_check_type(object, &lv_label_class)) {
    lv_draw_label_dsc_t descriptor;
    lv_draw_label_dsc_init(&descriptor);
    lv_obj_init_draw_label_dsc(object, LV_PART_MAIN, &descriptor);
    descriptor.color = lv_color_black(); descriptor.opa = opacity;
    // Ignore inline colors in the shadow while preserving the text layout.
    descriptor.flag = static_cast<lv_text_flag_t>(descriptor.flag | LV_TEXT_FLAG_RECOLOR);
    const char *text = lv_label_get_text(object);
    // Recolor markup is uncommon here; use the original font/layout and strip
    // color commands so every shadow glyph remains black.
    char plain[192]; size_t n = 0;
    for (size_t i = 0; text[i] && n + 1 < sizeof(plain); ++i) {
      if (text[i] == '#' && lv_label_get_recolor(object)) {
        bool command = true;
        for (size_t j = 1; j <= 6; ++j) {
          if (!text[i+j] || !isxdigit(static_cast<unsigned char>(text[i+j]))) { command = false; break; }
        }
        if (command && text[i+7] == ' ') { i += 7; continue; }
        continue;
      }
      plain[n++] = text[i];
    }
    plain[n] = 0;
    descriptor.flag = static_cast<lv_text_flag_t>(descriptor.flag & ~LV_TEXT_FLAG_RECOLOR);
    if (!drawExpandedShadow(lv_event_get_draw_ctx(event), area, &descriptor, plain, nullptr, nullptr, opacity, object))
      lv_draw_label(lv_event_get_draw_ctx(event), &descriptor, &area, plain, nullptr);
  } else if (object == digitalAirArc) {
    lv_draw_arc_dsc_t descriptor; lv_draw_arc_dsc_init(&descriptor);
    descriptor.color = lv_color_black(); descriptor.opa = opacity;
    descriptor.width = lv_obj_get_style_arc_width(object, LV_PART_MAIN) + 2 * backgroundShadowSpread();
    descriptor.rounded = false;
    const lv_coord_t left = lv_obj_get_style_pad_left(object, LV_PART_MAIN);
    const lv_coord_t top = lv_obj_get_style_pad_top(object, LV_PART_MAIN);
    const lv_coord_t radius = LV_MIN(lv_area_get_width(&area) - left - lv_obj_get_style_pad_right(object, LV_PART_MAIN),
                                    lv_area_get_height(&area) - top - lv_obj_get_style_pad_bottom(object, LV_PART_MAIN)) / 2;
    const lv_point_t center = {static_cast<lv_coord_t>(area.x1 + radius + left),
                               static_cast<lv_coord_t>(area.y1 + radius + top)};
    lv_draw_arc(lv_event_get_draw_ctx(event), &descriptor, &center, radius + backgroundShadowSpread(), 180, 360);
  } else if (object == digitalAirStem || object == digitalAirLeftLeg ||
             object == digitalAirRightLeg || object == digitalMetricDivider ||
             object == digitalBottomDivider || object == analogMetricDivider) {
    lv_draw_rect_dsc_t descriptor; lv_draw_rect_dsc_init(&descriptor);
    descriptor.bg_color = lv_color_black(); descriptor.bg_opa = opacity;
    const lv_coord_t spread = backgroundShadowSpread();
    area.x1 -= spread; area.y1 -= spread; area.x2 += spread; area.y2 += spread;
    descriptor.radius = lv_obj_get_style_radius(object, LV_PART_MAIN) + spread;
    lv_draw_rect(lv_event_get_draw_ctx(event), &descriptor, &area);
  } else if (lv_obj_has_class(object, &lv_img_class)) {
    const void *source = lv_img_get_src(object);
    if (!source) return;
    lv_draw_img_dsc_t descriptor; lv_draw_img_dsc_init(&descriptor);
    descriptor.recolor = lv_color_black(); descriptor.recolor_opa = LV_OPA_COVER;
    descriptor.opa = opacity; descriptor.zoom = lv_img_get_zoom(object);
    if (!drawExpandedShadow(lv_event_get_draw_ctx(event), area, nullptr, nullptr, &descriptor, source, opacity, object))
      lv_draw_img(lv_event_get_draw_ctx(event), &descriptor, &area, source);
  }
}
void addForegroundShadow(lv_obj_t *object) {
  lv_obj_add_event_cb(object, drawForegroundShadow, LV_EVENT_DRAW_MAIN_BEGIN, nullptr);
  // Keep the shifted glyph inside the invalidated area when a value changes.
  lv_obj_add_event_cb(object, [](lv_event_t *event) {
    auto *size = static_cast<lv_coord_t *>(lv_event_get_param(event));
    const lv_coord_t needed = backgroundShadowOpacity()
        ? backgroundShadowSize() + backgroundShadowSpread() + 1 : 0;
    if (*size < needed) *size = needed;
  }, LV_EVENT_REFR_EXT_DRAW_SIZE, nullptr);
  lv_obj_refresh_ext_draw_size(object);
}

const lv_font_t *configuredTimeFont() {
  if (timeFont == CLOCK_TIME_FONT_LIBERATION_SANS)
    return &clock_time_liberation_110;
  if (timeFont == CLOCK_TIME_FONT_LCD) return &clock_time_lcd_80;
  if (timeFont == CLOCK_TIME_FONT_DOTO) return &clock_time_doto_98;
  return &clock_time_110;
}

void showSettingsSubpage(uint8_t page);
void updateClockStyleCardSelection();
void alignCenter(lv_obj_t *object, int x, int y);
void setTextColor(lv_obj_t *object, lv_color_t color);
lv_obj_t *makeLabel(lv_obj_t *parent, const lv_font_t *font,
                    lv_color_t color);

bool englishLanguage() { return language == CLOCK_LANGUAGE_ENGLISH; }

void applyDashboardLanguage() {
  const bool english = englishLanguage();
  if (clockStyleTitleLabel != nullptr)
    lv_label_set_text(clockStyleTitleLabel,
                      english ? "CLOCK TYPE" : "TYP HODIN");
  if (digitalClockStyleLabel != nullptr)
    lv_label_set_text(digitalClockStyleLabel,
                      english ? "DIGITAL" : "DIGITÁLNÍ");
  if (analogClockStyleLabel != nullptr)
    lv_label_set_text(analogClockStyleLabel,
                      english ? "ANALOG" : "ANALOGOVÉ");
  if (dayBrightnessTitleLabel != nullptr)
    lv_label_set_text(dayBrightnessTitleLabel,
                      english ? "DAY BRIGHTNESS" : "DENNÍ JAS");
  if (nightBrightnessTitleLabel != nullptr)
    lv_label_set_text(nightBrightnessTitleLabel,
                      english ? "NIGHT BRIGHTNESS" : "NOČNÍ JAS");
  if (automaticDayNightTitleLabel != nullptr)
    lv_label_set_text(automaticDayNightTitleLabel,
                      english ? "AUTOMATIC DAY/NIGHT"
                              : "AUTOMATICKY DEN/NOC");
  if (weatherIconModeTitleLabel != nullptr)
    lv_label_set_text(weatherIconModeTitleLabel,
                      english ? "WEATHER ICONS" : "IKONY POČASÍ");
  if (weatherIconModeDropdown != nullptr) {
    const uint16_t selected = lv_dropdown_get_selected(weatherIconModeDropdown);
    lv_dropdown_set_options(
        weatherIconModeDropdown,
        english ? "STATIC MONOCHROME\nANIMATED FLAT\nANIMATED LINE\nANIMATED MONOCHROME"
                : "STATICKÉ MONOCHROMATICKÉ\nANIMOVANÉ FLAT\nANIMOVANÉ LINE\nANIMOVANÉ MONOCHROMATICKÉ");
    lv_dropdown_set_selected(weatherIconModeDropdown, selected);
  }
  if (secondModeTitleLabel != nullptr)
    lv_label_set_text(secondModeTitleLabel,
                      english ? "SECONDS" : "VTEŘINY");
  if (secondModeDropdown != nullptr) {
    const uint16_t selected = lv_dropdown_get_selected(secondModeDropdown);
    lv_dropdown_set_options(secondModeDropdown,
                            english ? "OFF\nDOTS\nLINE\nCOMET"
                                    : "VYPNUTO\nTEČKY\nLINKA\nKOMETA");
    lv_dropdown_set_selected(secondModeDropdown, selected);
  }
  if (webModeDropdown != nullptr) {
    const uint16_t selected = lv_dropdown_get_selected(webModeDropdown);
    lv_dropdown_set_options(webModeDropdown,
                            english ? "10 MINUTES\nALWAYS\nOFF"
                                    : "10 MINUT\nVŽDY\nVYPNUTÝ");
    lv_dropdown_set_selected(webModeDropdown, selected);
  }
  if (automaticUpdateTitleLabel != nullptr)
    lv_label_set_text(automaticUpdateTitleLabel,
                      english ? "AUTOMATIC OTA" : "AUTOMATICKÉ OTA");
  if (firmwareCheckLabel != nullptr)
    lv_label_set_text(firmwareCheckLabel,
                      english ? "CHECK" : "ZKONTROLOVAT");
  if (firmwareInstallLabel != nullptr)
    lv_label_set_text(firmwareInstallLabel,
                      english ? "UPDATE" : "AKTUALIZOVAT");
  if (firmwareUpdateTitleLabel != nullptr)
    lv_label_set_text(firmwareUpdateTitleLabel,
                      english ? "FIRMWARE UPDATE"
                              : "AKTUALIZACE FIRMWARE");
  displayedDeviceInfo[0] = '\0';
  displayedFirmwareStatus[0] = '\0';
}

void drawPageSlide(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_COVER_CHECK) {
    auto *info = static_cast<lv_cover_check_info_t *>(lv_event_get_param(event));
    info->res = LV_COVER_RES_COVER;
    return;
  }
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN || !pageSlideOld) return;
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(event);
  lv_area_t screen = {0, 0, 479, 479};
  lv_area_t clip;
  if (!_lv_area_intersect(&clip, ctx->clip_area, &screen)) return;
  const int distance = pageSlidePreparing ? 0 : pageSlideDistance;
  const int split = pageSlideDirection < 0 ? 480 - distance : distance;
  auto *destination = static_cast<lv_color_t *>(ctx->buf);
  const int stride = lv_area_get_width(ctx->buf_area);
  if (pageSlideVertical) {
    for (int y = clip.y1; y <= clip.y2; ++y) {
      const bool old = pageSlideDirection < 0 ? y < split : y >= split;
      const int offset = pageSlideDirection < 0
          ? (old ? distance : distance - 480)
          : (old ? -distance : 480 - distance);
      const lv_color_t *source = old ? pageSlideOld : pageSlideNew;
      memcpy(destination + (y - ctx->buf_area->y1) * stride + clip.x1 - ctx->buf_area->x1,
             source + (y + offset) * 480 + clip.x1,
             lv_area_get_width(&clip) * sizeof(lv_color_t));
    }
    return;
  }
  // Dvě souvislé kopie na řádek, bez alfa prolínání či vektorového renderu.
  for (int y = clip.y1; y <= clip.y2; ++y) {
    for (int part = 0; part < 2; ++part) {
      const int first = max(static_cast<int>(clip.x1), part == 0 ? 0 : split);
      const int last = min(static_cast<int>(clip.x2), part == 0 ? split - 1 : 479);
      if (first > last) continue;
      const bool old = pageSlideDirection < 0 ? part == 0 : part == 1;
      const int offset = pageSlideDirection < 0
          ? (old ? distance : distance - 480)
          : (old ? -distance : 480 - distance);
      const lv_color_t *source = old ? pageSlideOld : pageSlideNew;
      memcpy(destination + (y - ctx->buf_area->y1) * stride + first - ctx->buf_area->x1,
             source + y * 480 + first + offset,
             (last - first + 1) * sizeof(lv_color_t));
    }
  }
}

void slidePages(void *, int32_t distance) {
  pageSlideDistance = distance;
  if (pageSlideOverlay) lv_obj_invalidate(pageSlideOverlay);
}

void finishPageSlide(lv_anim_t *) {
  if (pageSlideOverlay) lv_obj_del(pageSlideOverlay);
  pageSlideOverlay = nullptr;
  heap_caps_free(pageSlideOld);
  heap_caps_free(pageSlideNew);
  pageSlideOld = pageSlideNew = nullptr;
  pageSlidePreparing = false;
  pageSlideActive = false;
  chmiRadarServiceHoldPlayback(false);
  lv_timer_set_period(lv_disp_get_default()->refr_timer, LV_DISP_DEF_REFR_PERIOD);
  displayDriverSetPartialRefresh(partialLayoutEnabled(),
                                 partialLayoutEnabled());
}

bool beginPageSlide(int8_t direction, bool vertical) {
  constexpr size_t bytes = 480U * 480U * sizeof(lv_color_t);
  if (animatedScreenTransitions) {
    pageSlideOld = static_cast<lv_color_t *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    pageSlideNew = static_cast<lv_color_t *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  }
  lv_img_dsc_t snapshot = {};
  const bool canSlide = pageSlideOld && pageSlideNew &&
      lv_snapshot_take_to_buf(lv_scr_act(), LV_IMG_CF_TRUE_COLOR,
                              &snapshot, pageSlideOld, bytes) == LV_RES_OK;
  pageSlideActive = canSlide;
  chmiRadarServiceHoldPlayback(canSlide);
  lv_timer_set_period(lv_disp_get_default()->refr_timer, 16);
  pageSlideDirection = direction > 0 ? 1 : -1;
  pageSlideVertical = vertical;
  displayDriverSetPartialRefresh(false);
  return canSlide;

}

void completePageSlidePreparation(bool canSlide) {
  if (!canSlide) {
    finishPageSlide(nullptr);
    return;
  }
  pageSlidePreparing = true;
  pageSlideDistance = 0;
  pageSlidePrepareAt = millis();
  pageSlideOverlay = lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(pageSlideOverlay);
  lv_obj_set_size(pageSlideOverlay, 480, 480);
  lv_obj_set_pos(pageSlideOverlay, 0, 0);
  // Celou plochu vyplní vlastní kopie; obecné vyplnění pozadí by ji
  // zbytečně zapisovalo do PSRAM podruhé. COVER_CHECK přesto zakryje scénu.
  lv_obj_set_style_bg_opa(pageSlideOverlay, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(pageSlideOverlay, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(pageSlideOverlay, drawPageSlide, LV_EVENT_ALL, nullptr);
}

void setRadarVisible(bool visible, int8_t direction = -1) {
  if (visible && !radarFeatureAvailable) return;
  if (radarVisible == visible || settingsVisible || pageSlideActive) return;
  const bool canSlide = beginPageSlide(direction, false);
  radarVisible = visible;
  if (visible) {
    forecastDialSetVisible(false);
    // Při návratu na radar neodkrývejte snímek, který zůstal v canvasu z
    // předchozího cyklu. Canvas znovu zobrazí až první snapshot nové animace.
    lv_obj_add_flag(radarCanvas, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(radarProgressBar, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(radarStatusLabel, englishLanguage() ? "LOADING RADAR" : "NAČÍTÁNÍ RADARU");
    lv_obj_clear_flag(radarStatusLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(radarPage);
  } else {
    lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(dashboardContent);
    forecastDialSetVisible(activeClockStyle == CLOCK_STYLE_FORECAST);
  }
  if (radarVisibilityCallback != nullptr) radarVisibilityCallback(visible);
  completePageSlidePreparation(canSlide);
}

void preparePageSlide() {
  if (!pageSlideActive) return;
  if (!pageSlidePreparing) {
    constexpr uint32_t durationMs = 500;
    const uint32_t elapsed = millis() - pageSlideStartedAt;
    if (elapsed >= durationMs) {
      finishPageSlide(nullptr);
      return;
    }
    const float progress = static_cast<float>(elapsed) / durationMs;
    const float eased = progress * progress * (3.0f - 2.0f * progress);
    const int32_t distance = static_cast<int32_t>(std::round(480.0f * eased));
    if (distance != pageSlideDistance) slidePages(nullptr, distance);
    return;
  }
  if (radarVisible && lv_obj_has_flag(radarCanvas, LV_OBJ_FLAG_HIDDEN)) {
    if (millis() - pageSlidePrepareAt < 120) return;
    // Do not freeze navigation waiting for network work. Reveal the loading
    // page; the radar worker will supply its first frame independently.
    finishPageSlide(nullptr);
    return;
  }
  lv_obj_add_flag(pageSlideOverlay, LV_OBJ_FLAG_HIDDEN);
  lv_img_dsc_t snapshot = {};
  const bool captured = lv_snapshot_take_to_buf(
      lv_scr_act(), LV_IMG_CF_TRUE_COLOR, &snapshot, pageSlideNew,
      480U * 480U * sizeof(lv_color_t)) == LV_RES_OK;
  if (!captured) {
    finishPageSlide(nullptr);
    return;
  }
  pageSlidePreparing = false;
  lv_obj_clear_flag(pageSlideOverlay, LV_OBJ_FLAG_HIDDEN);
  // LVGL 8 sdílí čas posledního animačního průchodu. Při aktivní liště
  // radaru by první krok zahrnul i nákladné pořízení snapshotů. Vlastní
  // začátek až po zachycení snímků zaručí celou délku přechodu.
  pageSlideStartedAt = millis();
}

void setObjectVisible(lv_obj_t *object, bool visible) {
  if (visible) {
    lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
  }
}

const char *roomIconGlyph(const char *icon) {
  if (strcmp(icon, "home") == 0) return "\xEF\x80\x95";         // U+F015
  if (strcmp(icon, "living-room") == 0) return "\xEF\x92\xB8";  // U+F4B8
  if (strcmp(icon, "kitchen") == 0) return "\xEF\x8B\xA7";      // U+F2E7
  if (strcmp(icon, "none") == 0 || strcmp(icon, "weather") == 0) return "";
  return "\xEF\x88\xB6";  // U+F236
}

void normalizeMicroSign(char *text) {
  if (text == nullptr) return;
  for (size_t index = 0; text[index] != '\0'; ++index) {
    if (static_cast<uint8_t>(text[index]) == 0xCE &&
        static_cast<uint8_t>(text[index + 1]) == 0xBC) {
      // Řecké malé mí U+03BC nahraďte znakem mikro U+00B5, který obsahují
      // dashboardové fonty. Oba znaky mají v UTF-8 stejnou délku.
      text[index] = static_cast<char>(0xC2);
      text[index + 1] = static_cast<char>(0xB5);
      ++index;
    }
  }
}

void ensureWeatherAnimationDecoders() {
  if (!weatherAnimationAvailable || !animatedWeatherIconsEnabled ||
      weatherAnimationKey[0] == '\0') {
    return;
  }
  auto updateDecoder = [](lv_obj_t *&decoder, char *decoderKey,
                          size_t decoderKeySize, bool used, lv_coord_t x) {
    if (used) {
      if (strcmp(decoderKey, weatherAnimationKey) != 0) {
        lv_gif_set_src(decoder, &weatherAnimationSource);
        strlcpy(decoderKey, weatherAnimationKey, decoderKeySize);
      }
      return;
    }
    if (decoderKey[0] == '\0') return;

    // Skrytí LVGL GIF objektu nezastaví jeho timer. Objekt proto před
    // uvolněním starého assetu zrušíme a vytvoříme znovu bez zdroje.
    lv_obj_t *parent = lv_obj_get_parent(decoder);
    lv_obj_del(decoder);
    decoder = lv_gif_create(parent);
    addForegroundShadow(decoder);
    alignCenter(decoder, analogLayoutEnabled() ? 0 : x,
                analogLayoutEnabled() ? -70 : 107);
    lv_obj_add_flag(decoder, LV_OBJ_FLAG_HIDDEN);
    decoderKey[0] = '\0';
  };

  updateDecoder(weatherAnimation, leftWeatherDecoderKey,
                sizeof(leftWeatherDecoderKey), outsideUsesWeatherIcon, -142);
  updateDecoder(roomWeatherAnimation, rightWeatherDecoderKey,
                sizeof(rightWeatherDecoderKey), roomUsesWeatherIcon, 142);
}

lv_color_t configuredColor(uint32_t color) {
  // LVGL 8.3 rozbaluje LV_COLOR_MAKE do makra, jehož argumenty nejsou
  // uzávorkované. Bitové výrazy by se proto kvůli prioritě operátorů
  // vyhodnotily chybně. Kanály nejdřív materializujeme do samostatných hodnot.
  const uint8_t red = static_cast<uint8_t>((color >> 16) & 0xFF);
  const uint8_t green = static_cast<uint8_t>((color >> 8) & 0xFF);
  const uint8_t blue = static_cast<uint8_t>(color & 0xFF);
  return LV_COLOR_MAKE(red, green, blue);
}

lv_color_t analogTone(float intensity = 1.0f) {
  intensity = constrain(intensity, 0.0f, 1.0f);
  const uint8_t red = static_cast<uint8_t>(
      ((analogToneColor >> 16) & 0xFF) * intensity);
  const uint8_t green = static_cast<uint8_t>(
      ((analogToneColor >> 8) & 0xFF) * intensity);
  const uint8_t blue =
      static_cast<uint8_t>((analogToneColor & 0xFF) * intensity);
  return lv_color_make(red, green, blue);
}

lv_color_t analogHandTone(float intensity = 1.0f) {
  intensity = constrain(intensity, 0.0f, 1.0f);
  const uint8_t red = static_cast<uint8_t>(
      ((analogHandToneColor >> 16) & 0xFF) * intensity);
  const uint8_t green = static_cast<uint8_t>(
      ((analogHandToneColor >> 8) & 0xFF) * intensity);
  const uint8_t blue = static_cast<uint8_t>(
      (analogHandToneColor & 0xFF) * intensity);
  return lv_color_make(red, green, blue);
}

lv_color_t analogHighlight(uint32_t tone) {
  // Světlá výplň zachovává odstín: přibližně 65 % barvy a 35 % bílé.
  return lv_color_mix(configuredColor(tone), lv_color_white(), 166);
}

lv_point_t analogPoint(const lv_point_t &center, float angleDegrees,
                       float radius) {
  const float radians = angleDegrees * ANALOG_PI / 180.0f;
  return {
      static_cast<lv_coord_t>(center.x +
                              std::round(std::sin(radians) * radius)),
      static_cast<lv_coord_t>(center.y -
                              std::round(std::cos(radians) * radius)),
  };
}

struct AnalogDrawTarget {
  lv_draw_ctx_t *context;
  lv_obj_t *canvas;
};

void drawAnalogLineShadow(const AnalogDrawTarget &target,
                          const lv_point_t &from, const lv_point_t &to,
                          lv_coord_t width, lv_opa_t opacity = LV_OPA_COVER) {
  if (!backgroundShadowOpacity()) return;
  lv_draw_line_dsc_t shadow;
  lv_draw_line_dsc_init(&shadow);
  shadow.color = lv_color_black();
  shadow.width = width + 2 * backgroundShadowSpread();
  shadow.opa = backgroundShadowOpacity() * opacity / 255;
  shadow.round_start = shadow.round_end = true;
  const lv_point_t a = {static_cast<lv_coord_t>(from.x + backgroundShadowSize()), static_cast<lv_coord_t>(from.y + backgroundShadowSize())};
  const lv_point_t b = {static_cast<lv_coord_t>(to.x + backgroundShadowSize()), static_cast<lv_coord_t>(to.y + backgroundShadowSize())};
  if (target.canvas) { const lv_point_t points[] = {a, b}; lv_canvas_draw_line(target.canvas, points, 2, &shadow); }
  else lv_draw_line(target.context, &shadow, &a, &b);
}

void drawAnalogLine(const AnalogDrawTarget &target, const lv_point_t &from,
                    const lv_point_t &to, lv_color_t color, lv_coord_t width,
                    lv_opa_t opacity = LV_OPA_COVER, bool castShadow = true) {
  lv_draw_line_dsc_t descriptor;
  lv_draw_line_dsc_init(&descriptor);
  descriptor.color = color;
  descriptor.width = width;
  descriptor.opa = opacity;
  descriptor.round_start = true;
  descriptor.round_end = true;
  if (castShadow) drawAnalogLineShadow(target, from, to, width, opacity);
  if (target.canvas != nullptr) {
    const lv_point_t points[] = {from, to};
    lv_canvas_draw_line(target.canvas, points, 2, &descriptor);
  } else {
    lv_draw_line(target.context, &descriptor, &from, &to);
  }
}

void drawAnalogCircle(const AnalogDrawTarget &target,
                      const lv_point_t &center,
                      lv_coord_t radius, lv_color_t color,
                      lv_opa_t opacity = LV_OPA_COVER) {
  lv_draw_rect_dsc_t descriptor;
  lv_draw_rect_dsc_init(&descriptor);
  descriptor.radius = LV_RADIUS_CIRCLE;
  descriptor.bg_color = color;
  descriptor.bg_opa = opacity;
  descriptor.border_width = 0;
  lv_area_t area = {
      static_cast<lv_coord_t>(center.x - radius),
      static_cast<lv_coord_t>(center.y - radius),
      static_cast<lv_coord_t>(center.x + radius),
      static_cast<lv_coord_t>(center.y + radius),
  };
  if (target.canvas != nullptr) {
    lv_canvas_draw_rect(target.canvas, area.x1, area.y1,
                        lv_area_get_width(&area), lv_area_get_height(&area),
                        &descriptor);
  } else {
    lv_draw_rect(target.context, &descriptor, &area);
  }
}

void drawAnalogArc(const AnalogDrawTarget &target, const lv_point_t &center,
                   uint16_t radius, lv_color_t color, lv_coord_t width,
                   lv_opa_t opacity = LV_OPA_COVER) {
  lv_draw_arc_dsc_t descriptor;
  lv_draw_arc_dsc_init(&descriptor);
  descriptor.color = color;
  descriptor.width = width;
  descriptor.opa = opacity;
  descriptor.rounded = true;
  if (target.canvas != nullptr) {
    lv_canvas_draw_arc(target.canvas, center.x, center.y, radius, 0, 360,
                       &descriptor);
  } else {
    lv_draw_arc(target.context, &descriptor, &center, radius, 0, 360);
  }
}

void drawAnalogArcSegment(const AnalogDrawTarget &target,
                          const lv_point_t &center, uint16_t radius,
                          float startAngleDegrees, float endAngleDegrees,
                          lv_color_t color, lv_coord_t width,
                          lv_opa_t opacity = LV_OPA_COVER) {
  const auto lvglAngle = [](float analogAngle) -> uint16_t {
    int angle = static_cast<int>(std::round(analogAngle - 90.0f)) % 360;
    if (angle < 0) angle += 360;
    return static_cast<uint16_t>(angle);
  };
  lv_draw_arc_dsc_t descriptor;
  lv_draw_arc_dsc_init(&descriptor);
  descriptor.color = color;
  descriptor.width = width;
  descriptor.opa = opacity;
  descriptor.rounded = true;
  const uint16_t startAngle = lvglAngle(startAngleDegrees);
  const uint16_t endAngle = lvglAngle(endAngleDegrees);
  if (target.canvas != nullptr) {
    lv_canvas_draw_arc(target.canvas, center.x, center.y, radius, startAngle,
                       endAngle, &descriptor);
  } else {
    lv_draw_arc(target.context, &descriptor, &center, radius, startAngle,
                endAngle);
  }
}

void drawAnalogRadialLine(const AnalogDrawTarget &target,
                          const lv_point_t &center, float angleDegrees,
                          float innerRadius, float outerRadius,
                          lv_color_t color, lv_coord_t width,
                          lv_opa_t opacity = LV_OPA_COVER, bool castShadow = true) {
  const lv_point_t from = analogPoint(center, angleDegrees, innerRadius);
  const lv_point_t to = analogPoint(center, angleDegrees, outerRadius);
  drawAnalogLine(target, from, to, color, width, opacity, castShadow);
}

void drawAnalogHand(const AnalogDrawTarget &target, const lv_point_t &center,
                    float angleDegrees, float rearLength, float frontLength,
                    lv_coord_t outlineWidth, lv_coord_t edgeWidth,
                    lv_coord_t coreWidth) {
  const lv_coord_t outlineSideOffset =
      max(static_cast<lv_coord_t>(3),
          static_cast<lv_coord_t>(edgeWidth / 2 - 1));
  const float effectiveRearLength =
      rearLength + (analogOutlineHandsEnabled ? outlineSideOffset : 0);
  const lv_point_t from =
      analogPoint(center, angleDegrees + 180.0f, effectiveRearLength);
  const lv_point_t to = analogPoint(center, angleDegrees, frontLength);
  const lv_color_t outline = redNightVisualEnabled()
                                 ? lv_color_make(48, 0, 0)
                                 : lv_color_make(4, 14, 24);
  const lv_color_t edge = redNightVisualEnabled()
                              ? COLOR_ERROR
                              : analogHandTone(0.88f);
  const lv_color_t core = redNightVisualEnabled()
                              ? lv_color_make(255, 112, 112)
                              : (analogTintedHandsEnabled ? analogHighlight(analogHandToneColor)
                                                               : lv_color_make(246, 250, 252));
  if (analogOutlineHandsEnabled) {
    const lv_color_t outlineColor =
        redNightVisualEnabled() ? COLOR_ERROR : analogHandTone();
    const lv_coord_t sideOffset = outlineSideOffset;
    const lv_point_t leftFrom =
        analogPoint(from, angleDegrees - 90.0f, sideOffset);
    const lv_point_t leftTo =
        analogPoint(to, angleDegrees - 90.0f, sideOffset);
    const lv_point_t rightFrom =
        analogPoint(from, angleDegrees + 90.0f, sideOffset);
    const lv_point_t rightTo =
        analogPoint(to, angleDegrees + 90.0f, sideOffset);

    // Draw the complete shadow first, then the complete hand. A shadow must
    // never land on an edge/core that has already been painted.
    drawAnalogLineShadow(target, leftFrom, leftTo, 4);
    drawAnalogLineShadow(target, rightFrom, rightTo, 4);
    drawAnalogLineShadow(target, leftFrom, rightFrom, 4);
    if (target.context && backgroundShadowOpacity()) {
      const lv_point_t shadowTip = {static_cast<lv_coord_t>(to.x + backgroundShadowSize()), static_cast<lv_coord_t>(to.y + backgroundShadowSize())};
      drawAnalogArcSegment(target, shadowTip, sideOffset, angleDegrees - 90.0f,
                           angleDegrees + 90.0f, lv_color_black(), 4 + 2 * backgroundShadowSpread(), backgroundShadowOpacity());
    }
    drawAnalogLine(target, leftFrom, leftTo, outlineColor, 4, LV_OPA_COVER, false);
    drawAnalogLine(target, rightFrom, rightTo, outlineColor, 4, LV_OPA_COVER, false);
    drawAnalogArcSegment(target, to, sideOffset, angleDegrees - 90.0f,
                         angleDegrees + 90.0f, outlineColor, 4);
    drawAnalogLine(target, leftFrom, rightFrom, outlineColor, 4, LV_OPA_COVER, false);
    return;
  }
  drawAnalogLine(target, from, to, outline, outlineWidth);
  drawAnalogLine(target, from, to, edge, edgeWidth, LV_OPA_COVER, false);
  drawAnalogLine(target, from, to, core, coreWidth, LV_OPA_COVER, false);
}

void renderAnalogDial(const AnalogDrawTarget &target,
                      const lv_point_t &center) {
  const bool redNight = redNightVisualEnabled();
  const lv_color_t cyan = redNight ? COLOR_ERROR : analogTone();
  const lv_color_t amber =
      redNight ? COLOR_ERROR : configuredColor(analogCardinalAccentColor);
  const lv_color_t markerCore =
      redNight ? lv_color_make(255, 112, 112)
               : (analogTintedDialEnabled ? analogHighlight(analogToneColor) : COLOR_TEXT);
  const lv_color_t markerEdge = redNight ? COLOR_ERROR : analogTone(0.75f);

  if (!backgroundVisible()) {
    drawAnalogCircle(target, center, 239,
                     redNight ? lv_color_make(10, 0, 0)
                              : configuredColor(analogBackgroundColor == 0x000A14 ? 0x000710 : analogBackgroundColor));
    drawAnalogCircle(target, center, 216,
                     redNight ? lv_color_make(15, 0, 0)
                              : configuredColor(analogBackgroundColor));
  }
  drawAnalogArc(target, center, 239,
                redNight ? lv_color_make(58, 14, 14)
                         : lv_color_make(17, 35, 52),
                6);
  drawAnalogArc(target, center, ANALOG_RING_RADIUS, cyan, 3,
                redNight ? LV_OPA_70 : LV_OPA_COVER);

  for (int minute = 0; minute < 60; ++minute) {
    if (minute % 5 == 0) continue;
    drawAnalogRadialLine(target, center, minute * 6.0f, 225.0f, 232.0f,
                         markerCore, 2, redNight ? LV_OPA_60 : LV_OPA_80);
  }

  for (int hour = 0; hour < 12; ++hour) {
    const float angle = hour * 30.0f;
    drawAnalogRadialLine(target, center, angle, 206.0f, 232.0f,
                         lv_color_make(2, 15, 27), 15);
    drawAnalogRadialLine(target, center, angle, 206.0f, 232.0f,
                         markerEdge, 11, LV_OPA_COVER, false);
    drawAnalogRadialLine(target, center, angle, 207.0f, 231.0f,
                         markerCore, 7, LV_OPA_COVER, false);
  }

  if (analogCardinalAccentsEnabled) {
    // Čtyři shodné akcenty vznikají ze stejného úhlového rozsahu. Nejde o
    // samostatně odhadnuté souřadnice, takže jsou na 12/3/6/9 stejně dlouhé.
    for (int cardinal = 0; cardinal < 4; ++cardinal) {
      const float centerAngle = cardinal * 90.0f;
      const lv_point_t from =
          analogPoint(center, centerAngle - 5.0f, ANALOG_RING_RADIUS);
      const lv_point_t to =
          analogPoint(center, centerAngle + 5.0f, ANALOG_RING_RADIUS);
      drawAnalogLine(target, from, to, amber, 7);
    }
  }

  if (analogClockOnly()) return;
  drawAnalogLine(target,
                 {static_cast<lv_coord_t>(center.x - 38),
                  static_cast<lv_coord_t>(center.y - 151)},
                 {static_cast<lv_coord_t>(center.x + 38),
                  static_cast<lv_coord_t>(center.y - 151)},
                 cyan, 2, LV_OPA_80);
  drawAnalogLine(target,
                 {static_cast<lv_coord_t>(center.x - 38),
                  static_cast<lv_coord_t>(center.y - 112)},
                 {static_cast<lv_coord_t>(center.x + 38),
                  static_cast<lv_coord_t>(center.y - 112)},
                 cyan, 2, LV_OPA_80);
}

void drawCachedAnalogDial(lv_draw_ctx_t *drawContext,
                          const lv_area_t &coordinates) {
  if (analogDialCache.rowOffsets == nullptr ||
      analogDialCache.runs == nullptr) {
    const lv_point_t center = {
        static_cast<lv_coord_t>(coordinates.x1 + ANALOG_CENTER_X),
        static_cast<lv_coord_t>(coordinates.y1 + ANALOG_CENTER_Y),
    };
    renderAnalogDial({drawContext, nullptr}, center);
    return;
  }

  lv_area_t clipped;
  if (!_lv_area_intersect(&clipped, drawContext->clip_area, &coordinates))
    return;
  const lv_coord_t stride = lv_area_get_width(drawContext->buf_area);
  auto *destination = static_cast<lv_color_t *>(drawContext->buf);

  for (lv_coord_t y = clipped.y1; y <= clipped.y2; ++y) {
    const uint16_t sourceY = static_cast<uint16_t>(y - coordinates.y1);
    const uint16_t wantedStart =
        static_cast<uint16_t>(clipped.x1 - coordinates.x1);
    const uint16_t wantedEnd =
        static_cast<uint16_t>(clipped.x2 - coordinates.x1);
    uint16_t runStart = 0;
    for (uint32_t runIndex = analogDialCache.rowOffsets[sourceY];
         runIndex < analogDialCache.rowOffsets[sourceY + 1]; ++runIndex) {
      const AnalogDialRun &run = analogDialCache.runs[runIndex];
      const uint16_t runEnd = runStart + run.length - 1;
      if (run.opacity && runEnd >= wantedStart && runStart <= wantedEnd) {
        const uint16_t copyStart = max(runStart, wantedStart);
        const uint16_t copyEnd = min(runEnd, wantedEnd);
        lv_color_t *row = destination +
            (y - drawContext->buf_area->y1) * stride -
            drawContext->buf_area->x1;
        for (uint16_t x = copyStart; x <= copyEnd; ++x)
          row[coordinates.x1 + x] = run.opacity == LV_OPA_COVER ? run.color :
              lv_color_mix(run.color, row[coordinates.x1 + x], run.opacity);
      }
      runStart = runEnd + 1;
      if (runStart > wantedEnd) break;
    }
  }
}

void drawAnalogDialEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN) return;
  lv_area_t coordinates;
  lv_obj_get_coords(lv_event_get_target(event), &coordinates);
  drawCachedAnalogDial(lv_event_get_draw_ctx(event), coordinates);
}

void drawAnalogHandsEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN) return;
  int hour = 0;
  int minute = 0;
  if (sscanf(displayedTimeText, "%d:%d", &hour, &minute) != 2) return;

  lv_draw_ctx_t *drawContext = lv_event_get_draw_ctx(event);
  lv_area_t coordinates;
  lv_obj_get_coords(lv_event_get_target(event), &coordinates);
  const lv_point_t center = {
      static_cast<lv_coord_t>(coordinates.x1 + ANALOG_CENTER_X),
      static_cast<lv_coord_t>(coordinates.y1 + ANALOG_CENTER_Y),
  };
  const uint8_t second = displayedSecond > 59 ? 0 : displayedSecond;
  const float hourAngle =
      (hour % 12) * 30.0f + minute * 0.5f + second / 120.0f;
  const float minuteAngle = minute * 6.0f + second * 0.1f;
  const float secondAngle = second * 6.0f;
  const AnalogDrawTarget target = {drawContext, nullptr};

  // Ručičky se kreslí až nad texty. Delší provedení záměrně překrývá údaje,
  // stejně jako skutečné ručičky nad potištěným ciferníkem.
  drawAnalogHand(target, center, hourAngle, 16.0f, 145.0f, 21, 15, 9);
  drawAnalogHand(target, center, minuteAngle, 20.0f, 178.0f, 17, 12, 7);

  const lv_point_t secondFrom = analogPoint(center, secondAngle + 180.0f, 34.0f);
  const lv_point_t secondTo = analogPoint(center, secondAngle, 192.0f);
  drawAnalogLine(target, secondFrom, secondTo,
                 redNightVisualEnabled() ? COLOR_ERROR : analogHandTone(),
                 3);

  drawAnalogCircle(target, center, 18,
                   redNightVisualEnabled() ? lv_color_make(48, 0, 0)
                                           : lv_color_make(3, 16, 27));
  drawAnalogCircle(target, center, 13,
                   redNightVisualEnabled() ? COLOR_ERROR
                                           : analogHandTone(0.9f));
  drawAnalogCircle(target, center, 8,
                   redNightVisualEnabled() ? lv_color_make(255, 112, 112)
                                           : (analogOutlineHandsEnabled || !analogTintedHandsEnabled
                                                  ? COLOR_TEXT
                                                  : analogHighlight(analogHandToneColor)));
  drawAnalogCircle(target, center, 4,
                   redNightVisualEnabled() ? lv_color_make(62, 0, 0)
                                           : lv_color_make(0, 35, 50));
}

lv_obj_t *makeAnalogLayer(lv_obj_t *parent, lv_event_cb_t drawCallback) {
  lv_obj_t *layer = lv_obj_create(parent);
  lv_obj_set_size(layer, 480, 480);
  lv_obj_set_pos(layer, 0, 0);
  lv_obj_set_style_bg_opa(layer, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(layer, 0, 0);
  lv_obj_set_style_pad_all(layer, 0, 0);
  lv_obj_set_style_radius(layer, 0, 0);
  lv_obj_clear_flag(layer, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(layer, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(layer, drawCallback, LV_EVENT_DRAW_MAIN, nullptr);
  return layer;
}

void clearAnalogDialCache() {
  if (analogDialCache.rowOffsets != nullptr)
    heap_caps_free(analogDialCache.rowOffsets);
  if (analogDialCache.runs != nullptr)
    heap_caps_free(analogDialCache.runs);
  analogDialCache = {};
}

bool rebuildAnalogDialCache() {
  if (!analogLayoutEnabled() || clockDashboardRadarVisible()) return true;
  const uint32_t state[] = {uint32_t(analogTintedDialEnabled), analogToneColor, analogCardinalAccentColor,
      (!backgroundVisible() && !redNightVisualEnabled()) ? analogBackgroundColor : 0U,
      uint32_t(analogCardinalAccentsEnabled), uint32_t(redNightVisualEnabled()),
      uint32_t(backgroundVisible()), uint32_t(analogClockOnly()), uint32_t(backgroundShadowOpacity()),
      uint32_t(backgroundShadowSize()), uint32_t(backgroundShadowSpread())};
  const uint32_t key = shadowHash(2166136261U, state, sizeof(state));
  if (analogDialCache.runs && analogDialCache.key == key) return true;
  clearAnalogDialCache();
  // Rasterize in short RGBA strips: never allocate a full-screen scratch image.
  constexpr size_t STRIP_HEIGHT = 16, PIXEL_BYTES = LV_IMG_PX_SIZE_ALPHA_BYTE;
  constexpr size_t CACHE_LIMIT = 128U * 1024U;
  auto *pixels = static_cast<uint8_t *>(heap_caps_malloc(480 * STRIP_HEIGHT * PIXEL_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!pixels) return false;
  lv_obj_t *canvas = lv_canvas_create(nullptr);
  if (!canvas) { heap_caps_free(pixels); return false; }
  lv_canvas_set_buffer(canvas, pixels, 480, STRIP_HEIGHT, LV_IMG_CF_TRUE_COLOR_ALPHA);
  const bool transparent = backgroundVisible();
  auto raster = [&](int y) {
    memset(pixels, 0, 480 * STRIP_HEIGHT * PIXEL_BYTES);
    if (!transparent) lv_canvas_fill_bg(canvas, COLOR_BACKGROUND, LV_OPA_COVER);
    renderAnalogDial({nullptr, canvas}, {ANALOG_CENTER_X, static_cast<lv_coord_t>(ANALOG_CENTER_Y-y)});
  };
  auto same = [&](size_t a, size_t b) {
    return !memcmp(pixels + a * PIXEL_BYTES, pixels + b * PIXEL_BYTES, PIXEL_BYTES);
  };
  uint32_t count = 0;
  for (int y = 0; y < 480; y += STRIP_HEIGHT) {
    raster(y);
    for (size_t row=0; row<STRIP_HEIGHT; ++row) {
      ++count;
      for (size_t x=1; x<480; ++x) if (!same(row*480+x,row*480+x-1)) ++count;
    }
  }
  const size_t offsetsBytes = 481 * sizeof(uint32_t);
  uint32_t *offsets = nullptr; AnalogDialRun *runs = nullptr;
  if (offsetsBytes + count * sizeof(AnalogDialRun) <= CACHE_LIMIT) {
    offsets = static_cast<uint32_t *>(heap_caps_malloc(offsetsBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    runs = static_cast<AnalogDialRun *>(heap_caps_malloc(count * sizeof(AnalogDialRun), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  }
  if (!offsets || !runs) {
    heap_caps_free(offsets); heap_caps_free(runs); lv_obj_del(canvas); heap_caps_free(pixels); return false;
  }
  uint32_t index = 0;
  for (int y=0; y<480; y+=STRIP_HEIGHT) {
    raster(y);
    for (size_t row=0; row<STRIP_HEIGHT; ++row) {
      offsets[y+row] = index;
      uint16_t start=0;
      for (uint16_t x=1; x<=480; ++x) if (x==480 || !same(row*480+x,row*480+start)) {
        const uint8_t *pixel = pixels + (row*480+start)*PIXEL_BYTES;
        lv_color_t color; memcpy(&color, pixel, sizeof(color));
        runs[index++] = {static_cast<uint16_t>(x-start), color, pixel[sizeof(lv_color_t)]};
        start=x;
      }
    }
  }
  offsets[480] = index;
  lv_obj_del(canvas); heap_caps_free(pixels);
  analogDialCache.rowOffsets=offsets; analogDialCache.runs=runs;
  analogDialCache.runCount=index; analogDialCache.key=key;
  return true;
}

bool analogHandAnglesForSecond(uint8_t second, float &hourAngle,
                               float &minuteAngle, float &secondAngle) {
  int hour = 0;
  int minute = 0;
  if (sscanf(displayedTimeText, "%d:%d", &hour, &minute) != 2) return false;
  if (second > 59) second = 0;
  hourAngle = (hour % 12) * 30.0f + minute * 0.5f + second / 120.0f;
  minuteAngle = minute * 6.0f + second * 0.1f;
  secondAngle = second * 6.0f;
  return true;
}

bool analogHandAngles(float &hourAngle, float &minuteAngle,
                      float &secondAngle) {
  return analogHandAnglesForSecond(displayedSecond, hourAngle, minuteAngle,
                                   secondAngle);
}

bool analogHandGeometryChanged(float oldAngle, float newAngle,
                               float rearLength, float frontLength,
                               lv_coord_t edgeWidth) {
  const lv_point_t center = {0, 0};
  const lv_coord_t sideOffset =
      max(static_cast<lv_coord_t>(3),
          static_cast<lv_coord_t>(edgeWidth / 2 - 1));
  const float effectiveRearLength =
      rearLength + (analogOutlineHandsEnabled ? sideOffset : 0);
  const lv_point_t oldFrom =
      analogPoint(center, oldAngle + 180.0f, effectiveRearLength);
  const lv_point_t oldTo = analogPoint(center, oldAngle, frontLength);
  const lv_point_t newFrom =
      analogPoint(center, newAngle + 180.0f, effectiveRearLength);
  const lv_point_t newTo = analogPoint(center, newAngle, frontLength);
  if (oldFrom.x != newFrom.x || oldFrom.y != newFrom.y ||
      oldTo.x != newTo.x || oldTo.y != newTo.y) {
    return true;
  }
  if (!analogOutlineHandsEnabled) return false;

  const lv_point_t oldLeftFrom =
      analogPoint(oldFrom, oldAngle - 90.0f, sideOffset);
  const lv_point_t oldLeftTo =
      analogPoint(oldTo, oldAngle - 90.0f, sideOffset);
  const lv_point_t oldRightFrom =
      analogPoint(oldFrom, oldAngle + 90.0f, sideOffset);
  const lv_point_t oldRightTo =
      analogPoint(oldTo, oldAngle + 90.0f, sideOffset);
  const lv_point_t newLeftFrom =
      analogPoint(newFrom, newAngle - 90.0f, sideOffset);
  const lv_point_t newLeftTo =
      analogPoint(newTo, newAngle - 90.0f, sideOffset);
  const lv_point_t newRightFrom =
      analogPoint(newFrom, newAngle + 90.0f, sideOffset);
  const lv_point_t newRightTo =
      analogPoint(newTo, newAngle + 90.0f, sideOffset);
  return oldLeftFrom.x != newLeftFrom.x || oldLeftFrom.y != newLeftFrom.y ||
         oldLeftTo.x != newLeftTo.x || oldLeftTo.y != newLeftTo.y ||
         oldRightFrom.x != newRightFrom.x ||
         oldRightFrom.y != newRightFrom.y || oldRightTo.x != newRightTo.x ||
         oldRightTo.y != newRightTo.y ||
         static_cast<int>(std::round(oldAngle)) !=
             static_cast<int>(std::round(newAngle));
}

void invalidateAnalogHandArea(float angle, float rearLength,
                              float frontLength, lv_coord_t width) {
  if (!analogLayoutEnabled() || analogHandsLayer == nullptr) return;
  lv_area_t coordinates;
  lv_obj_get_coords(analogHandsLayer, &coordinates);
  const lv_point_t center = {
      static_cast<lv_coord_t>(coordinates.x1 + ANALOG_CENTER_X),
      static_cast<lv_coord_t>(coordinates.y1 + ANALOG_CENTER_Y),
  };
  const lv_point_t from = analogPoint(center, angle + 180.0f, rearLength);
  const lv_point_t to = analogPoint(center, angle, frontLength);
  const lv_coord_t margin = width / 2 + 3 +
      (backgroundShadowOpacity() ? backgroundShadowSize() + backgroundShadowSpread() : 0);
  const float deltaX = static_cast<float>(to.x - from.x);
  const float deltaY = static_cast<float>(to.y - from.y);
  const bool splitAlongX = std::fabs(deltaX) >= std::fabs(deltaY);
  const float axisFrom = splitAlongX ? from.x : from.y;
  const float axisTo = splitAlongX ? to.x : to.y;
  const float otherFrom = splitAlongX ? from.y : from.x;
  const float otherTo = splitAlongX ? to.y : to.x;
  const float axisDelta = axisTo - axisFrom;
  const float otherDelta = otherTo - otherFrom;
  const lv_coord_t lineAxisMin = min(axisFrom, axisTo);
  const lv_coord_t lineAxisMax = max(axisFrom, axisTo);
  const lv_coord_t dirtyAxisMin = lineAxisMin - margin;
  const lv_coord_t dirtyAxisMax = lineAxisMax + margin;
  const lv_coord_t firstStrip =
      (dirtyAxisMin / ANALOG_HAND_INVALIDATION_STRIP) *
      ANALOG_HAND_INVALIDATION_STRIP;

  auto otherCoordinate = [&](float axis) {
    if (std::fabs(axisDelta) < 0.001f) return otherFrom;
    return otherFrom + (axis - axisFrom) * otherDelta / axisDelta;
  };

  for (lv_coord_t stripStart = firstStrip; stripStart <= dirtyAxisMax;
       stripStart += ANALOG_HAND_INVALIDATION_STRIP) {
    const lv_coord_t stripEnd =
        stripStart + ANALOG_HAND_INVALIDATION_STRIP - 1;
    const lv_coord_t areaAxisMin = max(dirtyAxisMin, stripStart);
    const lv_coord_t areaAxisMax = min(dirtyAxisMax, stripEnd);
    const float sampleAxisMin =
        constrain(static_cast<float>(areaAxisMin),
                  static_cast<float>(lineAxisMin),
                  static_cast<float>(lineAxisMax));
    const float sampleAxisMax =
        constrain(static_cast<float>(areaAxisMax),
                  static_cast<float>(lineAxisMin),
                  static_cast<float>(lineAxisMax));
    const float otherAtMin = otherCoordinate(sampleAxisMin);
    const float otherAtMax = otherCoordinate(sampleAxisMax);
    const lv_coord_t areaOtherMin = static_cast<lv_coord_t>(
        std::floor(min(otherAtMin, otherAtMax) - margin));
    const lv_coord_t areaOtherMax = static_cast<lv_coord_t>(
        std::ceil(max(otherAtMin, otherAtMax) + margin));

    lv_area_t area;
    if (splitAlongX) {
      area = {areaAxisMin, areaOtherMin, areaAxisMax, areaOtherMax};
    } else {
      area = {areaOtherMin, areaAxisMin, areaOtherMax, areaAxisMax};
    }
    lv_obj_invalidate_area(analogHandsLayer, &area);
  }
}

void invalidateAnalogHands(bool hourAndMinute = true,
                           bool second = true) {
  float hourAngle = 0.0f;
  float minuteAngle = 0.0f;
  float secondAngle = 0.0f;
  if (!analogHandAngles(hourAngle, minuteAngle, secondAngle)) return;
  if (hourAndMinute) {
    invalidateAnalogHandArea(hourAngle, 22.0f, 145.0f, 21);
    invalidateAnalogHandArea(minuteAngle, 25.0f, 178.0f, 17);
  }
  if (second) invalidateAnalogHandArea(secondAngle, 34.0f, 192.0f, 3);
}

void drawAnalogOutlinedLabelEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN_BEGIN ||
      !analogLayoutEnabled() || !analogValuesAboveHandsEnabled) {
    return;
  }

  lv_obj_t *label = lv_event_get_target(event);
  lv_draw_ctx_t *drawContext = lv_event_get_draw_ctx(event);
  lv_draw_label_dsc_t descriptor;
  lv_draw_label_dsc_init(&descriptor);
  lv_obj_init_draw_label_dsc(label, LV_PART_MAIN, &descriptor);
  descriptor.color = COLOR_BACKGROUND;
  descriptor.opa = LV_OPA_COVER;
  descriptor.flag = LV_TEXT_FLAG_FIT;

  lv_area_t coordinates;
  lv_obj_get_content_coords(label, &coordinates);
  static constexpr int8_t OFFSETS[][2] = {
      {-1, -1}, {0, -1}, {1, -1}, {-1, 0},
      {1, 0},   {-1, 1}, {0, 1},  {1, 1},
  };
  const char *text = lv_label_get_text(label);
  for (const auto &offset : OFFSETS) {
    lv_area_t outlineCoordinates = coordinates;
    lv_area_move(&outlineCoordinates, offset[0], offset[1]);
    lv_draw_label(drawContext, &descriptor, &outlineCoordinates, text, nullptr);
  }
}

void updateAnalogValueLayerOrder() {
  if (analogHandsLayer == nullptr) return;
  lv_obj_move_foreground(analogHandsLayer);
  if (!analogValuesAboveHandsEnabled) return;

  lv_obj_t *labels[] = {
      analogOutsideTitleLabel,
      analogOutsideValueLabel,
      analogOutsideDecimalLabel,
      analogOutsideUnitLabel,
      analogRoomTitleLabel,
      analogRoomValueLabel,
      analogRoomDecimalLabel,
      analogRoomUnitLabel,
      analogMetricATitleLabel,
      analogMetricAValueLabel,
      analogMetricAUnitLabel,
      analogMetricBTitleLabel,
      analogMetricBValueLabel,
      analogMetricBUnitLabel,
  };
  for (lv_obj_t *label : labels) lv_obj_move_foreground(label);
}

void createAnalogLayout(lv_obj_t *content) {
  analogDialLayer = makeAnalogLayer(content, drawAnalogDialEvent);
  lv_obj_move_background(analogDialLayer);
  rebuildAnalogDialCache();

  lv_obj_t *digitalOnly[] = {
      timeLabel, timePeriodLabel, outsideTitleLabel,   outsideIntegerLabel,
      outsideDecimalLabel, outsideUnitLabel,   roomTitleLabel,
      roomIntegerLabel,   roomDecimalLabel,    roomUnitLabel,
      outsideIconLabel,   co2TitleLabel,       co2ValueLabel,
      co2UnitLabel,       humidityTitleLabel,  humidityValueLabel,
      humidityUnitLabel,  roomWeatherImage,    weatherAnimation,
      roomWeatherAnimation, roomIconLabel,
  };
  if (analogLayoutEnabled()) {
    for (lv_obj_t *object : digitalOnly)
      lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
  }

  lv_obj_set_style_text_font(dateLabel, &clock_czech_20, 0);
  lv_obj_set_style_text_letter_space(dateLabel, 3, 0);
  alignCenter(dateLabel, 0, -132);

  analogOutsideTitleLabel = makeLabel(content, &clock_czech_20, COLOR_OUTSIDE);
  lv_obj_set_style_text_letter_space(analogOutsideTitleLabel, 1, 0);
  alignCenter(analogOutsideTitleLabel, -112, -8);
  analogOutsideValueLabel =
      makeLabel(content, &lv_font_montserrat_36, COLOR_OUTSIDE);
  analogOutsideDecimalLabel =
      makeLabel(content, &lv_font_montserrat_28, COLOR_OUTSIDE);
  analogOutsideUnitLabel =
      makeLabel(content, &clock_unit_28, COLOR_OUTSIDE);

  analogRoomTitleLabel = makeLabel(content, &clock_czech_20, COLOR_ROOM);
  lv_obj_set_style_text_letter_space(analogRoomTitleLabel, 1, 0);
  alignCenter(analogRoomTitleLabel, 112, -8);
  analogRoomValueLabel =
      makeLabel(content, &lv_font_montserrat_36, COLOR_ROOM);
  analogRoomDecimalLabel =
      makeLabel(content, &lv_font_montserrat_28, COLOR_ROOM);
  analogRoomUnitLabel = makeLabel(content, &clock_unit_28, COLOR_ROOM);

  analogMetricATitleLabel = makeLabel(content, &clock_czech_16, COLOR_AIR);
  analogMetricAValueLabel =
      makeLabel(content, &lv_font_montserrat_32, COLOR_AIR);
  analogMetricAUnitLabel = makeLabel(content, &clock_czech_16, COLOR_AIR);

  analogMetricBTitleLabel =
      makeLabel(content, &clock_czech_16, COLOR_HUMIDITY);
  analogMetricBValueLabel =
      makeLabel(content, &lv_font_montserrat_32, COLOR_HUMIDITY);
  analogMetricBUnitLabel =
      makeLabel(content, &clock_czech_16, COLOR_HUMIDITY);

  analogMetricDivider = lv_obj_create(content);
  lv_obj_set_size(analogMetricDivider, 138, 2);
  lv_obj_set_style_radius(analogMetricDivider, 1, 0);
  lv_obj_set_style_border_width(analogMetricDivider, 0, 0);
  lv_obj_set_style_bg_color(analogMetricDivider, analogTone(), 0);
  lv_obj_set_style_bg_opa(analogMetricDivider, LV_OPA_80, 0);
  lv_obj_clear_flag(analogMetricDivider, LV_OBJ_FLAG_SCROLLABLE);
  addForegroundShadow(analogMetricDivider);
  alignCenter(analogMetricDivider, 0, 120);

  lv_img_set_zoom(weatherImage, 256);
  alignCenter(weatherImage, 0, -70);
  alignCenter(weatherAnimation, 0, -70);

  analogHandsLayer = makeAnalogLayer(content, drawAnalogHandsEvent);
  lv_obj_move_foreground(analogHandsLayer);
  lv_obj_t *outlinedLabels[] = {
      analogOutsideTitleLabel,
      analogOutsideValueLabel,
      analogOutsideDecimalLabel,
      analogOutsideUnitLabel,
      analogRoomTitleLabel,
      analogRoomValueLabel,
      analogRoomDecimalLabel,
      analogRoomUnitLabel,
      analogMetricATitleLabel,
      analogMetricAValueLabel,
      analogMetricAUnitLabel,
      analogMetricBTitleLabel,
      analogMetricBValueLabel,
      analogMetricBUnitLabel,
  };
  for (lv_obj_t *label : outlinedLabels) {
    lv_obj_add_event_cb(label, drawAnalogOutlinedLabelEvent,
                        LV_EVENT_DRAW_MAIN_BEGIN, nullptr);
  }
  updateAnalogValueLayerOrder();
  if (!analogLayoutEnabled()) {
    lv_obj_t *analogOnly[] = {
        analogDialLayer,          analogHandsLayer,
        analogOutsideTitleLabel, analogOutsideValueLabel,
        analogOutsideDecimalLabel, analogOutsideUnitLabel,
        analogRoomTitleLabel,    analogRoomValueLabel,
        analogRoomDecimalLabel,  analogRoomUnitLabel,
        analogMetricATitleLabel, analogMetricAValueLabel,
        analogMetricAUnitLabel,  analogMetricBTitleLabel,
        analogMetricBValueLabel, analogMetricBUnitLabel,
        analogMetricDivider,
    };
    for (lv_obj_t *object : analogOnly)
      lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_color_t interpolateColor(uint32_t from, uint32_t to, float progress) {
  progress = constrain(progress, 0.0f, 1.0f);
  const uint8_t fromRed = static_cast<uint8_t>((from >> 16) & 0xFF);
  const uint8_t fromGreen = static_cast<uint8_t>((from >> 8) & 0xFF);
  const uint8_t fromBlue = static_cast<uint8_t>(from & 0xFF);
  const uint8_t toRed = static_cast<uint8_t>((to >> 16) & 0xFF);
  const uint8_t toGreen = static_cast<uint8_t>((to >> 8) & 0xFF);
  const uint8_t toBlue = static_cast<uint8_t>(to & 0xFF);
  const uint8_t red = static_cast<uint8_t>(
      fromRed + (static_cast<int>(toRed) - fromRed) * progress);
  const uint8_t green = static_cast<uint8_t>(
      fromGreen + (static_cast<int>(toGreen) - fromGreen) * progress);
  const uint8_t blue = static_cast<uint8_t>(
      fromBlue + (static_cast<int>(toBlue) - fromBlue) * progress);
  return LV_COLOR_MAKE(red, green, blue);
}

lv_color_t metricColorForValue(float value,
                               const ClockMetricColorScale &scale) {
  if (std::isnan(value)) return COLOR_MUTED;
  const uint8_t count = constrain(
      scale.count, static_cast<uint8_t>(1),
      static_cast<uint8_t>(CLOCK_METRIC_COLOR_POINT_COUNT));
  if (value <= scale.points[0].value) {
    return configuredColor(scale.points[0].color);
  }
  for (uint8_t index = 1; index < count; ++index) {
    if (value < scale.points[index].value) {
      const ClockMetricColorPoint &from = scale.points[index - 1];
      const ClockMetricColorPoint &to = scale.points[index];
      return interpolateColor(from.color, to.color,
                              (value - from.value) / (to.value - from.value));
    }
  }
  return configuredColor(scale.points[count - 1].color);
}

lv_obj_t *makeLabel(lv_obj_t *parent, const lv_font_t *font, lv_color_t color) {
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, ""); // Do not expose LVGL placeholder text before the first value.
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_color(label, color, 0);
  return label;
}

void alignCenter(lv_obj_t *object, int x, int y) {
  lv_obj_align(object, LV_ALIGN_CENTER, x, y);
}

void alignAnalogValue(lv_obj_t *valueLabel, lv_obj_t *unitLabel, int centerX,
                      int centerY) {
  lv_obj_update_layout(valueLabel);
  lv_obj_update_layout(unitLabel);
  constexpr int UNIT_GAP = 6;
  const int totalWidth = lv_obj_get_width(valueLabel) + UNIT_GAP +
                         lv_obj_get_width(unitLabel);
  const int left = centerX - totalWidth / 2;
  lv_obj_align(valueLabel, LV_ALIGN_CENTER,
               left + lv_obj_get_width(valueLabel) / 2, centerY);
  lv_obj_align(unitLabel, LV_ALIGN_CENTER,
               left + lv_obj_get_width(valueLabel) + UNIT_GAP +
                   lv_obj_get_width(unitLabel) / 2,
               centerY + 5);
}

bool setLabelTextIfChanged(lv_obj_t *label, const char *text) {
  if (strcmp(lv_label_get_text(label), text) == 0) return false;
  lv_label_set_text(label, text);
  return true;
}

bool setAnalogValue(lv_obj_t *valueLabel, lv_obj_t *unitLabel, float value,
                    uint8_t decimals, const char *unit, int centerX,
                    int centerY) {
  char valueText[20];
  if (std::isnan(value)) {
    strlcpy(valueText, "--", sizeof(valueText));
  } else {
    snprintf(valueText, sizeof(valueText), "%.*f", constrain(decimals, 0, 2),
             value);
    char *decimalPoint = strchr(valueText, '.');
    if (decimalPoint != nullptr) *decimalPoint = ',';
  }
  const bool changed = setLabelTextIfChanged(valueLabel, valueText) |
                       setLabelTextIfChanged(unitLabel, unit);
  if (changed) alignAnalogValue(valueLabel, unitLabel, centerX, centerY);
  return changed;
}

void setAnalogTemperature(lv_obj_t *integerLabel, lv_obj_t *decimalLabel,
                          lv_obj_t *unitLabel, float value, uint8_t decimals,
                          const char *unit, int centerX, int centerY) {
  char integerText[20];
  char decimalText[8] = "";
  if (std::isnan(value)) {
    strlcpy(integerText, "--", sizeof(integerText));
  } else {
    char valueText[20];
    snprintf(valueText, sizeof(valueText), "%.*f", constrain(decimals, 0, 2),
             value);
    char *decimalPoint = strchr(valueText, '.');
    if (decimalPoint != nullptr) {
      snprintf(decimalText, sizeof(decimalText), ",%s", decimalPoint + 1);
      *decimalPoint = '\0';
    }
    strlcpy(integerText, valueText, sizeof(integerText));
  }

  const bool changed = setLabelTextIfChanged(integerLabel, integerText) |
                       setLabelTextIfChanged(decimalLabel, decimalText) |
                       setLabelTextIfChanged(unitLabel, unit);
  if (!changed) return;
  lv_obj_update_layout(integerLabel);
  lv_obj_update_layout(decimalLabel);
  lv_obj_update_layout(unitLabel);

  constexpr int DECIMAL_GAP = 1;
  constexpr int UNIT_GAP = 5;
  const int decimalWidth =
      decimalText[0] == '\0' ? 0 : lv_obj_get_width(decimalLabel);
  const int totalWidth = lv_obj_get_width(integerLabel) + decimalWidth +
                         (decimalWidth > 0 ? DECIMAL_GAP : 0) + UNIT_GAP +
                         lv_obj_get_width(unitLabel);
  int left = centerX - totalWidth / 2;
  alignCenter(integerLabel, left + lv_obj_get_width(integerLabel) / 2,
              centerY);
  left += lv_obj_get_width(integerLabel);
  if (decimalWidth > 0) {
    left += DECIMAL_GAP;
    alignCenter(decimalLabel, left + decimalWidth / 2, centerY + 4);
    left += decimalWidth;
  }
  left += UNIT_GAP;
  alignCenter(unitLabel, left + lv_obj_get_width(unitLabel) / 2, centerY + 4);
}

int analogMetricLineWidth(lv_obj_t *titleLabel, lv_obj_t *valueLabel,
                          lv_obj_t *unitLabel) {
  lv_obj_update_layout(titleLabel);
  lv_obj_update_layout(valueLabel);
  lv_obj_update_layout(unitLabel);
  constexpr int TITLE_GAP = 12;
  constexpr int UNIT_GAP = 7;
  return lv_obj_get_width(titleLabel) + TITLE_GAP +
         lv_obj_get_width(valueLabel) + UNIT_GAP + lv_obj_get_width(unitLabel);
}

void alignAnalogMetricLine(lv_obj_t *titleLabel, lv_obj_t *valueLabel,
                           lv_obj_t *unitLabel, int centerY,
                           int unitOffsetY = 6) {
  constexpr int TITLE_GAP = 12;
  constexpr int UNIT_GAP = 7;
  const int totalWidth =
      analogMetricLineWidth(titleLabel, valueLabel, unitLabel);
  int left = -totalWidth / 2;
  alignCenter(titleLabel, left + lv_obj_get_width(titleLabel) / 2, centerY + 5);
  left += lv_obj_get_width(titleLabel) + TITLE_GAP;
  alignCenter(valueLabel, left + lv_obj_get_width(valueLabel) / 2, centerY);
  left += lv_obj_get_width(valueLabel) + UNIT_GAP;
  alignCenter(unitLabel, left + lv_obj_get_width(unitLabel) / 2,
              centerY + unitOffsetY);
}

void updateAnalogMetricDivider() {
  if (analogMetricDivider == nullptr) return;
  constexpr int MINIMUM_WIDTH = 138;
  constexpr int HORIZONTAL_PADDING = 12;
  constexpr int MAXIMUM_WIDTH = 250;
  const int widestLine =
      max(analogMetricLineWidth(analogMetricATitleLabel,
                                analogMetricAValueLabel,
                                analogMetricAUnitLabel),
          analogMetricLineWidth(analogMetricBTitleLabel,
                                analogMetricBValueLabel,
                                analogMetricBUnitLabel));
  const int dividerWidth =
      constrain(widestLine + HORIZONTAL_PADDING, MINIMUM_WIDTH, MAXIMUM_WIDTH);
  if (lv_obj_get_width(analogMetricDivider) != dividerWidth)
    lv_obj_set_width(analogMetricDivider, dividerWidth);
  alignCenter(analogMetricDivider, 0, 120);
}

void applyAnalogColors() {
  if (!analogLayoutEnabled() || analogDialLayer == nullptr) return;
  const bool redNight = redNightVisualEnabled();
  const lv_color_t unifiedColor = analogTone();
  const lv_color_t outside =
      redNight ? COLOR_ERROR
               : analogMonochromeValuesEnabled
                     ? unifiedColor
                     : metricColorForValue(currentValues.metrics[CLOCK_METRIC_LEFT].value,
                                           leftValueColorScale);
  const lv_color_t room =
      redNight ? COLOR_ERROR
               : analogMonochromeValuesEnabled
                     ? unifiedColor
                     : metricColorForValue(currentValues.metrics[CLOCK_METRIC_RIGHT].value,
                                           rightValueColorScale);
  const lv_color_t metricA =
      redNight ? COLOR_ERROR
               : analogMonochromeValuesEnabled
                     ? unifiedColor
                     : metricColorForValue(currentValues.metrics[CLOCK_METRIC_A].value,
                                           metricAColorScale);
  const lv_color_t metricB =
      redNight ? COLOR_ERROR
               : analogMonochromeValuesEnabled
                     ? unifiedColor
                     : metricColorForValue(currentValues.metrics[CLOCK_METRIC_B].value,
                                           metricBColorScale);
  lv_obj_t *outsideLabels[] = {
      analogOutsideTitleLabel, analogOutsideValueLabel,
      analogOutsideDecimalLabel, analogOutsideUnitLabel};
  lv_obj_t *roomLabels[] = {analogRoomTitleLabel, analogRoomValueLabel,
                            analogRoomDecimalLabel, analogRoomUnitLabel};
  lv_obj_t *metricALabels[] = {analogMetricATitleLabel,
                               analogMetricAValueLabel,
                               analogMetricAUnitLabel};
  lv_obj_t *metricBLabels[] = {analogMetricBTitleLabel,
                               analogMetricBValueLabel,
                               analogMetricBUnitLabel};
  for (lv_obj_t *label : outsideLabels) setTextColor(label, outside);
  for (lv_obj_t *label : roomLabels) setTextColor(label, room);
  for (lv_obj_t *label : metricALabels) setTextColor(label, metricA);
  for (lv_obj_t *label : metricBLabels) setTextColor(label, metricB);
  lv_obj_set_style_bg_color(
      analogMetricDivider, redNight ? COLOR_ERROR : unifiedColor, 0);
  setTextColor(dateLabel, redNight ? COLOR_ERROR
                                  : analogMonochromeValuesEnabled
                                        ? unifiedColor
                                        : configuredColor(analogDateColor));
  const lv_color_t weather =
      redNight ? COLOR_ERROR
               : analogMonochromeValuesEnabled
                     ? unifiedColor
                     : configuredColor(monochromeWeatherIconColor);
  const bool animationIsMonochrome =
      strncmp(weatherAnimationKey, "monochrome-", 11) == 0;
  lv_obj_set_style_img_recolor(weatherImage, weather, 0);
  lv_obj_set_style_img_recolor_opa(weatherImage, LV_OPA_COVER, 0);
  lv_obj_set_style_img_recolor(weatherAnimation, weather, 0);
  lv_obj_set_style_img_recolor_opa(
      weatherAnimation,
      redNight || analogMonochromeValuesEnabled || animationIsMonochrome
          ? LV_OPA_COVER
          : LV_OPA_TRANSP,
      0);
  setTextColor(roomIconLabel, room);
}

void alignConnectionStatusIcons() {
  const int STATUS_Y = analogLayoutEnabled() ? -177 : 202;
  constexpr int STATUS_SPACING = 28;
  const bool redNightVisual = redNightVisualEnabled();
  const bool showWifi = !redNightVisual || wifiConnected;
  const bool showHomeAssistant =
      homeAssistantStatusRelevant &&
      (!redNightVisual || currentValues.homeAssistantOnline);
  const bool showWeb = webActive;

  lv_obj_t *icons[] = {wifiStatusLabel, statusLabel, webStatusLabel, alarmStatusLabel};
  const bool visible[] = {showWifi, showHomeAssistant, showWeb, alarmArmed};
  int visibleCount = 0;
  for (bool iconVisible : visible) {
    if (iconVisible) ++visibleCount;
  }

  int visibleIndex = 0;
  for (int index = 0; index < 4; ++index) {
    if (!icons[index]) continue;
    if (!visible[index]) {
      lv_obj_add_flag(icons[index], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(icons[index], LV_OBJ_FLAG_HIDDEN);
    const int x =
        visibleIndex * STATUS_SPACING - (visibleCount - 1) * STATUS_SPACING / 2;
    alignCenter(icons[index], x, STATUS_Y);
    ++visibleIndex;
  }
}

void applyConnectionStatusColors() {
  if (redNightVisualEnabled()) {
    setTextColor(wifiStatusLabel, COLOR_ERROR);
    setTextColor(statusLabel, COLOR_ERROR);
    setTextColor(webStatusLabel, COLOR_ERROR);
  } else {
    const lv_color_t connectedColor =
        analogLayoutEnabled() ? analogTone() : COLOR_AIR;
    const lv_color_t settingsColor =
        analogLayoutEnabled() ? analogTone() : COLOR_OUTSIDE;
    setTextColor(wifiStatusLabel,
                 wifiConnected ? connectedColor : COLOR_ERROR);
    setTextColor(statusLabel,
                 currentValues.homeAssistantOnline ? connectedColor
                                                   : COLOR_ERROR);
    setTextColor(webStatusLabel, settingsColor);
  }
  setTextColor(alarmStatusLabel, redNightVisualEnabled() ? COLOR_ERROR
      : (analogLayoutEnabled() && analogMonochromeValuesEnabled ? analogTone() : COLOR_OUTSIDE));
  alignConnectionStatusIcons();
}

void makeChildrenTapThrough(lv_obj_t *parent) {
  const uint32_t childCount = lv_obj_get_child_cnt(parent);
  for (uint32_t index = 0; index < childCount; ++index) {
    lv_obj_t *child = lv_obj_get_child(parent, index);
    lv_obj_clear_flag(child, LV_OBJ_FLAG_CLICKABLE);
    makeChildrenTapThrough(child);
  }
}

lv_obj_t *makeDivider(lv_obj_t *parent, int width, int height, int x, int y) {
  lv_obj_t *divider = lv_obj_create(parent);
  lv_obj_set_size(divider, width, height);
  lv_obj_set_style_radius(divider, 3, 0);
  lv_obj_set_style_border_width(divider, 0, 0);
  lv_obj_set_style_bg_color(divider, COLOR_DIVIDER, 0);
  alignCenter(divider, x, y);
  lv_obj_clear_flag(divider, LV_OBJ_FLAG_SCROLLABLE);
  return divider;
}

void setTopValue(DisplayReading reading, uint8_t decimals, int centerX,
                 lv_obj_t *integerLabel, lv_obj_t *decimalLabel,
                 lv_obj_t *unitLabel) {
  char valueText[20];
  if (std::isnan(reading.value)) {
    snprintf(valueText, sizeof(valueText), "--");
  } else {
    snprintf(valueText, sizeof(valueText), "%.*f", constrain(decimals, 0, 2),
             reading.value);
  }

  char *decimalPoint = strchr(valueText, '.');
  char decimalText[8] = "";
  if (decimalPoint != nullptr) {
    snprintf(decimalText, sizeof(decimalText), ",%s", decimalPoint + 1);
    *decimalPoint = '\0';
  }

  lv_label_set_text(integerLabel, valueText);
  lv_label_set_text(decimalLabel, decimalText);
  setLabelTextIfChanged(unitLabel, reading.unit);
  lv_obj_update_layout(integerLabel);
  lv_obj_update_layout(decimalLabel);
  lv_obj_update_layout(unitLabel);

  constexpr int DECIMAL_GAP = 1;
  constexpr int UNIT_GAP = 6;
  const int decimalWidth = decimalText[0] == '\0' ? 0 : lv_obj_get_width(decimalLabel);
  const int totalWidth = lv_obj_get_width(integerLabel) + decimalWidth +
                         (decimalWidth > 0 ? DECIMAL_GAP : 0) + UNIT_GAP +
                         lv_obj_get_width(unitLabel);
  int x = centerX - totalWidth / 2;
  lv_obj_set_pos(integerLabel, x, 262);
  x += lv_obj_get_width(integerLabel) + (decimalWidth > 0 ? DECIMAL_GAP : 0);
  lv_obj_set_pos(decimalLabel, x, 275);
  x += decimalWidth + UNIT_GAP;
  lv_obj_set_pos(unitLabel, x, 264);
}

void alignCo2Value() {
  lv_obj_update_layout(co2ValueLabel);
  lv_obj_update_layout(co2UnitLabel);
  constexpr int GAP = 7;
  const int totalWidth = lv_obj_get_width(co2ValueLabel) + GAP +
                         lv_obj_get_width(co2UnitLabel);
  const int x = 240 - totalWidth / 2;
  lv_obj_set_pos(co2ValueLabel, x, 320);
  lv_obj_set_pos(co2UnitLabel, x + lv_obj_get_width(co2ValueLabel) + GAP, 334);
}

void alignMetricBValue() {
  lv_obj_update_layout(humidityTitleLabel);
  lv_obj_update_layout(humidityValueLabel);
  lv_obj_update_layout(humidityUnitLabel);
  constexpr int TITLE_VALUE_GAP = 12;
  constexpr int VALUE_UNIT_GAP = 4;
  const int titleWidth = lv_obj_get_width(humidityTitleLabel);
  const int valueWidth = lv_obj_get_width(humidityValueLabel);
  const int unitWidth = lv_obj_get_width(humidityUnitLabel);
  const int totalWidth = titleWidth + TITLE_VALUE_GAP + valueWidth +
                         (unitWidth > 0 ? VALUE_UNIT_GAP + unitWidth : 0);
  int x = -totalWidth / 2;
  alignCenter(humidityTitleLabel, x + titleWidth / 2, 151);
  x += titleWidth + TITLE_VALUE_GAP;
  alignCenter(humidityValueLabel, x + valueWidth / 2, 151);
  x += valueWidth + VALUE_UNIT_GAP;
  alignCenter(humidityUnitLabel, x + unitWidth / 2, 154);
}

void formatMetricValue(char *buffer, size_t bufferSize, float value,
                       uint8_t decimals) {
  if (std::isnan(value)) {
    strlcpy(buffer, "--", bufferSize);
    return;
  }
  snprintf(buffer, bufferSize, "%.*f", constrain(decimals, 0, 2), value);
}

void makeSecondRing(lv_obj_t *parent) {
  for (int index = 0; index < SECOND_DOT_COUNT; ++index) {
    const float angle = (static_cast<float>(index) / SECOND_DOT_COUNT) *
                            2.0f * PI_VALUE -
                        PI_VALUE / 2.0f;
    const int x = 240 + static_cast<int>(std::round(std::cos(angle) *
                                                    SECOND_RING_RADIUS));
    const int y = 240 + static_cast<int>(std::round(std::sin(angle) *
                                                    SECOND_RING_RADIUS));
    secondDotCenterX[index] = x;
    secondDotCenterY[index] = y;
    secondDots[index] = lv_obj_create(parent);
    lv_obj_set_size(secondDots[index], secondRingBackgroundDotSize,
                    secondRingBackgroundDotSize);
    lv_obj_set_style_radius(secondDots[index], LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(secondDots[index], 0, 0);
    lv_obj_set_style_bg_color(secondDots[index],
                              lv_color_make(secondRingBackgroundBrightness,
                                            secondRingBackgroundBrightness,
                                            secondRingBackgroundBrightness),
                              0);
    lv_obj_set_style_pad_all(secondDots[index], 0, 0);
    lv_obj_set_pos(secondDots[index], x - secondRingBackgroundDotSize / 2,
                   y - secondRingBackgroundDotSize / 2);
    lv_obj_clear_flag(secondDots[index], LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(secondDots[index], LV_OBJ_FLAG_CLICKABLE);
  }

  auto makeArc = [parent]() {
    lv_obj_t *arc = lv_arc_create(parent);
    lv_arc_set_rotation(arc, 270);
    lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
    lv_obj_remove_style(arc, nullptr, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    return arc;
  };
  auto makeBridge = [parent]() {
    lv_obj_t *line = lv_line_create(parent);
    lv_obj_set_size(line, 480, 480);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_style_line_rounded(line, false, 0);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
    return line;
  };
  secondLineBackgroundArc = makeArc();
  secondLineFadeArc = makeArc();
  secondLineActiveArc = makeArc();
  secondLineActiveBridge = makeBridge();

  secondCometHead = lv_obj_create(parent);
  lv_obj_set_style_radius(secondCometHead, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(secondCometHead, 0, 0);
  lv_obj_set_style_pad_all(secondCometHead, 0, 0);
  lv_obj_clear_flag(secondCometHead, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(secondCometHead, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(secondCometHead, LV_OBJ_FLAG_HIDDEN);
}

lv_color_t brightnessScaledColor(uint32_t color, uint8_t brightness) {
  const uint8_t red = static_cast<uint8_t>(
      (((color >> 16) & 0xFF) * brightness + 127) / 255);
  const uint8_t green = static_cast<uint8_t>(
      (((color >> 8) & 0xFF) * brightness + 127) / 255);
  const uint8_t blue = static_cast<uint8_t>(
      ((color & 0xFF) * brightness + 127) / 255);
  return lv_color_make(red, green, blue);
}

uint8_t brightnessScaledChannel(uint32_t color, uint8_t brightness,
                                uint8_t shift) {
  return static_cast<uint8_t>(
      (((color >> shift) & 0xFF) * brightness + 127) / 255);
}

lv_point_t secondLinePoint(float fraction) {
  const float angle = fraction * 2.0f * PI_VALUE - PI_VALUE / 2.0f;
  return {
      static_cast<lv_coord_t>(240 + std::round(std::cos(angle) * SECOND_RING_RADIUS)),
      static_cast<lv_coord_t>(240 + std::round(std::sin(angle) * SECOND_RING_RADIUS)),
  };
}

void configureSecondArc(lv_obj_t *arc, uint8_t width, lv_color_t color) {
  const int diameter = static_cast<int>(SECOND_RING_RADIUS * 2.0f) + width;
  lv_obj_set_size(arc, diameter, diameter);
  alignCenter(arc, 0, 0);
  lv_obj_set_style_arc_width(arc, width, LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, color, LV_PART_MAIN);
}

void renderSecondDots(unsigned long now) {
  const unsigned long elapsed = now - secondFadeStartedAt;
  for (int index = 0; index < SECOND_DOT_COUNT; ++index) {
    const bool dotsEffect = secondEffect == CLOCK_SECOND_EFFECT_DOTS;
    if (!secondRingEnabled || !dotsEffect) {
      lv_obj_add_flag(secondDots[index], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(secondDots[index], LV_OBJ_FLAG_HIDDEN);
    float intensity = 0.0f;
    if (secondFadeActive) {
      const unsigned long fadeStart =
          static_cast<unsigned long>(index) * SECOND_FADE_START_SPAN_MS /
          (SECOND_DOT_COUNT - 1);
      if (elapsed <= fadeStart) {
        intensity = 1.0f;
      } else if (elapsed < fadeStart + SECOND_FADE_DOT_MS) {
        const unsigned long dotElapsed = elapsed - fadeStart;
        const float fadeProgress = static_cast<float>(dotElapsed) /
                                   SECOND_FADE_DOT_MS;
        intensity = 1.0f - fadeProgress;
      }
    }

    // Nová minuta má před doznívajícím starým prstencem prioritu.
    if (index < displayedSecond) intensity = 1.0f;
    // Noční režim mění pouze aktivní část prstence. Neaktivní pozadí zůstává
    // v uživatelem nastavené barvě a jasu.
    const uint32_t activeColor =
        redNightVisualEnabled() ? 0xFF0000 : secondDotColor;
    const uint8_t backgroundRed = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 16);
    const uint8_t backgroundGreen = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 8);
    const uint8_t backgroundBlue = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 0);
    const uint8_t activeRed =
        brightnessScaledChannel(activeColor, secondDotBrightness, 16);
    const uint8_t activeGreen =
        brightnessScaledChannel(activeColor, secondDotBrightness, 8);
    const uint8_t activeBlue =
        brightnessScaledChannel(activeColor, secondDotBrightness, 0);
    const uint8_t red = static_cast<uint8_t>(
        backgroundRed + (static_cast<int>(activeRed) - backgroundRed) *
                            intensity);
    const uint8_t green = static_cast<uint8_t>(
        backgroundGreen + (static_cast<int>(activeGreen) - backgroundGreen) *
                              intensity);
    const uint8_t blue = static_cast<uint8_t>(
        backgroundBlue + (static_cast<int>(activeBlue) - backgroundBlue) *
                             intensity);
    const uint8_t renderedSize = constrain(
        static_cast<int>(std::round(
            secondRingBackgroundDotSize +
            (static_cast<int>(secondDotSize) - secondRingBackgroundDotSize) *
                intensity)),
        1, 10);
    lv_obj_set_size(secondDots[index], renderedSize, renderedSize);
    lv_obj_set_pos(secondDots[index],
                   secondDotCenterX[index] - renderedSize / 2,
                   secondDotCenterY[index] - renderedSize / 2);
    lv_obj_set_style_bg_color(
        secondDots[index], lv_color_make(red, green, blue), 0);
  }
}

void renderSecondComet(unsigned long now) {
  const bool visible = secondRingEnabled &&
                       secondEffect == CLOCK_SECOND_EFFECT_COMET;
  if (visible)
    lv_obj_clear_flag(secondCometHead, LV_OBJ_FLAG_HIDDEN);
  else
    lv_obj_add_flag(secondCometHead, LV_OBJ_FLAG_HIDDEN);
  if (!visible) return;

  const uint32_t configuredActiveColor =
      redNightVisualEnabled() ? 0xFF0000 : secondDotColor;
  const float elapsedWithinSecond = constrain(
      static_cast<float>(now - secondTickStartedAt) / 1000.0f, 0.0f, 1.0f);
  const float headSecond =
      static_cast<float>(displayedSecond) + elapsedWithinSecond;
  const float pulse = std::sin(elapsedWithinSecond * PI_VALUE);
  const uint8_t pulsingBrightness = constrain(
      static_cast<int>(std::round(secondDotBrightness *
                                  (1.0f + 0.35f * pulse))),
      0, 255);

  // Tečky zůstávají na pevných bodech kružnice. Plynulý pohyb vzniká pouze
  // přeléváním jasu mezi sousedními body, takže ocas nemůže kličkovat do stran.
  for (int index = 0; index < SECOND_DOT_COUNT; ++index) {
    float distanceBehind = headSecond - static_cast<float>(index);
    while (distanceBehind < -30.0f) distanceBehind += 60.0f;
    while (distanceBehind >= 30.0f) distanceBehind -= 60.0f;

    float trailIntensity = 0.0f;
    if (distanceBehind >= 0.45f &&
        distanceBehind <= SECOND_COMET_TRAIL_SECONDS) {
      const float trailPosition =
          distanceBehind / SECOND_COMET_TRAIL_SECONDS;
      trailIntensity = 0.65f *
                       (1.0f - trailPosition) * (1.0f - trailPosition);
    }

    if (trailIntensity < 0.015f) {
      lv_obj_add_flag(secondDots[index], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(secondDots[index], LV_OBJ_FLAG_HIDDEN);
    const uint8_t activeRed =
        brightnessScaledChannel(configuredActiveColor, secondDotBrightness, 16);
    const uint8_t activeGreen =
        brightnessScaledChannel(configuredActiveColor, secondDotBrightness, 8);
    const uint8_t activeBlue =
        brightnessScaledChannel(configuredActiveColor, secondDotBrightness, 0);
    const uint8_t renderedSize = secondDotSize;
    lv_obj_set_size(secondDots[index], renderedSize, renderedSize);
    lv_obj_set_pos(secondDots[index],
                   secondDotCenterX[index] - renderedSize / 2,
                   secondDotCenterY[index] - renderedSize / 2);
    lv_obj_set_style_bg_color(
        secondDots[index],
        lv_color_make(static_cast<uint8_t>(activeRed * trailIntensity),
                      static_cast<uint8_t>(activeGreen * trailIntensity),
                      static_cast<uint8_t>(activeBlue * trailIntensity)),
        0);
  }

  const uint8_t headRed =
      brightnessScaledChannel(configuredActiveColor, pulsingBrightness, 16);
  const uint8_t headGreen =
      brightnessScaledChannel(configuredActiveColor, pulsingBrightness, 8);
  const uint8_t headBlue =
      brightnessScaledChannel(configuredActiveColor, pulsingBrightness, 0);
  const uint8_t headSize =
      constrain(static_cast<int>(secondDotSize) + 3, 4, 13);
  const lv_point_t headCenter = secondLinePoint(headSecond / 60.0f);
  lv_obj_set_size(secondCometHead, headSize, headSize);
  lv_obj_set_pos(secondCometHead, headCenter.x - headSize / 2,
                 headCenter.y - headSize / 2);
  lv_obj_set_style_bg_color(secondCometHead,
                            lv_color_make(headRed, headGreen, headBlue), 0);
}

void renderSecondLine(unsigned long now) {
  const bool visible = secondRingEnabled &&
                       secondEffect == CLOCK_SECOND_EFFECT_LINE;
  lv_obj_t *objects[] = {secondLineBackgroundArc, secondLineFadeArc,
                         secondLineActiveArc, secondLineActiveBridge};
  for (lv_obj_t *object : objects) {
    if (visible) {
      lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
  }
  if (!visible) return;

  const uint32_t configuredActiveColor =
      redNightVisualEnabled() ? 0xFF0000 : secondDotColor;
  const lv_color_t backgroundColor = brightnessScaledColor(
      secondRingBackgroundColor, secondRingBackgroundBrightness);
  const lv_color_t activeColor =
      brightnessScaledColor(configuredActiveColor, secondDotBrightness);
  configureSecondArc(secondLineBackgroundArc, secondRingBackgroundDotSize,
                     backgroundColor);
  configureSecondArc(secondLineActiveArc, secondDotSize, activeColor);
  lv_arc_set_bg_angles(secondLineBackgroundArc, 0, 360);
  lv_obj_set_style_line_color(secondLineActiveBridge, activeColor, 0);
  lv_obj_set_style_line_width(secondLineActiveBridge, secondDotSize, 0);

  const float elapsedWithinSecond = constrain(
      static_cast<float>(now - secondTickStartedAt) / 1000.0f, 0.0f, 1.0f);
  const float activeDegrees = constrain(
      (static_cast<float>(displayedSecond) + elapsedWithinSecond) * 6.0f,
      0.0f, 360.0f);
  const int activeWholeDegrees = static_cast<int>(std::floor(activeDegrees));
  if (activeWholeDegrees <= 0) {
    lv_obj_add_flag(secondLineActiveArc, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_arc_set_bg_angles(secondLineActiveArc, 0,
                         min(activeWholeDegrees, 360));
  }
  if (activeDegrees > activeWholeDegrees && activeDegrees < 360.0f) {
    secondLineActiveBridgePoints[0] =
        secondLinePoint(activeWholeDegrees / 360.0f);
    secondLineActiveBridgePoints[1] = secondLinePoint(activeDegrees / 360.0f);
    lv_line_set_points(secondLineActiveBridge, secondLineActiveBridgePoints, 2);
  } else {
    lv_obj_add_flag(secondLineActiveBridge, LV_OBJ_FLAG_HIDDEN);
  }

  if (secondFadeActive) {
    const float progress = constrain(
        static_cast<float>(now - secondFadeStartedAt) /
            SECOND_LINE_FADE_TOTAL_MS,
        0.0f, 1.0f);
    // Smoothstep má nulovou rychlost na začátku i na konci. Starý kruh tak
    // neproblikne ani náhle nezmizí, ale plynule se rozpustí do pozadí.
    const float intensity = 1.0f - progress * progress * (3.0f - 2.0f * progress);
    const uint8_t backgroundRed = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 16);
    const uint8_t backgroundGreen = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 8);
    const uint8_t backgroundBlue = brightnessScaledChannel(
        secondRingBackgroundColor, secondRingBackgroundBrightness, 0);
    const uint8_t activeRed = brightnessScaledChannel(
        configuredActiveColor, secondDotBrightness, 16);
    const uint8_t activeGreen = brightnessScaledChannel(
        configuredActiveColor, secondDotBrightness, 8);
    const uint8_t activeBlue = brightnessScaledChannel(
        configuredActiveColor, secondDotBrightness, 0);
    const lv_color_t fadingColor = lv_color_make(
        static_cast<uint8_t>(backgroundRed +
                             (activeRed - backgroundRed) * intensity),
        static_cast<uint8_t>(backgroundGreen +
                             (activeGreen - backgroundGreen) * intensity),
        static_cast<uint8_t>(backgroundBlue +
                             (activeBlue - backgroundBlue) * intensity));
    const uint8_t fadingWidth = constrain(
        static_cast<int>(std::round(
            secondRingBackgroundDotSize +
            (static_cast<int>(secondDotSize) - secondRingBackgroundDotSize) *
                intensity)),
        1, 10);
    configureSecondArc(secondLineFadeArc, fadingWidth, fadingColor);
    lv_arc_set_bg_angles(secondLineFadeArc, 0, 360);
  } else {
    lv_obj_add_flag(secondLineFadeArc, LV_OBJ_FLAG_HIDDEN);
  }
}

void renderSecondRing(unsigned long now) {
  if (analogLayoutEnabled() || retroLcdEnabled()) {
    for (lv_obj_t *dot : secondDots) {
      if (dot != nullptr) lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_t *lineObjects[] = {secondLineBackgroundArc, secondLineFadeArc,
                               secondLineActiveArc, secondLineActiveBridge,
                               secondCometHead};
    for (lv_obj_t *object : lineObjects) {
      if (object != nullptr) lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
    secondFadeActive = false;
    return;
  }
  const unsigned long fadeDuration =
      secondEffect == CLOCK_SECOND_EFFECT_LINE ? SECOND_LINE_FADE_TOTAL_MS
                                               : SECOND_DOT_FADE_TOTAL_MS;
  if (secondFadeActive && now - secondFadeStartedAt >= fadeDuration) {
    secondFadeActive = false;
  }
  renderSecondDots(now);
  renderSecondLine(now);
  renderSecondComet(now);
}

void setTextColor(lv_obj_t *object, lv_color_t color) {
  if (object == nullptr) return;
  if (lv_obj_get_style_text_color(object, 0).full == color.full) return;
  lv_obj_set_style_text_color(object, color, 0);
}

void updateTimePeriod() {
  if (!timePeriodLabel) return;
  const bool visible = !retroLcdEnabled() && !analogLayoutEnabled() && displayedTimePeriod[0];
  setObjectVisible(timePeriodLabel, visible);
  if (!visible) return;
  lv_label_set_text(timePeriodLabel, displayedTimePeriod);
  setTextColor(timePeriodLabel, configuredColor(timeColor));
  lv_obj_update_layout(timeLabel);
  lv_obj_align_to(timePeriodLabel, timeLabel, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, 0);
}

void renderTimeColon(unsigned long now, bool force = false) {
  if (retroLcdEnabled()) return;
  if (timeLabel == nullptr) return;
  if (timeColonEffect == CLOCK_TIME_COLON_STEADY) {
    if (force || lastRenderedTimeColonColor != UINT32_MAX) {
      lv_label_set_text(timeLabel, displayedTimeText);
      alignCenter(timeLabel, 0, -105);
      updateTimePeriod();
      lastRenderedTimeColonColor = UINT32_MAX;
    }
    return;
  }

  const char *colon = strchr(displayedTimeText, ':');
  if (colon == nullptr) return;
  float intensity = (displayedSecond & 1U) == 0 ? 1.0f : 0.0f;
  if (timeColonEffect == CLOCK_TIME_COLON_FADE) {
    const float elapsedWithinSecond = constrain(
        static_cast<float>(now - secondTickStartedAt) / 1000.0f, 0.0f, 1.0f);
    const float phase = static_cast<float>(displayedSecond & 1U) +
                        elapsedWithinSecond;
    intensity = 0.5f - 0.5f * std::cos(phase * PI_VALUE);
  }
  // Inline barva dvojtečky musí na maximu přesně odpovídat barvě celého
  // časového labelu v červeném nočním režimu (COLOR_ERROR).
  const uint32_t baseColor = redNightVisualEnabled() ? 0xFF4848 : timeColor;
  const uint8_t red = static_cast<uint8_t>(
      std::round(((baseColor >> 16) & 0xFF) * intensity));
  const uint8_t green = static_cast<uint8_t>(
      std::round(((baseColor >> 8) & 0xFF) * intensity));
  const uint8_t blue = static_cast<uint8_t>(
      std::round((baseColor & 0xFF) * intensity));
  const uint32_t renderedColor =
      (static_cast<uint32_t>(red) << 16) |
      (static_cast<uint32_t>(green) << 8) | blue;
  if (!force && renderedColor == lastRenderedTimeColonColor) return;

  char renderedText[24];
  snprintf(renderedText, sizeof(renderedText), "%.*s#%02x%02x%02x :#%s",
           static_cast<int>(colon - displayedTimeText), displayedTimeText, red,
           green, blue, colon + 1);
  lv_label_set_text(timeLabel, renderedText);
  alignCenter(timeLabel, 0, -105);
  updateTimePeriod();
  lastRenderedTimeColonColor = renderedColor;
}

void applyDashboardColors() {
  const lv_color_t dividerColor = redNightVisualEnabled() ? COLOR_ERROR : lv_color_hex(digitalDividerColor);
  if (digitalAirArc) lv_obj_set_style_arc_color(digitalAirArc, dividerColor, LV_PART_MAIN);
  for (lv_obj_t *divider : {digitalAirStem, digitalAirLeftLeg, digitalAirRightLeg,
                            digitalMetricDivider, digitalBottomDivider})
    if (divider) lv_obj_set_style_bg_color(divider, dividerColor, LV_PART_MAIN);
  displayNotificationSetRedNight(redNightVisualEnabled());
  const bool animationIsMonochrome =
      strncmp(weatherAnimationKey, "monochrome-", 11) == 0;
  if (redNightVisualEnabled()) {
    lv_obj_t *coloredLabels[] = {
        timeLabel, timePeriodLabel, dateLabel,          outsideTitleLabel,
        outsideIntegerLabel, outsideDecimalLabel, outsideUnitLabel,
        roomTitleLabel, roomIntegerLabel, roomDecimalLabel,
        roomUnitLabel,  outsideIconLabel,     roomIconLabel,
        co2TitleLabel,
        co2ValueLabel,     co2UnitLabel,        humidityTitleLabel,
        humidityValueLabel, humidityUnitLabel,
    };
    for (lv_obj_t *label : coloredLabels) setTextColor(label, COLOR_ERROR);
    setTextColor(radarTitleLabel, COLOR_ERROR);
    setTextColor(radarStatusLabel, COLOR_ERROR);
    if (radarProgressBar != nullptr) {
      lv_obj_set_style_bg_color(radarProgressBar,
                                LV_COLOR_MAKE(58, 14, 14), LV_PART_MAIN);
      lv_obj_set_style_bg_color(radarProgressBar, COLOR_ERROR,
                                LV_PART_INDICATOR);
    }
    lv_obj_set_style_img_recolor(weatherImage, COLOR_ERROR, 0);
    lv_obj_set_style_img_recolor_opa(weatherImage, LV_OPA_COVER, 0);
    lv_obj_set_style_img_recolor(roomWeatherImage, COLOR_ERROR, 0);
    lv_obj_set_style_img_recolor_opa(roomWeatherImage, LV_OPA_COVER, 0);
    lv_obj_set_style_img_recolor(weatherAnimation, COLOR_ERROR, 0);
    lv_obj_set_style_img_recolor_opa(weatherAnimation, LV_OPA_COVER, 0);
    lv_obj_set_style_img_recolor(roomWeatherAnimation, COLOR_ERROR, 0);
    lv_obj_set_style_img_recolor_opa(roomWeatherAnimation, LV_OPA_COVER, 0);
  } else {
    const lv_color_t configuredOutsideColor =
        metricColorForValue(currentValues.metrics[CLOCK_METRIC_LEFT].value,
                            leftValueColorScale);
    const lv_color_t configuredRoomColor =
        metricColorForValue(currentValues.metrics[CLOCK_METRIC_RIGHT].value,
                            rightValueColorScale);
    setTextColor(timeLabel, configuredColor(timeColor));
    setTextColor(timePeriodLabel, configuredColor(timeColor));
    setTextColor(radarTitleLabel, COLOR_TEXT);
    setTextColor(radarStatusLabel, COLOR_OUTSIDE);
    if (radarProgressBar != nullptr) {
      lv_obj_set_style_bg_color(radarProgressBar, COLOR_DIVIDER,
                                LV_PART_MAIN);
      lv_obj_set_style_bg_color(radarProgressBar,
                                radarFullPreparationInProgress ? COLOR_ERROR
                                                               : COLOR_OUTSIDE,
                                LV_PART_INDICATOR);
    }
    setTextColor(dateLabel,
                 configuredColor(analogLayoutEnabled() ? analogDateColor
                                                       : dateColor));
    setTextColor(outsideTitleLabel, configuredOutsideColor);
    setTextColor(outsideIntegerLabel, configuredOutsideColor);
    setTextColor(outsideDecimalLabel, configuredOutsideColor);
    setTextColor(outsideUnitLabel, configuredOutsideColor);
    setTextColor(outsideIconLabel, configuredColor(leftWeatherIconColor));
    setTextColor(roomTitleLabel, configuredRoomColor);
    setTextColor(roomIntegerLabel, configuredRoomColor);
    setTextColor(roomDecimalLabel, configuredRoomColor);
    setTextColor(roomUnitLabel, configuredRoomColor);
    setTextColor(roomIconLabel, configuredColor(rightWeatherIconColor));
    const lv_color_t co2Color =
        metricColorForValue(currentValues.metrics[CLOCK_METRIC_A].value, metricAColorScale);
    setTextColor(co2TitleLabel, co2Color);
    setTextColor(co2ValueLabel, co2Color);
    setTextColor(co2UnitLabel, co2Color);
    const lv_color_t configuredMetricBColor =
        metricColorForValue(currentValues.metrics[CLOCK_METRIC_B].value, metricBColorScale);
    setTextColor(humidityTitleLabel, configuredMetricBColor);
    setTextColor(humidityValueLabel, configuredMetricBColor);
    setTextColor(humidityUnitLabel, configuredMetricBColor);
    const lv_color_t weatherColor =
        configuredColor(monochromeWeatherIconColor);
    lv_obj_set_style_img_recolor(weatherImage, weatherColor, 0);
    lv_obj_set_style_img_recolor_opa(weatherImage, LV_OPA_COVER, 0);
    lv_obj_set_style_img_recolor(roomWeatherImage, weatherColor, 0);
    lv_obj_set_style_img_recolor_opa(roomWeatherImage, LV_OPA_COVER, 0);
    lv_obj_set_style_img_recolor(weatherAnimation, weatherColor, 0);
    lv_obj_set_style_img_recolor_opa(
        weatherAnimation,
        animationIsMonochrome ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_img_recolor(roomWeatherAnimation, weatherColor, 0);
    lv_obj_set_style_img_recolor_opa(
        roomWeatherAnimation,
        animationIsMonochrome ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
  }
  applyConnectionStatusColors();
  renderSecondRing(millis());
  renderTimeColon(millis(), true);
  applyAnalogColors();
}

void updateBrightnessLabel(lv_obj_t *label, int brightness, int x, int y) {
  char text[8];
  snprintf(text, sizeof(text), "%d %%", brightness);
  lv_label_set_text(label, text);
  alignCenter(label, x, y);
}

void showSettings() {
  if (alarmServiceBlocksTouch()) return;
  if (pageSlideActive) return;
  if (settingsVisible) return;
  if (settingsOpenCallback != nullptr) settingsOpenCallback();
  lv_slider_set_value(dayBrightnessSlider, savedDayBrightness, LV_ANIM_OFF);
  lv_slider_set_value(nightBrightnessSlider, savedNightBrightness, LV_ANIM_OFF);
  updateBrightnessLabel(dayBrightnessValueLabel, savedDayBrightness, 105, -72);
  updateBrightnessLabel(nightBrightnessValueLabel, savedNightBrightness, 105, 8);
  if (automaticDayNightEnabled) {
    lv_obj_add_state(automaticDayNightSwitch, LV_STATE_CHECKED);
  } else {
    lv_obj_clear_state(automaticDayNightSwitch, LV_STATE_CHECKED);
  }
  lv_dropdown_set_selected(secondModeDropdown, selectedSecondMode());
  lv_dropdown_set_selected(weatherIconModeDropdown,
                           selectedWeatherIconMode());
  if (automaticFirmwareUpdateEnabled)
    lv_obj_add_state(automaticUpdateSwitch, LV_STATE_CHECKED);
  else
    lv_obj_clear_state(automaticUpdateSwitch, LV_STATE_CHECKED);
  lv_dropdown_set_selected(webModeDropdown, selectedWebMode);
  settingsSelectedClockStyle = activeClockStyle;
  if (settingsSelectedClockStyle == CLOCK_STYLE_FORECAST) {
    ClockAppearanceConfig saved;
    clockAppearanceLoad(saved);
    settingsSelectedClockStyle = saved.style < CLOCK_STYLE_FORECAST ? saved.style : CLOCK_STYLE_DIGITAL;
  }
  updateClockStyleCardSelection();
  showSettingsSubpage(0);
  settingsVisible = true;
  lv_obj_clear_flag(settingsPage, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(settingsPage);
}

void openSettingsEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_LONG_PRESSED) showSettings();
}

void createRadarPage(lv_obj_t *screen) {
  radarPage = lv_obj_create(screen);
  lv_obj_set_size(radarPage, 480, 480);
  lv_obj_center(radarPage);
  lv_obj_set_style_bg_color(radarPage, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(radarPage, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(radarPage, 0, 0);
  lv_obj_set_style_pad_all(radarPage, 0, 0);
  lv_obj_set_style_radius(radarPage, 0, 0);
  lv_obj_clear_flag(radarPage, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(radarPage, LV_OBJ_FLAG_CLICKABLE);

  radarCanvas = lv_canvas_create(radarPage);
  lv_obj_center(radarCanvas);
  lv_obj_add_flag(radarCanvas, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(radarCanvas, LV_OBJ_FLAG_CLICKABLE);

  radarTitleLabel = makeLabel(radarPage, &clock_czech_16, COLOR_TEXT);
  lv_label_set_recolor(radarTitleLabel, true);
  lv_label_set_text(radarTitleLabel, "ČHMÚ - 50 km");
  lv_obj_set_style_bg_color(radarTitleLabel, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(radarTitleLabel, LV_OPA_80, 0);
  lv_obj_set_style_pad_hor(radarTitleLabel, 8, 0);
  lv_obj_set_style_pad_ver(radarTitleLabel, 4, 0);
  alignCenter(radarTitleLabel, 0, -205);

  radarProgressBar = lv_bar_create(radarPage);
  lv_obj_set_size(radarProgressBar, 220, 3);
  lv_obj_align(radarProgressBar, LV_ALIGN_CENTER, 0, -186);
  lv_bar_set_range(radarProgressBar, 0, 1);
  lv_bar_set_value(radarProgressBar, 0, LV_ANIM_OFF);
  lv_obj_set_style_radius(radarProgressBar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_radius(radarProgressBar, LV_RADIUS_CIRCLE,
                          LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(radarProgressBar, COLOR_DIVIDER, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(radarProgressBar, LV_OPA_70, LV_PART_MAIN);
  lv_obj_set_style_bg_color(radarProgressBar, COLOR_OUTSIDE,
                            LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(radarProgressBar, LV_OPA_70, LV_PART_INDICATOR);
  lv_obj_clear_flag(radarProgressBar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(radarProgressBar, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(radarProgressBar, LV_OBJ_FLAG_HIDDEN);

  radarStatusLabel = makeLabel(radarPage, &clock_czech_16, COLOR_OUTSIDE);
  lv_label_set_long_mode(radarStatusLabel, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(radarStatusLabel, 340);
  lv_obj_set_style_text_align(radarStatusLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(radarStatusLabel, englishLanguage()
                                          ? "LOADING CHMI RADAR..."
                                          : "Načítám radar ČHMÚ...");
  lv_obj_set_style_bg_color(radarStatusLabel, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(radarStatusLabel, LV_OPA_80, 0);
  lv_obj_set_style_pad_all(radarStatusLabel, 6, 0);
  alignCenter(radarStatusLabel, 0, 205);
  lv_obj_add_flag(radarStatusLabel, LV_OBJ_FLAG_HIDDEN);

  makeChildrenTapThrough(radarPage);
  lv_obj_add_flag(radarPage, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(radarPage, openSettingsEvent, LV_EVENT_LONG_PRESSED,
                      nullptr);
  lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
}

void closeSettings(bool saveChanges) {
  if (!settingsVisible) return;
  if (saveChanges) {
    savedDayBrightness =
        static_cast<uint8_t>(lv_slider_get_value(dayBrightnessSlider));
    savedNightBrightness =
        static_cast<uint8_t>(lv_slider_get_value(nightBrightnessSlider));
    automaticDayNightEnabled =
        lv_obj_has_state(automaticDayNightSwitch, LV_STATE_CHECKED);
    applySelectedSecondMode(lv_dropdown_get_selected(secondModeDropdown));
    applySelectedWeatherIconMode(
        lv_dropdown_get_selected(weatherIconModeDropdown));
    automaticFirmwareUpdateEnabled =
        lv_obj_has_state(automaticUpdateSwitch, LV_STATE_CHECKED);
    selectedWebMode = lv_dropdown_get_selected(webModeDropdown);
    if (settingsSaveCallback != nullptr) {
      settingsSaveCallback(settingsSelectedClockStyle, savedDayBrightness,
                           savedNightBrightness,
                           automaticDayNightEnabled, secondRingEnabled,
                           secondEffect, animatedWeatherIconsEnabled,
                           configuredWeatherIconStyle,
                           automaticFirmwareUpdateEnabled, selectedWebMode);
    }
    renderSecondRing(millis());
  }
  if (automaticDayNightEnabled && currentValues.sunStateAvailable) {
    const bool lightForcesDay = currentValues.dayNightLightStateAvailable &&
                                currentValues.dayNightLightOn;
    clockDashboardSetNightMode(!currentValues.weatherIsDay && !lightForcesDay);
  } else if (brightnessPreviewCallback != nullptr) {
    brightnessPreviewCallback(nightModeEnabled ? savedNightBrightness
                                               : savedDayBrightness);
  }
  // Dotykový řadič hlásí stejné uvolnění také jako globální SINGLE_CLICK.
  // Zahodíme právě tento následující klik. Časový limit slouží jen jako
  // pojistka, aby se nepotlačil pozdější skutečný dotyk, kdyby řadič klik
  // po zavření překryvu výjimečně vůbec neposlal.
  suppressNextDashboardClick = true;
  suppressDashboardClickUntil = millis() + 3000;
  settingsVisible = false;
  lv_obj_add_flag(settingsPage, LV_OBJ_FLAG_HIDDEN);
}

void cancelSettingsEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_SHORT_CLICKED) closeSettings(false);
}

void saveSettingsEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_SHORT_CLICKED) closeSettings(true);
}

void brightnessSliderEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_VALUE_CHANGED) return;
  lv_obj_t *slider = lv_event_get_target(event);
  const uint8_t brightness = static_cast<uint8_t>(lv_slider_get_value(slider));
  if (slider == dayBrightnessSlider) {
    updateBrightnessLabel(dayBrightnessValueLabel, brightness, 105, -72);
  } else {
    updateBrightnessLabel(nightBrightnessValueLabel, brightness, 105, 8);
  }
  if (brightnessPreviewCallback != nullptr) brightnessPreviewCallback(brightness);
}

void showSettingsSubpage(uint8_t page) {
  settingsPageIndex = constrain(page, static_cast<uint8_t>(0),
                                static_cast<uint8_t>(SETTINGS_PAGE_COUNT - 1));
  for (uint8_t index = 0; index < SETTINGS_PAGE_COUNT; ++index) {
    setObjectVisible(settingsContent[index], index == settingsPageIndex);
  }
  if (settingsPageNumberLabel != nullptr) {
    char pageNumber[2] = {static_cast<char>('1' + settingsPageIndex), '\0'};
    lv_label_set_text(settingsPageNumberLabel, pageNumber);
    alignCenter(settingsPageNumberLabel, 0, -184);
  }
  if (settingsPreviousButton != nullptr) {
    if (settingsPageIndex == 0)
      lv_obj_add_state(settingsPreviousButton, LV_STATE_DISABLED);
    else
      lv_obj_clear_state(settingsPreviousButton, LV_STATE_DISABLED);
  }
  if (settingsNextButton != nullptr) {
    if (settingsPageIndex == SETTINGS_PAGE_COUNT - 1)
      lv_obj_add_state(settingsNextButton, LV_STATE_DISABLED);
    else
      lv_obj_clear_state(settingsNextButton, LV_STATE_DISABLED);
  }
}

void settingsPreviousEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_RELEASED &&
      settingsPageIndex > 0)
    showSettingsSubpage(settingsPageIndex - 1);
}

void settingsNextEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_RELEASED &&
      settingsPageIndex < SETTINGS_PAGE_COUNT - 1)
    showSettingsSubpage(settingsPageIndex + 1);
}

void updateClockStyleCardSelection() {
  if (digitalClockStyleCard == nullptr || analogClockStyleCard == nullptr)
    return;
  lv_obj_t *cards[] = {digitalClockStyleCard, analogClockStyleCard, retroClockStyleCard};
  for (uint8_t style=0; style<3; ++style) {
    if (!cards[style]) continue;
    const bool selected = settingsSelectedClockStyle == style;
    lv_obj_set_style_border_width(cards[style], selected ? 4 : 1, 0);
    lv_obj_set_style_border_color(cards[style], selected ? COLOR_OUTSIDE : COLOR_DIVIDER, 0);
  }
}

void clockStyleCardEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_SHORT_CLICKED) return;
  settingsSelectedClockStyle = static_cast<uint8_t>(
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  updateClockStyleCardSelection();
}

void drawClockStylePreviewEvent(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN) return;
  lv_obj_t *preview = lv_event_get_target(event);
  lv_draw_ctx_t *drawContext = lv_event_get_draw_ctx(event);
  lv_area_t coordinates;
  lv_obj_get_coords(preview, &coordinates);
  const lv_point_t center = {
      static_cast<lv_coord_t>((coordinates.x1 + coordinates.x2) / 2),
      static_cast<lv_coord_t>((coordinates.y1 + coordinates.y2) / 2),
  };
  const uint8_t style = static_cast<uint8_t>(
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  const AnalogDrawTarget target = {drawContext, nullptr};

  if (style == CLOCK_STYLE_RETRO_LCD) return;
  drawAnalogCircle(target, center, 62, LV_COLOR_MAKE(8, 13, 17));
  drawAnalogArc(target, center, 60,
                style == CLOCK_STYLE_ANALOG ? analogTone(0.65f)
                                            : COLOR_DIVIDER,
                2);

  if (style == CLOCK_STYLE_ANALOG) {
    for (uint8_t hour = 0; hour < 12; ++hour) {
      const bool cardinal = hour % 3 == 0;
      drawAnalogRadialLine(target, center, hour * 30.0f,
                           cardinal ? 49.0f : 53.0f, 57.0f,
                           cardinal ? COLOR_ROOM : analogTone(0.7f),
                           cardinal ? 3 : 1);
    }
    drawAnalogLine(target, center, analogPoint(center, 305.0f, 31.0f),
                   COLOR_TEXT, 6);
    drawAnalogLine(target, center, analogPoint(center, 50.0f, 45.0f),
                   COLOR_TEXT, 4);
    drawAnalogLine(target, analogPoint(center, 180.0f, 13.0f),
                   analogPoint(center, 180.0f, 51.0f), analogTone(), 2);
    drawAnalogCircle(target, center, 5, analogTone());
    drawAnalogCircle(target, center, 2, COLOR_TEXT);
  } else {
    const lv_point_t dividerFrom = {
        static_cast<lv_coord_t>(center.x - 42),
        static_cast<lv_coord_t>(center.y + 29),
    };
    const lv_point_t dividerTo = {
        static_cast<lv_coord_t>(center.x + 42), dividerFrom.y,
    };
    drawAnalogLine(target, dividerFrom, dividerTo, COLOR_DIVIDER, 1);
    drawAnalogArc(target, center, 54, COLOR_OUTSIDE, 2, LV_OPA_60);
  }
}

lv_obj_t *makeClockStyleCard(lv_obj_t *parent, uint8_t style, int x,
                             lv_obj_t **textLabel) {
  lv_obj_t *card = lv_btn_create(parent);
  lv_obj_set_size(card, 126, 236);
  alignCenter(card, x, 10);
  lv_obj_set_style_radius(card, 20, 0);
  lv_obj_set_style_bg_color(card, LV_COLOR_MAKE(13, 18, 22), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_shadow_width(card, 0, 0);
  lv_obj_set_style_pad_all(card, 0, 0);
  lv_obj_add_event_cb(card, clockStyleCardEvent, LV_EVENT_SHORT_CLICKED,
                      reinterpret_cast<void *>(static_cast<uintptr_t>(style)));

  lv_obj_t *preview = lv_obj_create(card);
  lv_obj_set_size(preview, 126, 136);
  alignCenter(preview, 0, -30);
  lv_obj_set_style_bg_opa(preview, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(preview, 0, 0);
  lv_obj_set_style_pad_all(preview, 0, 0);
  lv_obj_clear_flag(preview, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(preview, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(
      preview, drawClockStylePreviewEvent, LV_EVENT_DRAW_MAIN,
      reinterpret_cast<void *>(static_cast<uintptr_t>(style)));

  if (style != CLOCK_STYLE_ANALOG) {
    if (style == CLOCK_STYLE_RETRO_LCD) {
      lv_obj_set_style_bg_opa(preview, LV_OPA_COVER, 0);
      lv_obj_set_style_bg_color(preview, lv_color_hex(0xB7C1A5), 0);
      lv_obj_set_style_radius(preview, LV_RADIUS_CIRCLE, 0);
    }
    const lv_color_t textColor = style == CLOCK_STYLE_RETRO_LCD ? lv_color_hex(0x20261C) : COLOR_TEXT;
    lv_obj_t *time = makeLabel(preview, &lv_font_montserrat_28, textColor);
    lv_label_set_text(time, "10:09");
    alignCenter(time, 0, -20);
    lv_obj_t *date = makeLabel(preview, &lv_font_montserrat_12, textColor);
    lv_label_set_text(date, "SO 30. 8.");
    alignCenter(date, 0, 7);
    lv_obj_t *values =
        makeLabel(preview, &lv_font_montserrat_12, textColor);
    lv_label_set_text(values, "22.4°   45%");
    alignCenter(values, 0, 30);
  }

  lv_obj_t *label = makeLabel(card, &clock_czech_16, COLOR_TEXT);
  if (textLabel != nullptr) *textLabel = label;
  lv_label_set_text(label, style == CLOCK_STYLE_RETRO_LCD ? "RETRO LCD" : style == CLOCK_STYLE_ANALOG ? "ANALOGOVÉ"
                                                       : "DIGITÁLNÍ");
  alignCenter(label, 0, 92);
  lv_obj_clear_flag(label, LV_OBJ_FLAG_CLICKABLE);
  return card;
}

lv_obj_t *makeSettingsSwitch(lv_obj_t *parent, const char *title, int y,
                             bool checked, lv_obj_t **titleLabel = nullptr) {
  lv_obj_t *label = makeLabel(parent, &clock_czech_16, COLOR_TEXT);
  if (titleLabel != nullptr) *titleLabel = label;
  lv_label_set_text(label, title);
  alignCenter(label, -55, y);
  lv_obj_t *control = lv_switch_create(parent);
  lv_obj_set_size(control, 54, 28);
  alignCenter(control, 132, y);
  lv_obj_set_style_bg_color(control, COLOR_DIVIDER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(control, COLOR_AIR,
                            LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(control, COLOR_TEXT, LV_PART_KNOB);
  if (checked) lv_obj_add_state(control, LV_STATE_CHECKED);
  return control;
}

lv_obj_t *makeSettingsDropdown(lv_obj_t *parent, const char *title,
                               const char *options, int y, uint8_t selected,
                               int labelX = -92, int controlX = 95,
                               int controlWidth = 180,
                               int labelYOffset = 0,
                               bool centerText = false,
                               lv_obj_t **titleLabel = nullptr) {
  lv_obj_t *label = makeLabel(parent, &clock_czech_16, COLOR_TEXT);
  if (titleLabel != nullptr) *titleLabel = label;
  lv_label_set_text(label, title);
  alignCenter(label, labelX, y + labelYOffset);
  lv_obj_t *control = lv_dropdown_create(parent);
  lv_obj_set_size(control, controlWidth, 42);
  alignCenter(control, controlX, y);
  lv_dropdown_set_options(control, options);
  lv_dropdown_set_symbol(control, centerText ? nullptr : "v");
  lv_dropdown_set_selected(control, selected);
  lv_obj_set_style_bg_color(control, COLOR_DIVIDER, 0);
  lv_obj_set_style_text_color(control, COLOR_TEXT, 0);
  lv_obj_set_style_text_font(control, &clock_czech_16, 0);
  lv_obj_set_style_text_font(lv_dropdown_get_list(control), &clock_czech_16, 0);
  if (centerText) {
    lv_obj_set_style_text_align(control, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_align(lv_dropdown_get_list(control),
                                LV_TEXT_ALIGN_CENTER, 0);
  }
  return control;
}

void firmwareCheckEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_SHORT_CLICKED &&
      firmwareCheckCallback != nullptr) firmwareCheckCallback();
}

void firmwareInstallEvent(lv_event_t *event) {
  if (lv_event_get_code(event) == LV_EVENT_SHORT_CLICKED &&
      firmwareInstallCallback != nullptr) firmwareInstallCallback();
}

void drawAlarmSkip(lv_event_t *event) {
  if (!alarmSkipVisible) return;
  lv_obj_t *label = lv_event_get_target(event);
  lv_area_t area; lv_obj_get_coords(label, &area);
  drawSkippedAlarmIcon(lv_event_get_draw_ctx(event),
      (area.x1 + area.x2 + 1) / 2 - 9, (area.y1 + area.y2 + 1) / 2 - 9,
      lv_obj_get_style_text_color(label, LV_PART_MAIN), COLOR_BACKGROUND);
}

void updateAlarmControls() {
  const auto &alarms = alarmServiceSettings();
  bool armed = false;
  for (const auto &a : alarms.entries) if (alarms.enabled && a.enabled && a.days) armed = true;
  const bool skipped = armed && alarmSkipPending(alarms, time(nullptr));
  if (armed != alarmArmed || skipped != alarmSkipVisible) {
    alarmArmed = armed;
    alarmSkipVisible = skipped;
    if (alarmStatusLabel) {
      lv_label_set_text(alarmStatusLabel, skipped ? "" : LV_SYMBOL_BELL);
      lv_obj_invalidate(alarmStatusLabel);
    }
    applyConnectionStatusColors();
    clockDashboardUpdate(currentValues);
  }
  if (!alarmNextLabel) return;
  lv_label_set_text(alarmTitleLabel, englishLanguage() ? "ALARM" : "BUDÍK");
  char next[80]; alarmServiceDescribeNext(next, sizeof(next));
  lv_label_set_text(alarmNextLabel, next);
  lv_label_set_text(alarmToggleLabel, alarms.enabled
      ? (englishLanguage() ? "TURN ALARMS OFF" : "VYPNOUT BUDÍKY")
      : (englishLanguage() ? "TURN ALARMS ON" : "ZAPNOUT BUDÍKY"));
  lv_label_set_text(alarmSkipLabel, alarms.skippedEpoch > time(nullptr)
      ? (englishLanguage() ? "UNDO SKIP" : "ZRUŠIT PŘESKOČENÍ")
      : (englishLanguage() ? "SKIP NEXT" : "PŘESKOČIT DALŠÍ"));
}
void alarmToggleEvent(lv_event_t *) {
  const bool ok = alarmServiceSetEnabled(!alarmServiceSettings().enabled);
  lv_label_set_text(alarmHintLabel, ok ? (englishLanguage()?"SAVED":"ULOŽENO") : (englishLanguage()?"SAVE FAILED":"ULOŽENÍ SELHALO"));
  updateAlarmControls();
}
void alarmSkipEvent(lv_event_t *) {
  const bool ok = alarmServiceSkipNext();
  lv_label_set_text(alarmHintLabel, ok ? (englishLanguage()?"SAVED":"ULOŽENO") : (englishLanguage()?"NO ALARM / SAVE FAILED":"ŽÁDNÝ BUDÍK / CHYBA ULOŽENÍ"));
  updateAlarmControls();
}

void createSettingsPage(lv_obj_t *screen) {
  settingsPage = lv_obj_create(screen);
  lv_obj_set_size(settingsPage, 480, 480);
  lv_obj_center(settingsPage);
  lv_obj_set_style_bg_color(settingsPage, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(settingsPage, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(settingsPage, 0, 0);
  lv_obj_set_style_pad_all(settingsPage, 0, 0);
  lv_obj_set_style_radius(settingsPage, 0, 0);
  lv_obj_clear_flag(settingsPage, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *settingsRing = lv_obj_create(settingsPage);
  lv_obj_set_size(settingsRing, 474, 474);
  lv_obj_center(settingsRing);
  lv_obj_set_style_radius(settingsRing, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(settingsRing, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(settingsRing, 3, 0);
  lv_obj_set_style_border_color(settingsRing, COLOR_DIVIDER, 0);
  lv_obj_clear_flag(settingsRing, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(settingsRing, LV_OBJ_FLAG_CLICKABLE);

  settingsPreviousButton = lv_btn_create(settingsPage);
  lv_obj_set_size(settingsPreviousButton, 58, 50);
  alignCenter(settingsPreviousButton, -58, -184);
  lv_obj_set_style_bg_color(settingsPreviousButton, COLOR_ROOM, 0);
  lv_obj_set_style_bg_opa(settingsPreviousButton, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(settingsPreviousButton, 25, 0);
  lv_obj_set_style_shadow_width(settingsPreviousButton, 0, 0);
  lv_obj_set_style_border_width(settingsPreviousButton, 0, 0);
  lv_obj_add_event_cb(settingsPreviousButton, settingsPreviousEvent,
                      LV_EVENT_RELEASED, nullptr);
  lv_obj_t *previousLabel =
      makeLabel(settingsPreviousButton, &lv_font_montserrat_28, COLOR_BACKGROUND);
  lv_label_set_text(previousLabel, LV_SYMBOL_LEFT);
  lv_obj_center(previousLabel);
  lv_obj_clear_flag(previousLabel, LV_OBJ_FLAG_CLICKABLE);

  settingsNextButton = lv_btn_create(settingsPage);
  lv_obj_set_size(settingsNextButton, 58, 50);
  alignCenter(settingsNextButton, 58, -184);
  lv_obj_set_style_bg_color(settingsNextButton, COLOR_ROOM, 0);
  lv_obj_set_style_bg_opa(settingsNextButton, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(settingsNextButton, 25, 0);
  lv_obj_set_style_shadow_width(settingsNextButton, 0, 0);
  lv_obj_set_style_border_width(settingsNextButton, 0, 0);
  lv_obj_add_event_cb(settingsNextButton, settingsNextEvent,
                      LV_EVENT_RELEASED, nullptr);
  lv_obj_t *nextLabel =
      makeLabel(settingsNextButton, &lv_font_montserrat_28, COLOR_BACKGROUND);
  lv_label_set_text(nextLabel, LV_SYMBOL_RIGHT);
  lv_obj_center(nextLabel);
  lv_obj_clear_flag(nextLabel, LV_OBJ_FLAG_CLICKABLE);

  settingsPageNumberLabel =
      makeLabel(settingsPage, &lv_font_montserrat_28, COLOR_TEXT);
  lv_label_set_text(settingsPageNumberLabel, "1");
  alignCenter(settingsPageNumberLabel, 0, -184);

  for (lv_obj_t *&content : settingsContent) {
    content = lv_obj_create(settingsPage);
    lv_obj_set_size(content, 430, 315);
    alignCenter(content, 0, -5);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_pad_all(content, 0, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
  }

  alarmTitleLabel = makeLabel(settingsContent[0], &clock_czech_20, COLOR_OUTSIDE);
  alignCenter(alarmTitleLabel, 0, -125);
  lv_obj_t *alarmToggle = lv_btn_create(settingsContent[0]);
  lv_obj_set_size(alarmToggle, 280, 48); alignCenter(alarmToggle, 0, -66);
  lv_obj_add_event_cb(alarmToggle, alarmToggleEvent, LV_EVENT_SHORT_CLICKED, nullptr);
  alarmToggleLabel = makeLabel(alarmToggle, &clock_czech_16, COLOR_TEXT); lv_obj_center(alarmToggleLabel);
  alarmNextLabel = makeLabel(settingsContent[0], &clock_czech_20, COLOR_TEXT);
  lv_obj_set_width(alarmNextLabel, 390); lv_obj_set_style_text_align(alarmNextLabel, LV_TEXT_ALIGN_CENTER, 0);
  alignCenter(alarmNextLabel, 0, 3);
  lv_obj_t *alarmSkip = lv_btn_create(settingsContent[0]);
  lv_obj_set_size(alarmSkip, 280, 48); alignCenter(alarmSkip, 0, 72);
  lv_obj_add_event_cb(alarmSkip, alarmSkipEvent, LV_EVENT_SHORT_CLICKED, nullptr);
  alarmSkipLabel = makeLabel(alarmSkip, &clock_czech_16, COLOR_TEXT); lv_obj_center(alarmSkipLabel);
  alarmHintLabel = makeLabel(settingsContent[0], &clock_czech_16, COLOR_MUTED);
  lv_label_set_text(alarmHintLabel, englishLanguage() ? "SAVED IMMEDIATELY" : "ZMĚNY SE UKLÁDAJÍ IHNED"); alignCenter(alarmHintLabel, 0, 125);
  updateAlarmControls();

  clockStyleTitleLabel =
      makeLabel(settingsContent[1], &clock_czech_16, COLOR_MUTED);
  lv_label_set_text(clockStyleTitleLabel, "TYP HODIN");
  alignCenter(clockStyleTitleLabel, 0, -132);
  digitalClockStyleCard = makeClockStyleCard(
      settingsContent[1], CLOCK_STYLE_DIGITAL, -138, &digitalClockStyleLabel);
  analogClockStyleCard = makeClockStyleCard(
      settingsContent[1], CLOCK_STYLE_ANALOG, 0, &analogClockStyleLabel);
  retroClockStyleCard = makeClockStyleCard(
      settingsContent[1], CLOCK_STYLE_RETRO_LCD, 138, nullptr);
  updateClockStyleCardSelection();

  dayBrightnessTitleLabel =
      makeLabel(settingsContent[2], &clock_czech_16, COLOR_ROOM);
  lv_label_set_text(dayBrightnessTitleLabel, "DENNÍ JAS");
  alignCenter(dayBrightnessTitleLabel, -55, -72);

  dayBrightnessValueLabel =
      makeLabel(settingsContent[2], &lv_font_montserrat_28, COLOR_TEXT);
  updateBrightnessLabel(dayBrightnessValueLabel, savedDayBrightness, 105, -72);

  dayBrightnessSlider = lv_slider_create(settingsContent[2]);
  lv_obj_set_size(dayBrightnessSlider, 330, 20);
  alignCenter(dayBrightnessSlider, 0, -40);
  lv_slider_set_range(dayBrightnessSlider, 1, 100);
  lv_slider_set_value(dayBrightnessSlider, savedDayBrightness, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(dayBrightnessSlider, COLOR_DIVIDER, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(dayBrightnessSlider, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(dayBrightnessSlider, COLOR_ROOM,
                            LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(dayBrightnessSlider, LV_OPA_COVER,
                          LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(dayBrightnessSlider, COLOR_TEXT, LV_PART_KNOB);
  lv_obj_set_style_pad_all(dayBrightnessSlider, 5, LV_PART_KNOB);
  lv_obj_add_event_cb(dayBrightnessSlider, brightnessSliderEvent, LV_EVENT_ALL,
                      nullptr);

  nightBrightnessTitleLabel =
      makeLabel(settingsContent[2], &clock_czech_16, COLOR_OUTSIDE);
  lv_label_set_text(nightBrightnessTitleLabel, "NOČNÍ JAS");
  alignCenter(nightBrightnessTitleLabel, -55, 8);

  nightBrightnessValueLabel =
      makeLabel(settingsContent[2], &lv_font_montserrat_28, COLOR_TEXT);
  updateBrightnessLabel(nightBrightnessValueLabel, savedNightBrightness, 105, 8);

  nightBrightnessSlider = lv_slider_create(settingsContent[2]);
  lv_obj_set_size(nightBrightnessSlider, 330, 20);
  alignCenter(nightBrightnessSlider, 0, 40);
  lv_slider_set_range(nightBrightnessSlider, 1, 100);
  lv_slider_set_value(nightBrightnessSlider, savedNightBrightness, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(nightBrightnessSlider, COLOR_DIVIDER, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(nightBrightnessSlider, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(nightBrightnessSlider, COLOR_OUTSIDE,
                            LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(nightBrightnessSlider, LV_OPA_COVER,
                          LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(nightBrightnessSlider, COLOR_TEXT, LV_PART_KNOB);
  lv_obj_set_style_pad_all(nightBrightnessSlider, 5, LV_PART_KNOB);
  lv_obj_add_event_cb(nightBrightnessSlider, brightnessSliderEvent, LV_EVENT_ALL,
                      nullptr);

  automaticDayNightSwitch = makeSettingsSwitch(
      settingsContent[2], "AUTOMATICKY DEN/NOC", 92, automaticDayNightEnabled,
      &automaticDayNightTitleLabel);

  weatherIconModeDropdown = makeSettingsDropdown(
      settingsContent[3], "IKONY POČASÍ",
      "STATICKÉ MONOCHROMATICKÉ\nANIMOVANÉ FLAT\nANIMOVANÉ LINE\nANIMOVANÉ MONOCHROMATICKÉ",
      -54, selectedWeatherIconMode(), 0, 0, 360, -40, true,
      &weatherIconModeTitleLabel);
  secondModeDropdown = makeSettingsDropdown(
      settingsContent[3], "VTEŘINY", "VYPNUTO\nTEČKY\nLINKA\nKOMETA", 50,
      selectedSecondMode(), 0, 0, 360, -40, true, &secondModeTitleLabel);

  wifiAddressLabel = makeLabel(settingsContent[4], &lv_font_montserrat_16, COLOR_MUTED);
  lv_label_set_text(wifiAddressLabel, "IP: —");
  alignCenter(wifiAddressLabel, 0, -112);
  firmwareVersionLabel = makeLabel(settingsContent[4], &lv_font_montserrat_16, COLOR_MUTED);
  lv_label_set_text(firmwareVersionLabel, "FIRMWARE: —");
  alignCenter(firmwareVersionLabel, 0, -88);
  deviceInfoLabel = makeLabel(settingsContent[4], &clock_czech_16, COLOR_MUTED);
  lv_label_set_text(deviceInfoLabel, "");
  alignCenter(deviceInfoLabel, 0, -64);
  webModeDropdown = makeSettingsDropdown(
      settingsContent[4], "WEB", "10 MINUT\nVŽDY\nVYPNUTÝ", -24,
      selectedWebMode, -92, 95, 180, 0, false, &webModeTitleLabel);
  automaticUpdateSwitch = makeSettingsSwitch(
      settingsContent[4], "AUTOMATICKÉ OTA", 30,
      automaticFirmwareUpdateEnabled, &automaticUpdateTitleLabel);

  firmwareCheckButton = lv_btn_create(settingsContent[4]);
  lv_obj_set_size(firmwareCheckButton, 190, 42);
  alignCenter(firmwareCheckButton, 0, 88);
  lv_obj_set_style_radius(firmwareCheckButton, 21, 0);
  lv_obj_set_style_bg_color(firmwareCheckButton, COLOR_HUMIDITY, 0);
  lv_obj_add_event_cb(firmwareCheckButton, firmwareCheckEvent, LV_EVENT_SHORT_CLICKED, nullptr);
  firmwareCheckLabel =
      makeLabel(firmwareCheckButton, &clock_czech_16, COLOR_TEXT);
  lv_label_set_text(firmwareCheckLabel, "ZKONTROLOVAT");
  lv_obj_center(firmwareCheckLabel);

  firmwareInstallButton = lv_btn_create(settingsContent[4]);
  lv_obj_set_size(firmwareInstallButton, 190, 42);
  alignCenter(firmwareInstallButton, 0, 88);
  lv_obj_set_style_radius(firmwareInstallButton, 21, 0);
  lv_obj_set_style_bg_color(firmwareInstallButton, COLOR_AIR, 0);
  lv_obj_add_event_cb(firmwareInstallButton, firmwareInstallEvent,
                      LV_EVENT_SHORT_CLICKED, nullptr);
  firmwareInstallLabel =
      makeLabel(firmwareInstallButton, &clock_czech_16, COLOR_BACKGROUND);
  lv_label_set_text(firmwareInstallLabel, "AKTUALIZOVAT");
  lv_obj_center(firmwareInstallLabel);
  lv_obj_add_flag(firmwareInstallButton, LV_OBJ_FLAG_HIDDEN);
  firmwareStatusLabel = makeLabel(settingsContent[4], &clock_czech_16, COLOR_MUTED);
  lv_obj_set_width(firmwareStatusLabel, 360);
  lv_obj_set_style_text_align(firmwareStatusLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(firmwareStatusLabel, "");
  alignCenter(firmwareStatusLabel, 0, 123);

  lv_obj_t *cancelButton = lv_btn_create(settingsPage);
  lv_obj_set_size(cancelButton, 64, 64);
  alignCenter(cancelButton, 50, 180);
  lv_obj_set_style_radius(cancelButton, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(cancelButton, COLOR_ERROR, 0);
  lv_obj_add_event_cb(cancelButton, cancelSettingsEvent, LV_EVENT_SHORT_CLICKED, nullptr);
  lv_obj_t *cancelLabel = makeLabel(cancelButton, &lv_font_montserrat_28, COLOR_TEXT);
  lv_label_set_text(cancelLabel, LV_SYMBOL_CLOSE);
  lv_obj_center(cancelLabel);

  lv_obj_t *saveButton = lv_btn_create(settingsPage);
  lv_obj_set_size(saveButton, 64, 64);
  alignCenter(saveButton, -50, 180);
  lv_obj_set_style_radius(saveButton, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(saveButton, COLOR_AIR, 0);
  lv_obj_add_event_cb(saveButton, saveSettingsEvent, LV_EVENT_SHORT_CLICKED, nullptr);
  lv_obj_t *saveLabel = makeLabel(saveButton, &lv_font_montserrat_28, COLOR_BACKGROUND);
  lv_label_set_text(saveLabel, LV_SYMBOL_OK);
  lv_obj_center(saveLabel);

  showSettingsSubpage(0);

  lv_obj_add_flag(settingsPage, LV_OBJ_FLAG_HIDDEN);
}
}  // namespace

uint8_t clockDashboardWeatherIconStyle(uint8_t configuredStyle) {
  const bool monochromeAnalogValues =
      analogLayoutEnabled() && analogMonochromeValuesEnabled;
  return redNightVisualEnabled() || monochromeAnalogValues
             ? CLOCK_WEATHER_ICON_STYLE_MONOCHROME
             : configuredStyle;
}

void updateClockOnlyPresentation();

void clockDashboardInit(const ClockValues &values, uint8_t dayBrightness,
                        uint8_t nightBrightness, bool automaticDayNight,
                        BrightnessPreviewCallback brightnessPreview,
                        SettingsOpenCallback settingsOpen,
                        SettingsSaveCallback settingsSave,
                        SettingsActionCallback firmwareCheck,
                        SettingsActionCallback firmwareInstall,
                        RadarVisibilityCallback radarVisibility,
                        RadarRangeCallback radarRange) {
  clockBackgroundBegin();
  savedDayBrightness = constrain(dayBrightness, 1, 100);
  savedNightBrightness = constrain(nightBrightness, 1, 100);
  automaticDayNightEnabled = automaticDayNight;
  brightnessPreviewCallback = brightnessPreview;
  settingsOpenCallback = settingsOpen;
  settingsSaveCallback = settingsSave;
  firmwareCheckCallback = firmwareCheck;
  firmwareInstallCallback = firmwareInstall;
  radarVisibilityCallback = radarVisibility;
  radarRangeCallback = radarRange;
  lv_obj_t *screen = lv_scr_act();
  lv_obj_set_style_bg_color(screen, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

  // Prstenec digitálu i jeho obsah se při gestu pohybují jako jedna stránka.
  clockPage = lv_obj_create(screen);
  lv_obj_remove_style_all(clockPage);
  lv_obj_set_size(clockPage, 480, 480);
  lv_obj_set_pos(clockPage, 0, 0);
  lv_obj_clear_flag(clockPage, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(clockPage, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(clockPage, LV_OPA_COVER, 0);
  lv_obj_add_event_cb(clockPage, drawClockBackground, LV_EVENT_DRAW_MAIN, nullptr);
  lv_obj_add_event_cb(clockPage, openSettingsEvent, LV_EVENT_LONG_PRESSED, nullptr);
  makeSecondRing(clockPage);

  dashboardContent = lv_obj_create(clockPage);
  lv_obj_set_size(dashboardContent, 480, 480);
  lv_obj_set_pos(dashboardContent, 0, analogLayoutEnabled() ? 0 : -10);
  lv_obj_set_style_bg_opa(dashboardContent, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(dashboardContent, 0, 0);
  lv_obj_set_style_pad_all(dashboardContent, 0, 0);
  lv_obj_set_style_radius(dashboardContent, 0, 0);
  lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *content = dashboardContent;

  timePeriodLabel = makeLabel(content, &clock_czech_16, COLOR_TEXT);
  lv_obj_add_flag(timePeriodLabel, LV_OBJ_FLAG_HIDDEN);
  timeLabel = makeLabel(content, &lv_font_montserrat_48, COLOR_TEXT);
  lv_label_set_recolor(timeLabel, true);
  lv_label_set_text(timeLabel, "--:--");
  alignCenter(timeLabel, 0, -105);

  dateLabel = makeLabel(content, &clock_czech_18, COLOR_MUTED);
  lv_obj_set_style_text_letter_space(dateLabel, 4, 0);
  lv_label_set_text(dateLabel, "");
  alignCenter(dateLabel, 0, -43);

  outsideTitleLabel = makeLabel(content, &clock_czech_20, COLOR_OUTSIDE);
  lv_obj_set_style_text_letter_space(outsideTitleLabel, 2, 0);
  lv_label_set_text(outsideTitleLabel, "VENKU");
  alignCenter(outsideTitleLabel, -122, 5);

  roomTitleLabel = makeLabel(content, &clock_czech_20, COLOR_ROOM);
  lv_obj_set_style_text_letter_space(roomTitleLabel, 2, 0);
  lv_label_set_text(roomTitleLabel, "MÍSTNOST");
  alignCenter(roomTitleLabel, 127, 5);

  outsideIntegerLabel = makeLabel(content, &lv_font_montserrat_48, COLOR_OUTSIDE);
  outsideDecimalLabel = makeLabel(content, &lv_font_montserrat_32, COLOR_OUTSIDE);
  outsideUnitLabel = makeLabel(content, &clock_unit_24, COLOR_OUTSIDE);
  lv_label_set_text(outsideUnitLabel, "°C");

  roomIntegerLabel = makeLabel(content, &lv_font_montserrat_48, COLOR_ROOM);
  roomDecimalLabel = makeLabel(content, &lv_font_montserrat_32, COLOR_ROOM);
  roomUnitLabel = makeLabel(content, &clock_unit_24, COLOR_ROOM);
  lv_label_set_text(roomUnitLabel, "°C");

  weatherImage = lv_img_create(content);
  alignCenter(weatherImage, -142, 107);

  roomWeatherImage = lv_img_create(content);
  alignCenter(roomWeatherImage, 142, 107);
  lv_obj_add_flag(roomWeatherImage, LV_OBJ_FLAG_HIDDEN);

  weatherAnimation = lv_gif_create(content);
  alignCenter(weatherAnimation, -142, 107);
  lv_obj_add_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);

  roomWeatherAnimation = lv_gif_create(content);
  alignCenter(roomWeatherAnimation, 142, 107);
  lv_obj_add_flag(roomWeatherAnimation, LV_OBJ_FLAG_HIDDEN);

  outsideIconLabel = makeLabel(content, &clock_icons_42, COLOR_OUTSIDE);
  lv_label_set_text(outsideIconLabel, "");
  alignCenter(outsideIconLabel, -142, 107);
  lv_obj_add_flag(outsideIconLabel, LV_OBJ_FLAG_HIDDEN);

  roomIconLabel = makeLabel(content, &clock_icons_42, COLOR_ROOM);
  lv_label_set_text(roomIconLabel, "\xEF\x80\x95");  // home (U+F015)
  alignCenter(roomIconLabel, 142, 107);

  // Digitální středový oblouk: dvě svislé nohy, horní půlkruh a krátký dřík.
  digitalAirArc = lv_arc_create(content);
  lv_obj_set_size(digitalAirArc, 196, 196);
  lv_arc_set_bg_angles(digitalAirArc, 180, 360);
  lv_arc_set_range(digitalAirArc, 0, 100);
  lv_arc_set_value(digitalAirArc, 0);
  lv_obj_remove_style(digitalAirArc, nullptr, LV_PART_KNOB);
  lv_obj_remove_style(digitalAirArc, nullptr, LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(digitalAirArc, 3, LV_PART_MAIN);
  lv_obj_set_style_arc_color(digitalAirArc, COLOR_DIVIDER, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(digitalAirArc, false, LV_PART_MAIN);
  alignCenter(digitalAirArc, 0, 142);
  lv_obj_clear_flag(digitalAirArc, LV_OBJ_FLAG_CLICKABLE);

  digitalAirStem = makeDivider(content, 3, 34, 0, 28);
  digitalAirLeftLeg = makeDivider(content, 3, 34, -97, 158);
  digitalAirRightLeg = makeDivider(content, 3, 34, 96, 158);

  co2TitleLabel = makeLabel(content, &clock_czech_16, COLOR_AIR);
  lv_label_set_text(co2TitleLabel, "CO₂");
  alignCenter(co2TitleLabel, 0, 69);

  co2ValueLabel = makeLabel(content, &lv_font_montserrat_32, COLOR_AIR);

  co2UnitLabel = makeLabel(content, &clock_czech_16, COLOR_AIR);
  lv_label_set_text(co2UnitLabel, "ppm");

  digitalMetricDivider = makeDivider(content, 152, 2, 0, 121);

  humidityTitleLabel =
      makeLabel(content, &clock_czech_16, COLOR_HUMIDITY);
  lv_label_set_text(humidityTitleLabel, "VLHKOST");
  alignCenter(humidityTitleLabel, -43, 151);

  humidityValueLabel = makeLabel(content, &lv_font_montserrat_36, COLOR_HUMIDITY);
  alignCenter(humidityValueLabel, 34, 151);

  humidityUnitLabel =
      makeLabel(content, &clock_czech_20, COLOR_HUMIDITY);
  lv_label_set_text(humidityUnitLabel, "%");
  alignCenter(humidityUnitLabel, 73, 154);

  digitalBottomDivider = makeDivider(content, 286, 2, 0, 174);

  wifiStatusLabel = makeLabel(content, &lv_font_montserrat_16, COLOR_ERROR);
  lv_label_set_text(wifiStatusLabel, LV_SYMBOL_WIFI);

  statusLabel = makeLabel(content, &lv_font_montserrat_16, COLOR_ERROR);
  lv_label_set_text(statusLabel, LV_SYMBOL_HOME);

  alarmStatusLabel = makeLabel(content, &lv_font_montserrat_16, COLOR_OUTSIDE);
  lv_label_set_text(alarmStatusLabel, LV_SYMBOL_BELL);
  // Both alarm symbols share one compact footprint.
  lv_obj_set_size(alarmStatusLabel, 20, 20);
  lv_obj_set_style_text_align(alarmStatusLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_pad_top(alarmStatusLabel, 2, 0);
  lv_obj_add_event_cb(alarmStatusLabel, drawAlarmSkip, LV_EVENT_DRAW_MAIN_END, nullptr);

  webStatusLabel = makeLabel(content, &lv_font_montserrat_16, COLOR_OUTSIDE);
  lv_label_set_text(webStatusLabel, LV_SYMBOL_SETTINGS);
  lv_obj_add_flag(webStatusLabel, LV_OBJ_FLAG_HIDDEN);
  alignConnectionStatusIcons();

  createAnalogLayout(content);
  for (lv_obj_t *divider : {digitalAirArc, digitalAirStem, digitalAirLeftLeg,
                            digitalAirRightLeg, digitalMetricDivider, digitalBottomDivider})
    addForegroundShadow(divider);
  for (uint32_t i = 0; i < lv_obj_get_child_cnt(content); ++i) {
    lv_obj_t *child = lv_obj_get_child(content, i);
    if (lv_obj_check_type(child, &lv_label_class) || lv_obj_has_class(child, &lv_img_class))
      addForegroundShadow(child);
  }
  if (activeClockStyle == CLOCK_STYLE_RETRO_LCD) {
    retroLcdEnable(content, true);
    retroLcdRaise();
  }

  lv_obj_t *forecast = forecastDialCreate(clockPage);
  lv_obj_add_event_cb(forecast, openSettingsEvent, LV_EVENT_LONG_PRESSED, nullptr);
  forecastDialSetVisible(activeClockStyle == CLOCK_STYLE_FORECAST);
  clockDashboardUpdate(values);
  makeChildrenTapThrough(dashboardContent);
  lv_obj_add_event_cb(dashboardContent, openSettingsEvent, LV_EVENT_LONG_PRESSED,
                      nullptr);
  createRadarPage(screen);
  createSettingsPage(screen);
  updateClockOnlyPresentation();

  firmwareUpdateOverlay = lv_obj_create(screen);
  lv_obj_set_size(firmwareUpdateOverlay, 480, 480);
  lv_obj_set_pos(firmwareUpdateOverlay, 0, 0);
  lv_obj_set_style_bg_color(firmwareUpdateOverlay, COLOR_BACKGROUND, 0);
  lv_obj_set_style_bg_opa(firmwareUpdateOverlay, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(firmwareUpdateOverlay, 0, 0);
  lv_obj_set_style_radius(firmwareUpdateOverlay, 0, 0);
  lv_obj_clear_flag(firmwareUpdateOverlay, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(firmwareUpdateOverlay, LV_OBJ_FLAG_HIDDEN);
  firmwareUpdateTitleLabel =
      makeLabel(firmwareUpdateOverlay, &lv_font_montserrat_32, COLOR_TEXT);
  lv_obj_set_width(firmwareUpdateTitleLabel, 460);
  lv_obj_set_style_text_align(firmwareUpdateTitleLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(firmwareUpdateTitleLabel, "AKTUALIZACE FIRMWARE");
  alignCenter(firmwareUpdateTitleLabel, 0, -38);
  firmwareUpdateCountdownLabel =
      makeLabel(firmwareUpdateOverlay, &lv_font_montserrat_48, COLOR_TEXT);
  lv_label_set_text(firmwareUpdateCountdownLabel, "5");
  alignCenter(firmwareUpdateCountdownLabel, 0, 35);
  // Změna vzhledu musí znovu naplnit oba framebuffery celým shodným
  // ciferníkem. Teprve potom se vrátíme k částečnému direct-mode renderu.
  displayDriverSetPartialRefresh(partialLayoutEnabled(),
                                 partialLayoutEnabled());
}

void clockDashboardApplyConfiguration(const ClockConfig &config) {
  forecastHomeAssistantEnabled = config.dataSource == CLOCK_DATA_SOURCE_HOME_ASSISTANT &&
      config.homeAssistantUrl[0] && config.homeAssistantToken[0];
  retroLcdSetLeadingHourZero(config.showLeadingHourZero);
  dashboardRuntimeConfig = config;
  dashboardRuntimeConfigAvailable = true;
  radarFeatureAvailable = clockConfigRadarAvailable(config);
  if (!radarFeatureAvailable && radarVisible) {
    radarVisible = false;
    lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    if (!settingsVisible && !firmwareUpdateActive) {
      lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
      lv_obj_move_foreground(dashboardContent);
    forecastDialSetVisible(activeClockStyle == CLOCK_STYLE_FORECAST);
    }
    if (radarVisibilityCallback != nullptr) radarVisibilityCallback(false);
  }
  language = constrain(config.language,
                       static_cast<uint8_t>(CLOCK_LANGUAGE_UNSET),
                       static_cast<uint8_t>(CLOCK_LANGUAGE_ENGLISH));
  applyDashboardLanguage();
  const bool wasRedNight = redNightVisualEnabled();
  const bool nightVisualChanged = nightVisualMode != config.nightVisualMode;
  nightVisualMode = config.nightVisualMode;
  metricAConfig = config.metricA;
  metricBConfig = config.metricB;
  leftValueConfig = config.leftValue;
  rightValueConfig = config.rightValue;
  normalizeMicroSign(leftValueConfig.suffix);
  normalizeMicroSign(rightValueConfig.suffix);
  normalizeMicroSign(metricAConfig.suffix);
  normalizeMicroSign(metricBConfig.suffix);
  leftValueColorScale = config.leftValueColorScale;
  rightValueColorScale = config.rightValueColorScale;
  metricAColorScale = config.metricAColorScale;
  metricBColorScale = config.metricBColorScale;
  const bool openMeteo = config.dataSource == CLOCK_DATA_SOURCE_OPEN_METEO;
  homeAssistantStatusRelevant = !openMeteo;
  const auto slotUnit = [&](size_t index) -> const char * {
    return config.tmepSlots[index].enabled
               ? config.tmepSlots[index].unit
               : openMeteoMetricUnit(config.openMeteoSlots[index].value).symbol;
  };
  const auto slotDecimals = [&](size_t index) -> uint8_t {
    return config.tmepSlots[index].decimals;
  };
  if (openMeteo) {
    clockConfigCopy(metricAConfig.name, sizeof(metricAConfig.name),
                    config.openMeteoSlots[2].name);
    clockConfigCopy(metricAConfig.suffix, sizeof(metricAConfig.suffix),
                    slotUnit(2));
    metricAConfig.decimals = slotDecimals(2);
    clockConfigCopy(metricBConfig.name, sizeof(metricBConfig.name),
                    config.openMeteoSlots[3].name);
    clockConfigCopy(metricBConfig.suffix, sizeof(metricBConfig.suffix),
                    slotUnit(3));
    metricBConfig.decimals = slotDecimals(3);
    metricAColorScale = ClockMetricColorScale{};
    metricAColorScale.points[0].color = config.openMeteoSlots[2].color;
    metricBColorScale = ClockMetricColorScale{};
    metricBColorScale.points[0].color = config.openMeteoSlots[3].color;
    leftValueColorScale = ClockMetricColorScale{};
    leftValueColorScale.points[0].color = config.openMeteoSlots[0].color;
    rightValueColorScale = ClockMetricColorScale{};
    rightValueColorScale.points[0].color = config.openMeteoSlots[1].color;
    strlcpy(outsideUnit, slotUnit(0), sizeof(outsideUnit));
    strlcpy(roomUnit, slotUnit(1), sizeof(roomUnit));
    outsideDecimals = slotDecimals(0);
    roomDecimals = slotDecimals(1);
  } else {
    strlcpy(outsideUnit, leftValueConfig.suffix, sizeof(outsideUnit));
    strlcpy(roomUnit, rightValueConfig.suffix, sizeof(roomUnit));
    outsideDecimals = leftValueConfig.decimals;
    roomDecimals = rightValueConfig.decimals;
  }
  for (uint8_t i = 0; i < 2; ++i) {
    clockConfigCopy(retroSideConfigs[i].name, sizeof(retroSideConfigs[i].name),
                    openMeteo ? config.openMeteoSlots[i].name : (i == 0 ? config.leftSide.name : config.rightSide.name));
    clockConfigCopy(retroSideConfigs[i].suffix, sizeof(retroSideConfigs[i].suffix), i == 0 ? outsideUnit : roomUnit);
    retroSideConfigs[i].decimals = i == 0 ? outsideDecimals : roomDecimals;
  }
  automaticDayNightEnabled = config.automaticDayNight;
  const bool timeColonModeChanged =
      timeColonEffect != config.timeColonEffect;
  timeColonEffect = constrain(
      config.timeColonEffect, static_cast<uint8_t>(CLOCK_TIME_COLON_STEADY),
      static_cast<uint8_t>(CLOCK_TIME_COLON_FADE));
  secondRingEnabled = config.secondRingEnabled;
  secondEffect = constrain(
      config.secondEffect, static_cast<uint8_t>(CLOCK_SECOND_EFFECT_DOTS),
      static_cast<uint8_t>(CLOCK_SECOND_EFFECT_COMET));
  secondRingBackgroundColor = config.secondRingBackgroundColor & 0xFFFFFF;
  secondRingBackgroundBrightness = config.secondRingBackgroundBrightness;
  secondRingBackgroundDotSize =
      constrain(config.secondRingBackgroundDotSize, 1, 10);
  secondDotSize = constrain(config.secondDotSize, 1, 10);
  secondDotColor = config.secondDotColor & 0xFFFFFF;
  secondDotBrightness = config.secondDotBrightness;
  timeColor = config.timeColor & 0xFFFFFF;
  dateColor = config.dateColor & 0xFFFFFF;
  timeFont = constrain(config.timeFont,
                       static_cast<uint8_t>(CLOCK_TIME_FONT_BARLOW),
                       static_cast<uint8_t>(CLOCK_TIME_FONT_DOTO));
  lv_obj_set_style_text_font(timeLabel, configuredTimeFont(), 0);
  if (timeColonModeChanged) renderTimeColon(millis(), true);
  alignCenter(timeLabel, 0, -105);
  leftWeatherIconColor =
      (openMeteo ? config.openMeteoSlots[0].color
                 : config.leftWeatherIconColor) &
      0xFFFFFF;
  rightWeatherIconColor = config.rightWeatherIconColor & 0xFFFFFF;
  animatedWeatherIconsEnabled = config.animatedWeatherIcons;
  automaticFirmwareUpdateEnabled = config.automaticFirmwareUpdate;
  configuredWeatherIconStyle = constrain(
      config.weatherIconStyle,
      static_cast<uint8_t>(CLOCK_WEATHER_ICON_STYLE_MONOCHROME),
      static_cast<uint8_t>(CLOCK_WEATHER_ICON_STYLE_LINE));
  outsideUsesWeatherIcon = openMeteo || strcmp(config.leftSide.icon, "weather") == 0;
  roomUsesWeatherIcon = !openMeteo && strcmp(config.rightSide.icon, "weather") == 0;
  weatherConfigured = openMeteo || config.weatherEntityId[0] != '\0';
  outsideConfigured = openMeteo || config.leftSide.temperatureEntityId[0] != '\0';
  roomConfigured = openMeteo || config.rightSide.temperatureEntityId[0] != '\0';
  metricAConfigured = openMeteo || config.metricA.entityId[0] != '\0';
  metricBConfigured = openMeteo || config.metricB.entityId[0] != '\0';
  ensureWeatherAnimationDecoders();
  savedDayBrightness = constrain(config.dayBrightness, 1, 100);
  savedNightBrightness = constrain(config.nightBrightness, 1, 100);
  if (brightnessPreviewCallback != nullptr) {
    brightnessPreviewCallback(nightModeEnabled ? savedNightBrightness
                                               : savedDayBrightness);
  }
  renderSecondRing(millis());
  if (nightVisualChanged) {
    if (analogLayoutEnabled() && wasRedNight != redNightVisualEnabled()) {
      rebuildAnalogDialCache();
      if (analogDialLayer != nullptr) lv_obj_invalidate(analogDialLayer);
      invalidateAnalogHands();
    }
    applyDashboardColors();
  }
  lv_label_set_text(outsideTitleLabel, openMeteo
                                           ? config.openMeteoSlots[0].name
                                           : config.leftSide.name[0] == '\0'
                                           ? (englishLanguage() ? "ROOM" : "MÍSTNOST")
                                           : config.leftSide.name);
  alignCenter(outsideTitleLabel, -122, 5);
  setObjectVisible(outsideTitleLabel, outsideConfigured);
  setObjectVisible(outsideIntegerLabel, outsideConfigured);
  setObjectVisible(outsideDecimalLabel, outsideConfigured);
  setObjectVisible(outsideUnitLabel, outsideConfigured);
  lv_label_set_text(roomTitleLabel, openMeteo
                                        ? config.openMeteoSlots[1].name
                                        : config.rightSide.name[0] == '\0'
                                        ? (englishLanguage() ? "ROOM" : "MÍSTNOST")
                                        : config.rightSide.name);
  alignCenter(roomTitleLabel, 127, 5);
  setObjectVisible(roomTitleLabel, roomConfigured);
  setObjectVisible(roomIntegerLabel, roomConfigured);
  setObjectVisible(roomDecimalLabel, roomConfigured);
  setObjectVisible(roomUnitLabel, roomConfigured);
  const char *outsideIconGlyph = roomIconGlyph(openMeteo ? "weather" : config.leftSide.icon);
  lv_label_set_text(outsideIconLabel, outsideIconGlyph);
  if (!outsideConfigured || outsideIconGlyph[0] == '\0') {
    lv_obj_add_flag(outsideIconLabel, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(outsideIconLabel, LV_OBJ_FLAG_HIDDEN);
    alignCenter(outsideIconLabel, -142, 107);
  }
  const char *roomIconGlyphValue = roomIconGlyph(openMeteo ? "none" : config.rightSide.icon);
  lv_label_set_text(roomIconLabel, roomIconGlyphValue);
  if (!roomConfigured || roomIconGlyphValue[0] == '\0') {
    lv_obj_add_flag(roomIconLabel, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(roomIconLabel, LV_OBJ_FLAG_HIDDEN);
    alignCenter(roomIconLabel, 142, 107);
  }
  lv_label_set_text(co2TitleLabel, metricAConfig.name);
  lv_label_set_text(humidityTitleLabel, metricBConfig.name);
  setObjectVisible(co2TitleLabel, metricAConfigured);
  setObjectVisible(co2ValueLabel, metricAConfigured);
  setObjectVisible(co2UnitLabel, metricAConfigured);
  setObjectVisible(humidityTitleLabel, metricBConfigured);
  setObjectVisible(humidityValueLabel, metricBConfigured);
  setObjectVisible(humidityUnitLabel, metricBConfigured);
  if (analogLayoutEnabled()) {
    lv_obj_clear_flag(analogDialLayer, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(analogHandsLayer, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(analogMetricDivider, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(analogOutsideTitleLabel,
                      lv_label_get_text(outsideTitleLabel));
    lv_label_set_text(analogRoomTitleLabel, lv_label_get_text(roomTitleLabel));
    lv_label_set_text(analogMetricATitleLabel, metricAConfig.name);
    lv_label_set_text(analogMetricBTitleLabel, metricBConfig.name);
    alignCenter(analogOutsideTitleLabel, -112, -8);
    alignCenter(analogRoomTitleLabel, 112, -8);
    lv_obj_update_layout(analogMetricATitleLabel);
    lv_obj_update_layout(analogMetricBTitleLabel);
    lv_obj_update_layout(analogMetricAValueLabel);
    lv_obj_update_layout(analogMetricBValueLabel);
    lv_obj_update_layout(analogMetricAUnitLabel);
    lv_obj_update_layout(analogMetricBUnitLabel);
    alignAnalogMetricLine(analogMetricATitleLabel, analogMetricAValueLabel,
                          analogMetricAUnitLabel, 98);
    alignAnalogMetricLine(analogMetricBTitleLabel, analogMetricBValueLabel,
                          analogMetricBUnitLabel, 140, 4);
    updateAnalogMetricDivider();

    setObjectVisible(analogOutsideTitleLabel, outsideConfigured);
    setObjectVisible(analogOutsideValueLabel, outsideConfigured);
    setObjectVisible(analogOutsideDecimalLabel, outsideConfigured);
    setObjectVisible(analogOutsideUnitLabel, outsideConfigured);
    setObjectVisible(analogRoomTitleLabel, roomConfigured);
    setObjectVisible(analogRoomValueLabel, roomConfigured);
    setObjectVisible(analogRoomDecimalLabel, roomConfigured);
    setObjectVisible(analogRoomUnitLabel, roomConfigured);
    setObjectVisible(analogMetricATitleLabel, metricAConfigured);
    setObjectVisible(analogMetricAValueLabel, metricAConfigured);
    setObjectVisible(analogMetricAUnitLabel, metricAConfigured);
    setObjectVisible(analogMetricBTitleLabel, metricBConfigured);
    setObjectVisible(analogMetricBValueLabel, metricBConfigured);
    setObjectVisible(analogMetricBUnitLabel, metricBConfigured);

    lv_obj_t *digitalOnly[] = {
        timeLabel, timePeriodLabel, outsideTitleLabel,   outsideIntegerLabel,
        outsideDecimalLabel, outsideUnitLabel,   roomTitleLabel,
        roomIntegerLabel,   roomDecimalLabel,    roomUnitLabel,
        outsideIconLabel,   co2TitleLabel,       co2ValueLabel,
        co2UnitLabel,       humidityTitleLabel,  humidityValueLabel,
        humidityUnitLabel,  roomWeatherImage,    weatherAnimation,
        roomWeatherAnimation, roomIconLabel, digitalAirArc,
        digitalAirStem, digitalAirLeftLeg, digitalAirRightLeg,
        digitalMetricDivider, digitalBottomDivider,
    };
    for (lv_obj_t *object : digitalOnly)
      lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_text_font(dateLabel, &clock_czech_20, 0);
    alignCenter(dateLabel, 0, -132);
    alignCenter(weatherImage, 0, -70);
    alignCenter(weatherAnimation, 0, -70);
  } else {
    lv_obj_t *analogOnly[] = {
        analogDialLayer,          analogHandsLayer,
        analogOutsideTitleLabel, analogOutsideValueLabel,
        analogOutsideDecimalLabel, analogOutsideUnitLabel,
        analogRoomTitleLabel,    analogRoomValueLabel,
        analogRoomDecimalLabel,  analogRoomUnitLabel,
        analogMetricATitleLabel, analogMetricAValueLabel,
        analogMetricAUnitLabel,  analogMetricBTitleLabel,
        analogMetricBValueLabel, analogMetricBUnitLabel,
        analogMetricDivider,
    };
    for (lv_obj_t *object : analogOnly)
      lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(timeLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalAirArc, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalAirStem, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalAirLeftLeg, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalAirRightLeg, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalMetricDivider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(digitalBottomDivider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_text_font(dateLabel, &clock_czech_18, 0);
    lv_obj_set_style_text_letter_space(dateLabel, 4, 0);
    alignCenter(dateLabel, 0, -43);
    alignCenter(weatherImage, -142, 107);
    alignCenter(weatherAnimation, -142, 107);
    alignCenter(roomWeatherImage, 142, 107);
    alignCenter(roomWeatherAnimation, 142, 107);
  }
  lv_obj_set_pos(dashboardContent, 0, analogLayoutEnabled() ? 0 : -10);
  alignConnectionStatusIcons();
  renderSecondRing(millis());
  clockDashboardUpdate(currentValues);
  retroLcdRaise();
  if (activeClockStyle == CLOCK_STYLE_FORECAST) {
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
    forecastDialUpdate(redNightVisualEnabled());
    return;
  }
  if (retroLcdEnabled()) {
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
  }
}

void clockDashboardApplyAppearance(const ClockAppearanceConfig &appearance) {
  const bool fahrenheit = displaysFahrenheit(appearance.unitProfile, appearance.useFahrenheit);
  const bool unitsChanged = displayUnitProfile != appearance.unitProfile || displayFahrenheit != fahrenheit;
  displayUnitProfile = appearance.unitProfile;
  displayFahrenheit = fahrenheit;
  forecastDialSetTemperatureUnit(fahrenheit ? TemperatureUnit::Fahrenheit : TemperatureUnit::Celsius);
  retroLcdSet12HourFormat(appearance.use12HourFormat);
  retroLcdSetFixedWeekday(appearance.retroFixedWeekday);
  retroLcdSetDateStyle(appearance.retroDateFormat);
  animatedScreenTransitions = appearance.animatedScreenTransitions;
  retroProgressSource = constrain(appearance.retroProgressSource, 0, 4);
  retroProgressSegments = constrain(appearance.retroProgressSegments, 5, 50);
  retroProgressMin = appearance.retroProgressMin;
  retroProgressMax = appearance.retroProgressMax;
  retroSources[0] = constrain(appearance.retroLeftSource, 0, 4);
  retroSources[1] = constrain(appearance.retroRightSource, 0, 4);
  retroLcdSetDigitPlaces(appearance.retroMetricADigits, appearance.retroMetricBDigits);
  retroLcdSetColors(appearance.retroBackgroundColor, appearance.retroForegroundColor);
  retroLcdSetGhostOpacity(appearance.retroGhostOpacity);
  retroLcdSetWeatherStyle(appearance.retroWeatherRaster);
  const uint8_t style = constrain(
      appearance.style, static_cast<uint8_t>(CLOCK_STYLE_DIGITAL),
      static_cast<uint8_t>(CLOCK_STYLE_FORECAST));
  const uint32_t backgroundColor = appearance.analogBackgroundColor & 0xFFFFFF;
  const uint32_t tone = appearance.analogToneColor & 0xFFFFFF;
  const uint32_t handTone = appearance.analogHandToneColor & 0xFFFFFF;
  const uint32_t accentColor =
      appearance.analogCardinalAccentColor & 0xFFFFFF;
  const bool accentsEnabled = appearance.analogCardinalAccentsEnabled;
  const bool outlineHandsEnabled = appearance.analogOutlineHandsEnabled;
  const bool monochromeValuesEnabled =
      appearance.analogMonochromeValuesEnabled;
  const bool valuesAboveHandsEnabled =
      appearance.analogValuesAboveHandsEnabled;
  const uint32_t appearanceDateColor =
      appearance.analogDateColor & 0xFFFFFF;
  const uint32_t weatherColor =
      appearance.monochromeWeatherIconColor & 0xFFFFFF;
  if (activeClockStyle == style && digitalDividerColor == (appearance.digitalDividerColor & 0xFFFFFF) && analogToneColor == tone &&
      analogHandToneColor == handTone && analogBackgroundColor == backgroundColor &&
      analogCardinalAccentColor == accentColor &&
      analogCardinalAccentsEnabled == accentsEnabled &&
      analogTintedHandsEnabled == appearance.analogTintedHandsEnabled &&
      analogTintedDialEnabled == appearance.analogTintedDialEnabled &&
      analogOutlineHandsEnabled == outlineHandsEnabled &&
      analogMonochromeValuesEnabled == monochromeValuesEnabled &&
      analogValuesAboveHandsEnabled == valuesAboveHandsEnabled &&
      analogDateColor == appearanceDateColor &&
      monochromeWeatherIconColor == weatherColor &&
      dashboardContent != nullptr) {
    if (unitsChanged) clockDashboardUpdate(currentValues);
    return;
  }
  const bool styleChanged = activeClockStyle != style;
  if (styleChanged && dashboardContent) retroLcdEnable(dashboardContent, style == CLOCK_STYLE_RETRO_LCD);
  const bool valueLayerChanged =
      analogValuesAboveHandsEnabled != valuesAboveHandsEnabled;
  const bool dialAppearanceChanged = analogTintedDialEnabled != appearance.analogTintedDialEnabled || analogToneColor != tone ||
      (analogBackgroundColor != backgroundColor && !backgroundVisible() && !redNightVisualEnabled()) ||
                                     analogCardinalAccentColor != accentColor ||
                                     analogCardinalAccentsEnabled !=
                                         accentsEnabled;
  activeClockStyle = style;
  forecastDialSetVisible(style == CLOCK_STYLE_FORECAST);
  if (dashboardContent) {
    if (style == CLOCK_STYLE_FORECAST) lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
  }
  digitalDividerColor = appearance.digitalDividerColor & 0xFFFFFF;
  analogBackgroundColor = backgroundColor;
  analogToneColor = tone;
  analogHandToneColor = handTone;
  analogCardinalAccentColor = accentColor;
  analogCardinalAccentsEnabled = accentsEnabled;
  analogTintedHandsEnabled = appearance.analogTintedHandsEnabled;
  analogTintedDialEnabled = appearance.analogTintedDialEnabled;
  analogOutlineHandsEnabled = outlineHandsEnabled;
  analogMonochromeValuesEnabled = monochromeValuesEnabled;
  analogValuesAboveHandsEnabled = valuesAboveHandsEnabled;
  analogDateColor = appearanceDateColor;
  monochromeWeatherIconColor = weatherColor;
  if (dashboardContent == nullptr || !dashboardRuntimeConfigAvailable) return;
  clockDashboardApplyConfiguration(dashboardRuntimeConfig);
  updateAnalogValueLayerOrder();
  retroLcdRaise();
  if (styleChanged && !retroLcdEnabled() && style != CLOCK_STYLE_FORECAST) {
    if (leftWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    if (rightWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
  }
  if (analogLayoutEnabled() && (styleChanged || dialAppearanceChanged))
    rebuildAnalogDialCache();
  applyDashboardColors();
  displayDriverSetPartialRefresh(
      partialLayoutEnabled(), partialLayoutEnabled() && valueLayerChanged);
  if (analogDialLayer != nullptr && analogLayoutEnabled())
    lv_obj_invalidate(analogDialLayer);
  invalidateAnalogHands();
}

void clockDashboardSwipeAppearance(const ClockAppearanceConfig &appearance,
                                   int8_t direction) {
  if (!clockDashboardAutomaticRotationAllowed() || radarVisible) return;
  const bool canSlide = beginPageSlide(direction, true);
  clockDashboardApplyAppearance(appearance);
  // Změna layoutu může zapnout částečný refresh; přechod potřebuje celou plochu.
  displayDriverSetPartialRefresh(false);
  completePageSlidePreparation(canSlide);
}

void clockDashboardShowAlarmClock(const ClockAppearanceConfig &appearance) {
  if (pageSlideActive) finishPageSlide(nullptr);
  closeSettings(false);
  const bool wasRadar = radarVisible;
  radarVisible = false;
  lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
  ClockAppearanceConfig face = appearance;
  if (face.style == CLOCK_STYLE_FORECAST) face.style = CLOCK_STYLE_DIGITAL;
  clockDashboardApplyAppearance(face);
  forecastDialSetVisible(false);
  lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(dashboardContent);
  if (wasRadar && radarVisibilityCallback) radarVisibilityCallback(false);
  clockDashboardUpdate(currentValues);
  displayDriverDiscardTouchUntilRelease();
  lv_obj_invalidate(lv_scr_act());
}

void clockDashboardSwipePage(const ClockAppearanceConfig &appearance, bool radar, int8_t direction) {
  if (!clockDashboardAutomaticRotationAllowed()) return;
  const bool canSlide = beginPageSlide(direction, false);
  const bool wasRadar = radarVisible;
  radarVisible = radar;
  if (!radar) clockDashboardApplyAppearance(appearance);
  if (radar) {
    forecastDialSetVisible(false);
    lv_obj_add_flag(radarCanvas, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(radarProgressBar, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(radarStatusLabel, englishLanguage() ? "LOADING RADAR" : "NAČÍTÁNÍ RADARU");
    lv_obj_clear_flag(radarStatusLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(radarPage);
  } else {
    lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    if (appearance.style != CLOCK_STYLE_FORECAST) {
      lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
      lv_obj_move_foreground(dashboardContent);
    }
    forecastDialSetVisible(appearance.style == CLOCK_STYLE_FORECAST);
    clockDashboardUpdate(currentValues);
  }
  if (wasRadar != radar && radarVisibilityCallback) radarVisibilityCallback(radar);
  displayDriverSetPartialRefresh(false);
  completePageSlidePreparation(canSlide);
}

struct MetricPresentation {
  DisplayReading reading;
  const char *automaticName;
};

static void displayMetricReadings(const ClockValues &values,
                                  MetricPresentation (&readings)[CLOCK_METRIC_COUNT]) {
  const struct {
    bool custom;
    const char *preset;
    const char *suffix;
    const char *name;
  } metrics[CLOCK_METRIC_COUNT] = {
      {leftValueConfig.custom, leftValueConfig.preset, outsideUnit, dashboardRuntimeConfig.leftSide.name},
      {rightValueConfig.custom, rightValueConfig.preset, roomUnit, dashboardRuntimeConfig.rightSide.name},
      {metricAConfig.custom, metricAConfig.preset, metricAConfig.suffix, metricAConfig.name},
      {metricBConfig.custom, metricBConfig.preset, metricBConfig.suffix, metricBConfig.name},
  };
  const bool fromHomeAssistant = dashboardRuntimeConfig.dataSource == CLOCK_DATA_SOURCE_HOME_ASSISTANT;
  for (size_t slot = 0; slot < CLOCK_METRIC_COUNT; ++slot) {
    const auto &metric = metrics[slot];
    const auto &reading = values.metrics[slot];
    const bool automatic = fromHomeAssistant && !metric.custom && strcmp(metric.preset, "auto") == 0;
    const auto quantity = fromHomeAssistant
        ? homeAssistantWeatherQuantity(metric.custom, metric.preset, metric.suffix, reading.quantity)
        : reading.quantity;
    const bool useSourceSuffix = reading.sourceUnit[0] && !fromHomeAssistant &&
                                 displayUnitProfile != WeatherUnitProfile::Legacy;
    const char *suffix = automatic || useSourceSuffix ? reading.sourceUnit : metric.suffix;
    readings[slot].reading = weatherMetricForDisplay(
        reading.value, reading.sourceUnit, suffix, quantity, displayUnitProfile, displayFahrenheit);
    readings[slot].automaticName = automatic ? homeAssistantMetricName(
        metric.name, reading.entityName, englishLanguage() ? "VALUE" : "HODNOTA") : nullptr;
  }
}

static bool updateAutomaticMetricTitle(lv_obj_t *label, const MetricPresentation &metric,
                                       lv_coord_t availableWidth) {
  const char *name = metric.automaticName;
  if (!name) return false;
  const lv_font_t *font = lv_obj_get_style_text_font(label, 0);
  const lv_coord_t letterSpacing = lv_obj_get_style_text_letter_space(label, 0);
  size_t length = strlen(name);
  if (lv_txt_get_width(name, length, font, letterSpacing, LV_TEXT_FLAG_NONE) <= availableWidth)
    return setLabelTextIfChanged(label, name);

  char shortened[CLOCK_ROOM_NAME_LENGTH + 3];
  do {
    --length;
    while (length && (static_cast<uint8_t>(name[length]) & 0xC0) == 0x80) --length;
    memcpy(shortened, name, length);
    memcpy(shortened + length, "...", 4);
  } while (length && lv_txt_get_width(shortened, length + 3, font, letterSpacing,
                                      LV_TEXT_FLAG_NONE) > availableWidth);
  return setLabelTextIfChanged(label, shortened);
}

static void updateRetroValues(const ClockValues &values) {
  ClockMetricConfig configs[CLOCK_METRIC_COUNT] = {
      retroSideConfigs[0], retroSideConfigs[1], metricAConfig, metricBConfig};
  MetricPresentation readings[CLOCK_METRIC_COUNT];
  displayMetricReadings(values, readings);
  for (size_t slot = 0; slot < CLOCK_METRIC_COUNT; ++slot) {
    const auto &metric = readings[slot];
    if (metric.reading.unit != configs[slot].suffix)
      clockConfigCopy(configs[slot].suffix, sizeof(configs[slot].suffix), metric.reading.unit);
    if (metric.automaticName)
      copyHomeAssistantMetricText(metric.automaticName, configs[slot].name, sizeof(configs[slot].name));
  }
  const bool progressEnabled = retroProgressSource < CLOCK_METRIC_COUNT;
  retroLcdSetProgress(progressEnabled ? &configs[retroProgressSource] : nullptr,
                      progressEnabled ? values.metrics[retroProgressSource].value : NAN,
                      retroProgressMin, retroProgressMax, retroProgressSegments);
  retroLcdSetWeather(retroSources[0] == 4, retroSources[1] == 4,
                     weatherConfigured ? openWeatherIconForCode(values.weatherCode, values.weatherIsDay) : nullptr);
  const uint8_t left = retroSources[0] < CLOCK_METRIC_COUNT ? retroSources[0] : CLOCK_METRIC_LEFT;
  const uint8_t right = retroSources[1] < CLOCK_METRIC_COUNT ? retroSources[1] : CLOCK_METRIC_RIGHT;
  ClockValues mapped = values;
  mapped.metrics[CLOCK_METRIC_A].value = readings[left].reading.value;
  mapped.metrics[CLOCK_METRIC_B].value = readings[right].reading.value;
  retroLcdUpdate(mapped, configs[left], configs[right], englishLanguage(),
                 redNightVisualEnabled(), wifiConnected, webActive, alarmArmed, alarmSkipVisible);
}

void clockDashboardUpdate(const ClockValues &input) {
  char text[32];
  currentValues = input;
  ClockValues values = input;
  if (sunnyAnimationTest) { values.weatherCode = 800; values.weatherIsDay = true; }
  if (firmwareUpdateActive) return;
  // Vyhodnoť automatiku před předčasnými návraty jednotlivých ciferníků,
  // také při jejím zapnutí během již probíhající noci.
  if (automaticDayNightEnabled && currentValues.sunStateAvailable) {
    const bool lightForcesDay = currentValues.dayNightLightStateAvailable &&
                                currentValues.dayNightLightOn;
    const bool desiredNightMode = !currentValues.weatherIsDay && !lightForcesDay;
    if (nightModeEnabled != desiredNightMode) {
      // Setter znovu vykreslí aktuální hodnoty již v cílovém režimu.
      clockDashboardSetNightMode(desiredNightMode);
      return;
    }
  }
  if (activeClockStyle == CLOCK_STYLE_FORECAST) {
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
    ForecastHour current = resolveForecastCurrent(forecastHomeAssistantEnabled,
        values.forecastWeather, values.forecastTemperatureOverrideC, hourlyForecastSnapshot().current);
    if (sunnyAnimationTest) { current.weatherCode = 800; current.isDay = true; }
    char key[48] = "";
    const bool matches = weatherAnimationAssetKey(key, sizeof(key), current.weatherCode,
        current.isDay, clockDashboardWeatherIconStyle(configuredWeatherIconStyle)) &&
        strcmp(key, weatherAnimationKey) == 0;
    forecastDialSetWeather(current.weatherCode, current.isDay, current.temperature,
        animatedWeatherIconsEnabled && weatherAnimationAvailable && !weatherAnimationRevealPending && matches);
    forecastDialUpdate(redNightVisualEnabled());
    return;
  }
  if (retroLcdEnabled()) {
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
    updateRetroValues(values);
    return;
  }

  const lv_img_dsc_t *weatherIcon =
      openWeatherIconForCode(values.weatherCode, values.weatherIsDay);
  MetricPresentation readings[CLOCK_METRIC_COUNT];
  displayMetricReadings(values, readings);
  const auto &outside = readings[CLOCK_METRIC_LEFT].reading;
  const auto &room = readings[CLOCK_METRIC_RIGHT].reading;
  const auto &metricA = readings[CLOCK_METRIC_A].reading;
  const auto &metricB = readings[CLOCK_METRIC_B].reading;
  if (analogLayoutEnabled()) {
    lv_obj_add_flag(roomWeatherAnimation, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(roomWeatherImage, LV_OBJ_FLAG_HIDDEN);
    char desiredAnimationKey[48] = "";
    const uint8_t effectiveWeatherIconStyle =
        clockDashboardWeatherIconStyle(configuredWeatherIconStyle);
    const bool hasDesiredAnimation = weatherAnimationAssetKey(
        desiredAnimationKey, sizeof(desiredAnimationKey), values.weatherCode,
        values.weatherIsDay, effectiveWeatherIconStyle);
    const bool useAnimation =
        animatedWeatherIconsEnabled && weatherAnimationAvailable &&
        !weatherAnimationRevealPending && hasDesiredAnimation &&
        strcmp(desiredAnimationKey, weatherAnimationKey) == 0;
    if (!weatherConfigured || weatherIcon == nullptr || useAnimation) {
      lv_obj_add_flag(weatherImage, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_img_set_src(weatherImage, weatherIcon);
      lv_img_set_zoom(weatherImage, 256);
      alignCenter(weatherImage, 0, -70);
      lv_obj_clear_flag(weatherImage, LV_OBJ_FLAG_HIDDEN);
    }
    if (weatherConfigured && useAnimation) {
      alignCenter(weatherAnimation, 0, -70);
      lv_obj_clear_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);
    }

    if (updateAutomaticMetricTitle(analogOutsideTitleLabel, readings[CLOCK_METRIC_LEFT], 190))
      alignCenter(analogOutsideTitleLabel, -112, -8);
    if (updateAutomaticMetricTitle(analogRoomTitleLabel, readings[CLOCK_METRIC_RIGHT], 190))
      alignCenter(analogRoomTitleLabel, 112, -8);
    const bool titleAChanged = updateAutomaticMetricTitle(analogMetricATitleLabel, readings[CLOCK_METRIC_A], 165);
    const bool titleBChanged = updateAutomaticMetricTitle(analogMetricBTitleLabel, readings[CLOCK_METRIC_B], 150);
    setAnalogTemperature(analogOutsideValueLabel, analogOutsideDecimalLabel,
                         analogOutsideUnitLabel, outside.value,
                         outsideDecimals, outside.unit, -112, 28);
    setAnalogTemperature(analogRoomValueLabel, analogRoomDecimalLabel,
                         analogRoomUnitLabel, room.value,
                         roomDecimals, room.unit, 112, 28);
    const bool metricAChanged = setAnalogValue(
        analogMetricAValueLabel, analogMetricAUnitLabel, metricA.value,
        metricAConfig.decimals, metricA.unit, 28, 98);
    const bool metricBChanged = setAnalogValue(
        analogMetricBValueLabel, analogMetricBUnitLabel, metricB.value,
        metricBConfig.decimals, metricB.unit, 28, 140);
    if (metricAChanged || titleAChanged)
      alignAnalogMetricLine(analogMetricATitleLabel, analogMetricAValueLabel,
                            analogMetricAUnitLabel, 98);
    if (metricBChanged || titleBChanged)
      alignAnalogMetricLine(analogMetricBTitleLabel, analogMetricBValueLabel,
                            analogMetricBUnitLabel, 140, 4);
    if (metricAChanged || metricBChanged || titleAChanged || titleBChanged) updateAnalogMetricDivider();
    applyAnalogColors();
    applyConnectionStatusColors();
    return;
  }
  char desiredAnimationKey[48] = "";
  const uint8_t effectiveWeatherIconStyle =
      clockDashboardWeatherIconStyle(configuredWeatherIconStyle);
  const bool hasDesiredAnimation = weatherAnimationAssetKey(
      desiredAnimationKey, sizeof(desiredAnimationKey), values.weatherCode,
      values.weatherIsDay, effectiveWeatherIconStyle);
  const bool useAnimation = animatedWeatherIconsEnabled &&
                            weatherAnimationAvailable &&
                            !weatherAnimationRevealPending &&
                            hasDesiredAnimation &&
                            strcmp(desiredAnimationKey, weatherAnimationKey) == 0;
  if (!outsideConfigured || !weatherConfigured || !outsideUsesWeatherIcon ||
      weatherIcon == nullptr || useAnimation) {
    lv_obj_add_flag(weatherImage, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_img_set_src(weatherImage, weatherIcon);
    lv_obj_clear_flag(weatherImage, LV_OBJ_FLAG_HIDDEN);
  }

  if (!roomConfigured || !weatherConfigured || !roomUsesWeatherIcon ||
      weatherIcon == nullptr || useAnimation) {
    lv_obj_add_flag(roomWeatherImage, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_img_set_src(roomWeatherImage, weatherIcon);
    lv_obj_clear_flag(roomWeatherImage, LV_OBJ_FLAG_HIDDEN);
  }

  if (outsideConfigured && weatherConfigured && outsideUsesWeatherIcon &&
      useAnimation) {
    lv_obj_clear_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);
  }
  if (roomConfigured && weatherConfigured && roomUsesWeatherIcon &&
      useAnimation) {
    lv_obj_clear_flag(roomWeatherAnimation, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(roomWeatherAnimation, LV_OBJ_FLAG_HIDDEN);
  }

  if (updateAutomaticMetricTitle(outsideTitleLabel, readings[CLOCK_METRIC_LEFT], 190))
    alignCenter(outsideTitleLabel, -122, 5);
  if (updateAutomaticMetricTitle(roomTitleLabel, readings[CLOCK_METRIC_RIGHT], 190))
    alignCenter(roomTitleLabel, 127, 5);
  if (updateAutomaticMetricTitle(co2TitleLabel, readings[CLOCK_METRIC_A], 200))
    alignCenter(co2TitleLabel, 0, 69);
  updateAutomaticMetricTitle(humidityTitleLabel, readings[CLOCK_METRIC_B], 145);
  setTopValue(outside, outsideDecimals, 118,
              outsideIntegerLabel, outsideDecimalLabel, outsideUnitLabel);
  setTopValue(room, roomDecimals, 367, roomIntegerLabel,
              roomDecimalLabel, roomUnitLabel);
  const lv_color_t outsideValueColor =
      redNightVisualEnabled()
          ? COLOR_ERROR
          : metricColorForValue(values.metrics[CLOCK_METRIC_LEFT].value,
                                leftValueColorScale);
  const lv_color_t roomValueColor =
      redNightVisualEnabled()
          ? COLOR_ERROR
          : metricColorForValue(values.metrics[CLOCK_METRIC_RIGHT].value,
                                rightValueColorScale);
  lv_obj_t *outsideValueLabels[] = {outsideTitleLabel, outsideIntegerLabel,
                                    outsideDecimalLabel, outsideUnitLabel};
  lv_obj_t *roomValueLabels[] = {roomTitleLabel, roomIntegerLabel,
                                 roomDecimalLabel, roomUnitLabel};
  for (lv_obj_t *label : outsideValueLabels)
    setTextColor(label, outsideValueColor);
  for (lv_obj_t *label : roomValueLabels) setTextColor(label, roomValueColor);

  formatMetricValue(text, sizeof(text), metricA.value,
                    metricAConfig.decimals);
  lv_label_set_text(co2ValueLabel, text);
  setLabelTextIfChanged(co2UnitLabel, metricA.unit);
  alignCo2Value();
  const lv_color_t co2Color =
      metricColorForValue(values.metrics[CLOCK_METRIC_A].value, metricAColorScale);
  lv_obj_set_style_text_color(co2TitleLabel, co2Color, 0);
  lv_obj_set_style_text_color(co2ValueLabel, co2Color, 0);
  lv_obj_set_style_text_color(co2UnitLabel, co2Color, 0);

  formatMetricValue(text, sizeof(text), metricB.value,
                    metricBConfig.decimals);
  lv_label_set_text(humidityValueLabel, text);
  setLabelTextIfChanged(humidityUnitLabel, metricB.unit);
  alignMetricBValue();
  const lv_color_t metricBValueColor =
      metricColorForValue(values.metrics[CLOCK_METRIC_B].value, metricBColorScale);
  lv_obj_set_style_text_color(humidityTitleLabel, metricBValueColor, 0);
  lv_obj_set_style_text_color(humidityValueLabel, metricBValueColor, 0);
  lv_obj_set_style_text_color(humidityUnitLabel, metricBValueColor, 0);

  const lv_color_t statusColor =
      values.homeAssistantOnline ? COLOR_AIR : COLOR_ERROR;
  lv_obj_set_style_text_color(statusLabel, statusColor, 0);
  applyDashboardColors();
}

void clockDashboardSetWeatherAnimation(const uint8_t *gifData, size_t size,
                                       const char *iconKey) {
  if (gifData == nullptr || size == 0 || iconKey == nullptr) return;
  weatherAnimationRevealPending = true;
  weatherAnimationRevealAt = millis() + WEATHER_ANIMATION_REVEAL_DELAY_MS;
  lv_obj_add_flag(weatherAnimation, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(roomWeatherAnimation, LV_OBJ_FLAG_HIDDEN);
  weatherAnimationSource = {};
  weatherAnimationSource.header.always_zero = 0;
  weatherAnimationSource.header.w = 84;
  weatherAnimationSource.header.h = 84;
  weatherAnimationSource.header.cf = LV_IMG_CF_RAW;
  weatherAnimationSource.data_size = size;
  weatherAnimationSource.data = gifData;
  forecastDialSetAnimation(&weatherAnimationSource);
  weatherAnimationAvailable = true;
  strlcpy(weatherAnimationKey, iconKey, sizeof(weatherAnimationKey));
  ensureWeatherAnimationDecoders();
  applyDashboardColors();
  clockDashboardUpdate(currentValues);
}

void maintainClockCaches() {
  const bool backgroundWanted = !redNightVisualEnabled() &&
      (activeClockStyle == CLOCK_STYLE_ANALOG || activeClockStyle == CLOCK_STYLE_DIGITAL) &&
      !clockDashboardRadarVisible();
  const auto &bgOptions = clockBackgroundActiveOptions();
  const bool backgroundEnabled = bgOptions.present && bgOptions.enabled && bgOptions.opacity;
  if (clockBackgroundPixels() && !backgroundEnabled)
    lv_img_cache_invalidate_src(&backgroundImage);
  // Keep the shared image resident across page changes. Explicit disabling still frees it.
  clockBackgroundSetResident(backgroundWanted || clockBackgroundPixels() != nullptr);
  if (!backgroundEnabled || !bgOptions.shadow || !bgOptions.shadowSpread) releaseShadowCache();
  if (chmiRadarServiceMemoryReclaimRequested()) {
    if (!backgroundWanted) {
      lv_img_cache_invalidate_src(&backgroundImage);
      clockBackgroundSetResident(false);
      releaseShadowCache();
    }
    if (!analogLayoutEnabled() || clockDashboardRadarVisible()) clearAnalogDialCache();
    chmiRadarServiceMemoryReclaimCompleted();
  }
}

void updateClockOnlyPresentation() {
  if (!dashboardContent || !analogDialLayer || !analogHandsLayer) return;
  const bool only = analogClockOnly();
  const bool detached = lv_obj_get_parent(analogDialLayer) == clockPage;
  if (only != detached) {
    lv_obj_set_parent(analogDialLayer, only ? clockPage : dashboardContent);
    lv_obj_set_parent(analogHandsLayer, only ? clockPage : dashboardContent);
    if (!only) {
      lv_obj_move_background(analogDialLayer);
      updateAnalogValueLayerOrder();
      if (retroLcdEnabled()) retroLcdRaise();
      // Settings cover the page with an overlay; the restored content must
      // already be visible underneath when that overlay is later closed.
      if (!radarVisible && activeClockStyle != CLOCK_STYLE_FORECAST)
        lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
      if (analogLayoutEnabled() && !retroLcdEnabled()) {
        lv_obj_clear_flag(analogDialLayer, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(analogHandsLayer, LV_OBJ_FLAG_HIDDEN);
      }
      if (animatedWeatherIconsEnabled) {
        if (leftWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
        if (rightWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
      }
      clockDashboardUpdate(currentValues);
    }
    lv_obj_invalidate(clockPage);
  }
  if (only) {
    // Hide the whole information layer: incoming values do not invalidate pixels.
    lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    for (lv_obj_t *layer : {analogDialLayer, analogHandsLayer}) {
      if (radarVisible || settingsVisible) lv_obj_add_flag(layer, LV_OBJ_FLAG_HIDDEN);
      else lv_obj_clear_flag(layer, LV_OBJ_FLAG_HIDDEN);
    }
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
  }
}

void clockDashboardLoop() {
  static uint32_t alarmRefresh = 0;
  if (millis() - alarmRefresh >= 1000) {
    alarmRefresh = millis(); updateAlarmControls();
  }
  if (firmwareUpdateActive) return;
  clockBackgroundLoop();
  updateClockOnlyPresentation();
  maintainClockCaches();
  static uint32_t previousBackgroundRevision = 0;
  static bool previousBackgroundVisible = false;
  static bool previousRadarVisible = false;
  if (previousBackgroundRevision != clockBackgroundRevision() ||
      previousBackgroundVisible != backgroundVisible() ||
      previousRadarVisible != clockDashboardRadarVisible()) {
    lv_img_cache_invalidate_src(&backgroundImage);
    previousBackgroundRevision = clockBackgroundRevision();
    previousBackgroundVisible = backgroundVisible();
    previousRadarVisible = clockDashboardRadarVisible();
    if (dashboardContent) {
      for (uint32_t i = 0; i < lv_obj_get_child_cnt(dashboardContent); ++i)
        lv_obj_refresh_ext_draw_size(lv_obj_get_child(dashboardContent, i));
    }
    if (analogLayoutEnabled()) rebuildAnalogDialCache();
    if (clockPage) lv_obj_invalidate(clockPage);
  }
  forecastDialUpdate(redNightVisualEnabled());
  preparePageSlide();
  if (retroLcdEnabled()) {
    updateRetroValues(currentValues);
  }
  const unsigned long now = millis();
  if (settingsVisible && settingsPageIndex == SETTINGS_PAGE_COUNT - 1 &&
      now - lastSettingsInfoRefreshAt >= 500) {
    lastSettingsInfoRefreshAt = now;
    char info[64];
    snprintf(info, sizeof(info),
             englishLanguage() ? "CPU: %u MHz   MEMORY: %lu kB"
                               : "CPU: %u MHz   PAMĚŤ: %lu kB",
             static_cast<unsigned>(getCpuFrequencyMhz()),
             static_cast<unsigned long>(ESP.getFreeHeap() / 1024));
    if (strcmp(displayedDeviceInfo, info) != 0) {
      strlcpy(displayedDeviceInfo, info, sizeof(displayedDeviceInfo));
      lv_label_set_text(deviceInfoLabel, displayedDeviceInfo);
      alignCenter(deviceInfoLabel, 0, -64);
    }
    const FirmwareUpdateSnapshot snapshot = firmwareUpdateServiceSnapshot();
    char statusText[160] = "";
    switch (snapshot.state) {
      case FirmwareUpdateState::Checking:
        strlcpy(statusText,
                englishLanguage() ? "CHECKING FOR UPDATE"
                                  : "KONTROLUJI AKTUALIZACI",
                sizeof(statusText));
        break;
      case FirmwareUpdateState::Available:
        snprintf(statusText, sizeof(statusText),
                 englishLanguage() ? "NEW VERSION  %s" : "NOVÁ VERZE  %s",
                 snapshot.serverVersion);
        break;
      case FirmwareUpdateState::Current:
        strlcpy(statusText,
                englishLanguage() ? "FIRMWARE IS UP TO DATE"
                                  : "FIRMWARE JE AKTUÁLNÍ",
                sizeof(statusText));
        break;
      case FirmwareUpdateState::Downloading:
        strlcpy(statusText,
                englishLanguage() ? "DOWNLOADING UPDATE"
                                  : "STAHUJI AKTUALIZACI",
                sizeof(statusText));
        break;
      case FirmwareUpdateState::Failed:
        strlcpy(statusText,
                englishLanguage() ? "UPDATE CHECK FAILED"
                                  : "KONTROLA SELHALA",
                sizeof(statusText));
        break;
      case FirmwareUpdateState::Restarting:
        strlcpy(statusText,
                englishLanguage() ? "RESTARTING DEVICE"
                                  : "RESTARTUJI ZAŘÍZENÍ",
                sizeof(statusText));
        break;
      default:
        strlcpy(statusText,
                snapshot.installationSupported
                    ? (englishLanguage() ? "UPDATE NOT CHECKED"
                                         : "AKTUALIZACE NEZKONTROLOVÁNA")
                    : (englishLanguage() ? "OTA IN RELEASE ONLY"
                                         : "OTA JEN V RELEASE"),
                sizeof(statusText));
        break;
    }
    if (strcmp(displayedFirmwareStatus, statusText) != 0) {
      strlcpy(displayedFirmwareStatus, statusText,
              sizeof(displayedFirmwareStatus));
      lv_label_set_text(firmwareStatusLabel, displayedFirmwareStatus);
      alignCenter(firmwareStatusLabel, 0, 123);
    }
    const bool canInstall = snapshot.updateAvailable &&
                            snapshot.installationSupported && !snapshot.busy;
    if (displayedCanInstall != canInstall) {
      displayedCanInstall = canInstall;
      setObjectVisible(firmwareInstallButton, canInstall);
      setObjectVisible(firmwareCheckButton, !canInstall);
    }
  }
  if (weatherAnimationRevealPending &&
      static_cast<long>(now - weatherAnimationRevealAt) >= 0) {
    weatherAnimationRevealPending = false;
    clockDashboardUpdate(currentValues);
  }
  if (activeClockStyle == CLOCK_STYLE_FORECAST) return;
  const bool smoothSecondEffectActive =
      !retroLcdEnabled() && !analogLayoutEnabled() && secondRingEnabled &&
      (secondEffect == CLOCK_SECOND_EFFECT_LINE ||
       secondEffect == CLOCK_SECOND_EFFECT_COMET);
  const bool smoothTimeColonActive =
      !retroLcdEnabled() && !analogLayoutEnabled() &&
      timeColonEffect == CLOCK_TIME_COLON_FADE;
  if (!secondFadeActive && !smoothSecondEffectActive &&
      !smoothTimeColonActive)
    return;
  const unsigned long frameInterval =
      SMOOTH_EFFECT_FRAME_MS;
  if (now - lastSecondFadeFrameAt < frameInterval) return;
  lastSecondFadeFrameAt = now;
  if (secondFadeActive || smoothSecondEffectActive) renderSecondRing(now);
  if (smoothTimeColonActive) renderTimeColon(now);
}

void clockDashboardShowSettings() {
  if (firmwareUpdateActive) return;
  showSettings();
}

void clockDashboardShowSettingsPage(uint8_t page) {
  if (firmwareUpdateActive) return;
  showSettings();
  showSettingsSubpage(page);
}

void clockDashboardSetNightMode(bool enabled) {
  const bool wasRedNight = redNightVisualEnabled();
  const bool modeChanged = nightModeEnabled != enabled;
  nightModeEnabled = enabled;
  if (firmwareUpdateActive) return;
  if (analogLayoutEnabled() && wasRedNight != redNightVisualEnabled()) {
    rebuildAnalogDialCache();
    if (analogDialLayer != nullptr) lv_obj_invalidate(analogDialLayer);
    invalidateAnalogHands();
  }
  applyDashboardColors();
  if (modeChanged) clockDashboardUpdate(currentValues);
  if (brightnessPreviewCallback != nullptr) {
    brightnessPreviewCallback(nightModeEnabled ? savedNightBrightness
                                               : savedDayBrightness);
  }
}

bool clockDashboardNightModeEnabled() { return nightModeEnabled; }

void clockDashboardHandleShortClick() {
  if (alarmServiceBlocksTouch()) return;
  if (settingsVisible || firmwareUpdateActive) return;
  if (suppressNextDashboardClick) {
    suppressNextDashboardClick = false;
    if (static_cast<long>(millis() - suppressDashboardClickUntil) < 0) return;
  }
  if (automaticDayNightEnabled) return;
  clockDashboardSetNightMode(!nightModeEnabled);
}

bool clockDashboardRadarVisible() { return radarVisible; }

void clockDashboardSetRadarVisible(bool visible, int8_t direction) {
  setRadarVisible(visible, direction);
}

bool clockDashboardAutomaticRotationAllowed() {
  return !alarmServiceActive() && !settingsVisible && !firmwareUpdateActive && !pageSlideActive;
}

bool clockDashboardTransitionActive() {
  return !settingsVisible && !firmwareUpdateActive && pageSlideActive;
}

void clockDashboardSetRadarSnapshot(const uint16_t *pixels,
                                    const char *frameTime, uint16_t radiusKm,
                                    const char *message, bool loading,
                                    bool fullPreparationInProgress,
                                    bool latestFrame,
                                    uint8_t currentFrameNumber,
                                    uint8_t animationFrameCount,
                                    uint8_t pauseSeconds) {
  if (radarCanvas == nullptr || radarStatusLabel == nullptr ||
      radarTitleLabel == nullptr || radarProgressBar == nullptr)
    return;
  radarFullPreparationInProgress = fullPreparationInProgress;
  if (!redNightVisualEnabled()) {
    lv_obj_set_style_bg_color(
        radarProgressBar,
        fullPreparationInProgress ? COLOR_ERROR : COLOR_OUTSIDE,
        LV_PART_INDICATOR);
  }
  if (pixels != nullptr) {
    lv_canvas_set_buffer(radarCanvas, const_cast<uint16_t *>(pixels), 480, 480,
                         LV_IMG_CF_TRUE_COLOR);
    lv_obj_clear_flag(radarCanvas, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(radarCanvas);
  }
  if (pixels != nullptr && currentFrameNumber > 0 &&
      animationFrameCount > 1) {
    lv_bar_set_range(radarProgressBar, 0, animationFrameCount);
    if (latestFrame) {
      lv_bar_set_value(radarProgressBar, animationFrameCount, LV_ANIM_OFF);
      if (pauseSeconds > 0) {
        lv_obj_set_style_anim_time(
            radarProgressBar,
            static_cast<uint32_t>(pauseSeconds) * 1000UL, LV_PART_MAIN);
        lv_bar_set_value(radarProgressBar, 0, LV_ANIM_ON);
      } else {
        lv_bar_set_value(radarProgressBar, 0, LV_ANIM_OFF);
      }
    } else {
      lv_bar_set_value(radarProgressBar, currentFrameNumber, LV_ANIM_OFF);
    }
    lv_obj_clear_flag(radarProgressBar, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(radarProgressBar, LV_OBJ_FLAG_HIDDEN);
  }
  char title[96];
  const bool highlightLatestFrame = latestFrame && !redNightVisualEnabled();
  const char *timePrefix = highlightLatestFrame ? "#65FF45 " : "";
  const char *timeSuffix = highlightLatestFrame ? "#" : "";
  const bool slovak = dashboardRuntimeConfig.openMeteoCountry == CLOCK_LOCATION_COUNTRY_SLOVAKIA;
  const char *provider = slovak ? (englishLanguage() ? "SHMU" : "SHMÚ")
                                : (englishLanguage() ? "CHMI" : "ČHMÚ");
  char range[20];
  if (radiusKm == 0) snprintf(range, sizeof(range), "%s", slovak ? "SK" : (englishLanguage() ? "CZ" : "ČR"));
  else snprintf(range, sizeof(range), "%u km", radiusKm);
  if (frameTime != nullptr && frameTime[0] != '\0')
    snprintf(title, sizeof(title), "%s - %s - %s%s%s", provider, range, timePrefix, frameTime, timeSuffix);
  else snprintf(title, sizeof(title), "%s - %s", provider, range);
  lv_label_set_text(radarTitleLabel, title);
  lv_label_set_text(radarStatusLabel, pixels != nullptr ? "" :
      (englishLanguage() ? "LOADING RADAR" : "NAČÍTÁNÍ RADARU"));
  if (pixels != nullptr) lv_obj_add_flag(radarStatusLabel, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(radarStatusLabel, LV_OBJ_FLAG_HIDDEN);
  alignCenter(radarTitleLabel, 0, -205);
}

void clockDashboardSetWifiAddress(const char *ipAddress) {
  if (firmwareUpdateActive) return;
  if (wifiAddressLabel == nullptr) return;
  if (ipAddress == nullptr || ipAddress[0] == '\0') {
    lv_label_set_text(wifiAddressLabel, "");
    return;
  }
  char text[32];
  snprintf(text, sizeof(text), "IP  %s", ipAddress);
  lv_label_set_text(wifiAddressLabel, text);
  alignCenter(wifiAddressLabel, 0, -112);
}

void clockDashboardSetFirmwareVersion(const char *version,
                                      bool updateAvailable) {
  if (firmwareUpdateActive) return;
  if (firmwareVersionLabel == nullptr) return;
  if (version == nullptr || version[0] == '\0') {
    lv_label_set_text(firmwareVersionLabel, "");
    return;
  }
  char text[32];
  snprintf(text, sizeof(text), "FW  %s", version);
  lv_label_set_text(firmwareVersionLabel, text);
  lv_obj_set_style_text_color(
      firmwareVersionLabel, updateAvailable ? COLOR_ERROR : COLOR_MUTED, 0);
  alignCenter(firmwareVersionLabel, 0, -88);
}

void clockDashboardSetFirmwareUpdateActive(bool active) {
  if (firmwareUpdateOverlay == nullptr || firmwareUpdateActive == active) return;
  firmwareUpdateActive = active;
  if (active) {
    displayNotificationDismiss();
    buzzerServicePlay(0);
    clockDashboardSetFirmwareUpdateBlack(false);
    lv_obj_add_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(settingsPage, LV_OBJ_FLAG_HIDDEN);
    if (radarVisible && radarVisibilityCallback != nullptr)
      radarVisibilityCallback(false);
    lv_obj_clear_flag(firmwareUpdateOverlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(firmwareUpdateOverlay);
  } else {
    lv_obj_add_flag(firmwareUpdateOverlay, LV_OBJ_FLAG_HIDDEN);
    if (settingsVisible) {
      lv_obj_clear_flag(settingsPage, LV_OBJ_FLAG_HIDDEN);
    } else if (radarVisible) {
      lv_obj_clear_flag(radarPage, LV_OBJ_FLAG_HIDDEN);
      if (radarVisibilityCallback != nullptr) radarVisibilityCallback(true);
    } else {
      lv_obj_clear_flag(dashboardContent, LV_OBJ_FLAG_HIDDEN);
    }
    clockDashboardUpdate(currentValues);
  }
  lv_obj_invalidate(lv_scr_act());
}

void clockDashboardSetFirmwareUpdateBlack(bool black) {
  if (firmwareUpdateTitleLabel == nullptr ||
      firmwareUpdateCountdownLabel == nullptr) return;
  if (black) {
    lv_obj_add_flag(firmwareUpdateTitleLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(firmwareUpdateCountdownLabel, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(firmwareUpdateTitleLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(firmwareUpdateCountdownLabel, LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_invalidate(firmwareUpdateOverlay);
}

void clockDashboardSetFirmwareUpdateCountdown(uint8_t seconds) {
  if (firmwareUpdateTitleLabel == nullptr ||
      firmwareUpdateCountdownLabel == nullptr) return;
  char text[4];
  snprintf(text, sizeof(text), "%u", seconds);
  lv_obj_clear_flag(firmwareUpdateTitleLabel, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(firmwareUpdateCountdownLabel, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_style_text_opa(firmwareUpdateTitleLabel, LV_OPA_COVER, 0);
  lv_obj_set_style_text_opa(firmwareUpdateCountdownLabel, LV_OPA_COVER, 0);
  lv_label_set_text(firmwareUpdateCountdownLabel, text);
  alignCenter(firmwareUpdateCountdownLabel, 0, 35);
  lv_obj_move_foreground(firmwareUpdateTitleLabel);
  lv_obj_move_foreground(firmwareUpdateCountdownLabel);
  lv_obj_invalidate(firmwareUpdateOverlay);
}

void clockDashboardSetWebActive(bool active) {
  webActive = active;
  if (firmwareUpdateActive) return;
  applyDashboardColors();
}

void clockDashboardSetWifiConnected(bool connected) {
  wifiConnected = connected;
  if (firmwareUpdateActive) return;
  applyDashboardColors();
}

void clockDashboardSetWebMode(uint8_t mode) {
  selectedWebMode = constrain(mode, static_cast<uint8_t>(0),
                              static_cast<uint8_t>(2));
  if (webModeDropdown != nullptr)
    lv_dropdown_set_selected(webModeDropdown, selectedWebMode);
}

void clockDashboardSetDate(const char *dateText) {
  if (firmwareUpdateActive) return;
  if (strcmp(lv_label_get_text(dateLabel), dateText) == 0) return;
  lv_label_set_text(dateLabel, dateText);
  alignCenter(dateLabel, 0, analogLayoutEnabled() ? -132 : -43);
}

void clockDashboardSetSecond(uint8_t second) {
  if (firmwareUpdateActive) return;
  if (retroLcdEnabled() || activeClockStyle == CLOCK_STYLE_FORECAST) { displayedSecond = second; return; }
  if (second > SECOND_DOT_COUNT) second = SECOND_DOT_COUNT;
  if (displayedSecond == second) return;
  const bool analogLayout = analogLayoutEnabled();
  const bool minuteRolledOver = displayedSecond >= 59 && second <= 1;
  float oldHourAngle = 0.0f;
  float oldMinuteAngle = 0.0f;
  float oldSecondAngle = 0.0f;
  float newHourAngle = 0.0f;
  float newMinuteAngle = 0.0f;
  float newSecondAngle = 0.0f;
  bool anglesAvailable = false;
  bool hourChanged = true;
  bool minuteChanged = true;
  if (analogLayout) {
    anglesAvailable =
        analogHandAngles(oldHourAngle, oldMinuteAngle, oldSecondAngle) &&
        analogHandAnglesForSecond(second, newHourAngle, newMinuteAngle,
                                  newSecondAngle);
    if (anglesAvailable) {
      hourChanged = analogHandGeometryChanged(
          oldHourAngle, newHourAngle, 16.0f, 145.0f, 15);
      minuteChanged = analogHandGeometryChanged(
          oldMinuteAngle, newMinuteAngle, 20.0f, 178.0f, 12);
      if (hourChanged)
        invalidateAnalogHandArea(oldHourAngle, 22.0f, 145.0f, 21);
      if (minuteChanged)
        invalidateAnalogHandArea(oldMinuteAngle, 25.0f, 178.0f, 17);
      invalidateAnalogHandArea(oldSecondAngle, 34.0f, 192.0f, 3);
    } else {
      invalidateAnalogHands();
    }
  }
  displayedSecond = second;
  secondTickStartedAt = millis();
  lastRenderedTimeColonColor = UINT32_MAX;
  if (minuteRolledOver) {
    secondFadeActive = true;
    secondFadeStartedAt = millis();
    lastSecondFadeFrameAt = 0;
  }
  if (analogLayout) {
    secondFadeActive = false;
    if (anglesAvailable) {
      if (hourChanged)
        invalidateAnalogHandArea(newHourAngle, 22.0f, 145.0f, 21);
      if (minuteChanged)
        invalidateAnalogHandArea(newMinuteAngle, 25.0f, 178.0f, 17);
      invalidateAnalogHandArea(newSecondAngle, 34.0f, 192.0f, 3);
    } else {
      invalidateAnalogHands(false, true);
    }
  } else {
    renderSecondRing(millis());
  }
  if (timeColonEffect != CLOCK_TIME_COLON_STEADY)
    renderTimeColon(millis(), true);
}

void clockDashboardSetTime(const char *timeText, const char *period) {
  if (firmwareUpdateActive) return;
  strlcpy(displayedTimePeriod, period ? period : "", sizeof(displayedTimePeriod));
  if (activeClockStyle == CLOCK_STYLE_FORECAST) {
    strlcpy(displayedTimeText, timeText, sizeof(displayedTimeText));
    return; // Forecast updates HH:mm itself once per minute, with no seconds.
  }
  updateTimePeriod();
  if (retroLcdEnabled()) {
    strlcpy(displayedTimeText, timeText, sizeof(displayedTimeText));
    return;
  }
  if (analogLayoutEnabled() && strcmp(displayedTimeText, timeText) == 0) {
    lv_obj_add_flag(timeLabel, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_set_style_text_font(timeLabel, configuredTimeFont(), 0);
  if (analogLayoutEnabled()) invalidateAnalogHands(true, false);
  strlcpy(displayedTimeText, timeText, sizeof(displayedTimeText));
  if (analogLayoutEnabled()) {
    lv_obj_add_flag(timeLabel, LV_OBJ_FLAG_HIDDEN);
    invalidateAnalogHands(true, false);
    return;
  }
  renderTimeColon(millis(), true);
}

void clockDashboardSetRetroPreview(bool enabled) {
  if (firmwareUpdateActive || pageSlideActive || !dashboardContent ||
      enabled == retroLcdEnabled()) return;
  retroLcdEnable(dashboardContent, enabled);
  if (enabled) {
    lv_obj_set_pos(dashboardContent, 0, 0);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    lv_timer_pause(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
    renderSecondRing(millis());
    clockDashboardUpdate(currentValues);
  } else if (dashboardRuntimeConfigAvailable) {
    clockDashboardApplyConfiguration(dashboardRuntimeConfig);
    if (leftWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(weatherAnimation)->timer);
    if (rightWeatherDecoderKey[0]) lv_timer_resume(reinterpret_cast<lv_gif_t *>(roomWeatherAnimation)->timer);
  }
  displayDriverSetPartialRefresh(partialLayoutEnabled(), true);
  lv_obj_invalidate(lv_scr_act());
}

void clockDashboardSetSunnyTest(bool enabled) {
  sunnyAnimationTest = enabled;
  clockDashboardUpdate(currentValues);
}
bool clockDashboardSunnyTest() { return sunnyAnimationTest; }

size_t clockDashboardShadowCacheBytes() { return shadowCacheBytes; }
size_t clockDashboardDialCacheBytes() {
  return analogDialCache.runs ? 481U*sizeof(uint32_t) + analogDialCache.runCount*sizeof(AnalogDialRun) : 0;
}

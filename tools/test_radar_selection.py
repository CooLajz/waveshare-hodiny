#!/usr/bin/env python3
"""Exercise the firmware's grid projection and radar switching without a display."""
from pathlib import Path
import json
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "WaveshareHodiny/ChmiRadarService.cpp").read_text()

# The web previews and the display must use the same quantized provider colors.
web = (root / "WaveshareHodiny/ConfigurationPage.h").read_text()
palette = (root / "WaveshareHodiny/RadarPalette.h").read_text()


def colors(name):
    values = re.search(rf"\b{name}\[\d*\] = \{{([^}}]+)\}};", palette)[1]
    return [int(value, 0) for value in values.split(",") if value.strip()]


def preview(name):
    return json.JSONDecoder().raw_decode(web.split(name + "=", 1)[1])[0]


assert preview("radarColors") == [colors(name) for name in ("CHMI", "SHMU", "IMGW")]
assert preview("radarRateStarts") == colors("RATE_START")
assert preview("radarRateColors") == colors("RATE_COLORS")


def section(start, end):
    a = src.index(start)
    return src[a:src.index(end, a)]


code = r'''
#include <cassert>
#include <cmath>
#include "ClockConfig.h"
#include "RadarPalette.h"
#include "ChmiRadarService.h"
#include "NrdRadarRendering.h"
#include "PolishMapData.h"
namespace nrdRadar { constexpr size_t MAX_FRAMES = 10; }
constexpr size_t FILE_NAME_CAPACITY = 96;
constexpr size_t preparedBytes = 480*480;
struct { bool fallback = false; } czechBackend;
struct PNG {};
constexpr int PNG_SUCCESS = 0;
void *taskHandle = nullptr;
void xTaskNotifyGive(void*) {}
void advanceAnimation(unsigned long) {}
void delay(unsigned long) {}
// Feed the NRD3 renderer uniform rows of rain, clear sky or missing data.
namespace nrd3 {
struct Frame {
  uint8_t value;
  const uint8_t *mask(int) const {return nullptr;}
  bool open(const uint8_t *data, size_t, const Grid &) { value = *data; return true; }
  bool row(int, uint8_t *out) { memset(out, value, 800); return true; }
};
}
#define portENTER_CRITICAL(m)
#define portEXIT_CRITICAL(m)
unsigned long millis() { return 100; }
'''
config_src = (root / "WaveshareHodiny/ClockConfig.cpp").read_text()
code += config_src[config_src.index("ClockRadarMode clockConfigEffectiveRadarMode("):
                   config_src.index("bool clockAppearanceLoad(")]
code += section("uint8_t requestedSource =", "const char *radarIndexUrl()")
code += section("bool foreignRadar(uint8_t source)", "nrdRadar::Frame *")
code += section("constexpr size_t MAX_ANIMATION_FRAME_COUNT", "TaskHandle_t taskHandle")
code += section("bool active = false;", "void advanceAnimation(")
code += section("uint8_t rgb565ToRgb332(uint16_t color);", "bool ensurePngDecoder()")
code += section("float mercatorY(", "long daysFromCivil(")
code += section("int longitudeToX(", "void setStatus(")
code += section("void projectRadarPoint(", "void drawMapOverlay(")
code += section("void radarProjectionBounds(", "bool showBaseMap(")
code += section("void hatchOutsideRadarGrid(", "bool decodeRadar(")
code += section("bool currentRequest(", "uint16_t nightRadarColor(uint8_t color) {")
code += section("void chmiRadarServiceSetActive(", "void chmiRadarServiceDiagnostics(")
code += r'''
int main() {
  assert(radarPalette::resolve(0, CLOCK_RADAR_SOURCE_MAX_Z_MASKED, false) == CLOCK_PALETTE_CHMI);
  assert(radarPalette::resolve(0, CLOCK_RADAR_SOURCE_SHMU, false) == CLOCK_PALETTE_SHMU);
  assert(radarPalette::resolve(0, CLOCK_RADAR_SOURCE_IMGW_SRI, false) == CLOCK_PALETTE_IMGW);
  assert(radarPalette::resolve(CLOCK_PALETTE_SHMU, CLOCK_RADAR_SOURCE_MAX_Z, true) == CLOCK_PALETTE_CHMI);
  assert(radarPalette::color(CLOCK_PALETTE_CHMI, false, 8) == 0);
  assert(radarPalette::color(CLOCK_PALETTE_CHMI, false, 9) != 0);
  assert(radarPalette::chmiMasked(8) == 0 && radarPalette::chmiMasked(9) == 0x8b75);
  assert(radarPalette::chmiMasked(120) == 0xbc51 && radarPalette::chmiMasked(121) == 0xffff);
  assert(!legendBounds(CLOCK_LEGEND_HIDDEN).width);
  for (auto position : {CLOCK_LEGEND_LEFT, CLOCK_LEGEND_RIGHT, CLOCK_LEGEND_BOTTOM}) {
    const auto box = legendBounds(position);
    for (int x : {int(box.x), box.x+box.width-1}) for (int y : {int(box.y), box.y+box.height-1})
      assert((x-240)*(x-240) + (y-240)*(y-240) < 240*240);
    assert(!mapBoxesOverlap(box, {230,230,20,20}));
  }
  assert(radarPalette::color(CLOCK_PALETTE_IMGW, true, 121) == 0xffff);
  for (auto palette : {CLOCK_PALETTE_CHMI, CLOCK_PALETTE_SHMU, CLOCK_PALETTE_IMGW}) {
    for (bool sri : {false,true}) {
      assert(!radarPalette::color(palette,sri,0));
      assert(!radarPalette::color(palette,sri,255));
    }
  }
  const float lat = 50.89973f, lon = 15.72899f; // Jelenia Góra
  // Same cell as the independently projected IMGW fixture in the cache tests.
  const auto &pl = nrd3::PL;
  assert(int(nrdRadarRender::edgeX(lon, pl)) == 177);
  assert(int(nrdRadarRender::edgeY(lat, pl)) == 446);
  nrdRadarRender::View overview;
  overview.set(pl.centerLatitude, pl.centerLongitude, pl.overviewKm, pl);
  for (const auto &point : POLISH_MAP_BORDER) {
    const int dx = overview.mapX(CZECH_MAP_LON_ORIGIN + point.longitude * CZECH_MAP_COORD_SCALE) - 240;
    const int y = overview.mapY(CZECH_MAP_LAT_ORIGIN + point.latitude * CZECH_MAP_COORD_SCALE);
    assert(y > 54 && dx*dx + (y-240)*(y-240) < 238*238);
  }
  int capitals = 0;
  bool foundCity = false;
  for (const auto &city : POLISH_MAP_CITIES) {
    assert(city.latitude > pl.south && city.latitude < pl.north);
    assert(city.longitude > pl.west && city.longitude < pl.east);
    if (city.tier == 1) ++capitals;
    if (!strcmp(city.label, "JG")) {
      foundCity = true;
      assert(fabs(city.latitude-lat) < .001 && fabs(city.longitude-lon) < .001);
    }
  }
  assert(capitals == 18 && foundCity);
  workerDirectPng = true;
  imageWidth = RADAR_SOURCE_WIDTH;
  imageHeight = RADAR_SOURCE_HEIGHT;
  assert(insideRadarGrid(lat, lon));
  assert(!insideRadarGrid(51.6f, lon)); // PNG padding is not data.
  int cropX1, cropX2, cropY1, cropY2, x, y;
  struct Sample { float lat, lon; int firstHatchKm; };
  const Sample samples[] = {{lat, lon, 100}, {49.1951f, 16.6068f, 200}, // Brno
                            {51.4f, 15.f, 25}, {48.1f, 16.f, 25},
                            {49.8f, 11.32f, 25}, {49.8f, 19.5f, 25}};
  for (auto sample : samples) for (bool hatch : {false, true}) for (int radiusKm : {25, 50, 100, 200}) {
    const float lat = sample.lat, lon = sample.lon;
    workerHatching = hatch;
    assert(insideRadarGrid(lat, lon));
    radarProjectionBounds(lat, lon, radiusKm, cropX1, cropX2, cropY1, cropY2);
    projectRadarPoint(lat, lon, cropX1, cropX2, cropY1, cropY2, x, y);
    // At 25 km the rounded Czech source cell spans up to 10 display pixels.
    // Check the geographic center in the original grid as well as the marker.
    assert(abs(longitudeToX(lon) - (cropX1 + cropX2) / 2) <= 1);
    assert(abs(latitudeToY(lat) - (cropY1 + cropY2) / 2) <= 5);
    assert(abs(x - 240) <= 10 && abs(y - 240) <= 10);
    uint8_t target[RADAR_PIXEL_COUNT] = {};
'''
code += section("  for (int x = 0; x < CHMI_RADAR_WIDTH; ++x) {\n    sourceX[x] =", "  decodedLineCount = 0;")
code += r'''
    const bool hatched = std::any_of(target, target + RADAR_PIXEL_COUNT, [](uint8_t v){return v != 0;});
    assert(hatched == (hatch && radiusKm >= sample.firstHatchKm));
    assert(!target[240 * 480 + 240]);
  }
  for (auto source : {CLOCK_RADAR_SOURCE_SHMU, CLOCK_RADAR_SOURCE_IMGW, CLOCK_RADAR_SOURCE_IMGW_SRI, CLOCK_RADAR_SOURCE_MAX_Z_MASKED}) {
    ClockConfig config;
    config.radarSource = CLOCK_RADAR_SOURCE_MAX_Z_MASKED;
    config.radarMode = source == CLOCK_RADAR_SOURCE_SHMU ? CLOCK_RADAR_SHMU :
                       source == CLOCK_RADAR_SOURCE_MAX_Z_MASKED ? CLOCK_RADAR_CHMI : CLOCK_RADAR_IMGW;
    if (source == CLOCK_RADAR_SOURCE_IMGW_SRI) config.radarPolishProduct = CLOCK_IMGW_SRI;
    config.openMeteoLatitude = -33.86f;
    config.openMeteoLongitude = 151.21f;
    config.radarRadiusKm = 50;
    config.radarFrameCount = 15;
    chmiRadarServiceSetActive(false, true, config);
    float latitude, longitude;
    uint16_t radius;
    uint8_t frames, opacity;
    uint32_t revision;
    assert(currentRequest(latitude, longitude, radius, frames, opacity, revision));
    assert(workerSource == source && !workerHatching && !ready && !insideRadarGrid(latitude, longitude));
    czechBackend.fallback = true;
    assert(currentRequest(latitude, longitude, radius, frames, opacity, revision));
    assert(workerDirectPng == !foreignRadar(source));
    czechBackend.fallback = false;
    assert(currentRequest(latitude, longitude, radius, frames, opacity, revision));
    assert(!workerDirectPng);
    assert(frames == (foreignRadar(source) ? 10 : 15));
    imageWidth = nrdSource() ? workerGrid().width : RADAR_SOURCE_WIDTH;
    imageHeight = nrdSource() ? workerGrid().height : RADAR_SOURCE_HEIGHT;
    if (nrdSource()) {
      uint8_t target[RADAR_PIXEL_COUNT];
      for (bool hatch : {false, true}) {
        workerHatching = hatch;
        for (uint8_t value : {0, 3, 255}) {
          assert(decodeNrdRadar(&value, 1, 48.7f, 19.65f, 50, target));
          assert(target[240 * 480 + 240] == (value == 255 ?
              (hatch ? 255 : 0) : value));
          assert(target[240 * 480 + 244] == (value == 255 ? 0 : value));
        }
      }
      workerHatching = false;
    }
    for (float farLat : {latitude, -90.f, 90.f}) {
      radarProjectionBounds(farLat, longitude, radius, cropX1, cropX2, cropY1, cropY2);
      assert(cropX1 > 0 && cropX2 < imageWidth && cropY1 > 0 && cropY2 < imageHeight);
      projectRadarPoint(nrdSource() ? workerGrid().centerLatitude : WHOLE_COUNTRY_LATITUDE,
                        nrdSource() ? workerGrid().centerLongitude : WHOLE_COUNTRY_LONGITUDE,
                        cropX1, cropX2, cropY1, cropY2, x, y);
      assert(abs(x - 240) < 10 && abs(y - 240) < 10);
    }
    ChmiRadarSnapshot snapshot;
    ready = true;
    animationFrameCount = frames - 1;
    chmiRadarServiceSnapshot(snapshot);
    assert(!snapshot.readyForRotation);
    animationFrameCount = frames;
    chmiRadarServiceSnapshot(snapshot);
    assert(snapshot.readyForRotation);
    const auto paletteRevision = requestRevision;
    config.radarPalette = CLOCK_PALETTE_SHMU;
    config.radarLegend = CLOCK_LEGEND_LEFT;
    chmiRadarServiceSetActive(false, true, config);
    assert(requestRevision == paletteRevision && ready);
    assert(requestedPalette == CLOCK_PALETTE_SHMU && requestedLegend == CLOCK_LEGEND_LEFT);
    // Both changes must invalidate prepared frames, but reuse the source data.
    static char names[MAX_ANIMATION_FRAME_COUNT][FILE_NAME_CAPACITY]{};
    static uint8_t raw = 1;
    cachedPngNames = names;
    cachedPngCount = frames;
    for (int i = 0; i < frames; ++i) {
      names[i][0] = 'x';
      cachedPngSizes[i] = 1;
      cachedPngFrames[i] = &raw;
    }
    for (bool hatch : {true, false}) {
      config.radarHatching = hatch;
      ready = true;
      chmiRadarServiceSetActive(false, true, config);
      assert(!ready && rebuildFromCacheRequested && !reloadRequested && requestRevision != revision);
      assert(workerHatching != hatch);
      assert(currentRequest(latitude, longitude, radius, frames, opacity, revision));
      assert(workerHatching == hatch);
    }
    chmiRadarServiceSetActive(false, false, config);
    assert(!currentRequest(latitude, longitude, radius, frames, opacity, revision));
    chmiRadarServiceSnapshot(snapshot);
    assert(!snapshot.readyForRotation);
    config.openMeteoLatitude = lat;
    config.openMeteoLongitude = lon;
    config.radarRadiusKm = 25;
    chmiRadarServiceSetActive(false, false, config);
    assert(!ready && displayedFrame == -1);
  }
  puts("PASS: Jelenia Gora projection, hatching, distant locations, CZ/SK/PL rotation and idle changes");
}
'''
with tempfile.TemporaryDirectory(prefix="radar-selection-") as tmp:
    path = Path(tmp)
    (path / "test.cpp").write_text(code)
    subprocess.run(["clang++", "-std=c++17", "-fsanitize=address,undefined",
                    "-I" + str(root / "WaveshareHodiny"), "-I" + str(root / "tools/backup_test_support"),
                    str(path / "test.cpp"), "-o", str(path / "test")], check=True)
    subprocess.run([str(path / "test")], check=True)

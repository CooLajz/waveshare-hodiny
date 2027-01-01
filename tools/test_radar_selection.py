#!/usr/bin/env python3
"""Exercise the firmware's grid projection and radar switching without a display."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "WaveshareHodiny/ChmiRadarService.cpp").read_text()


def section(start, end):
    a = src.index(start)
    return src[a:src.index(end, a)]


code = r'''
#include <cassert>
#include <cmath>
#include "ClockConfig.h"
#include "ChmiRadarService.h"
#include "SlovakRadarRendering.h"
namespace slovakRadar { constexpr size_t MAX_FRAMES = 10; }
constexpr size_t FILE_NAME_CAPACITY = 96;
struct PNG {};
constexpr int PNG_SUCCESS = 0;
void *taskHandle = nullptr;
void xTaskNotifyGive(void*) {}
void advanceAnimation(unsigned long) {}
void delay(unsigned long) {}
void drawMapOverlay(uint8_t*, float, float, uint16_t, int, int, int, int, uint8_t) {}
void drawDisplayRing(uint8_t*) {}
// Feed the SHMU renderer uniform rows of rain, clear sky or missing data.
namespace nrd2 {
struct Frame {
  uint8_t value;
  bool open(const uint8_t *data, size_t) { value = *data; return true; }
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
code += section("bool slovakSource()", "slovakRadar::Frame *")
code += section("constexpr size_t MAX_ANIMATION_FRAME_COUNT", "TaskHandle_t taskHandle")
code += section("bool active = false;", "void advanceAnimation(")
code += section("uint8_t rgb565ToRgb332(uint16_t color);", "bool ensurePngDecoder()")
code += section("float mercatorY(", "long daysFromCivil(")
code += section("int longitudeToX(", "void setStatus(")
code += section("void projectRadarPoint(", "bool mapBoxesOverlap(")
code += section("void radarProjectionBounds(", "bool showBaseMap(")
code += section("void hatchOutsideRadarGrid(", "bool decodeRadar(")
code += section("bool currentRequest(", "uint16_t nightRadarColor(uint8_t color) {")
code += section("void chmiRadarServiceSetActive(", "void chmiRadarServiceDiagnostics(")
code += r'''
int main() {
  const float lat = 50.89973f, lon = 15.72899f; // Jelenia Góra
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
  for (auto source : {CLOCK_RADAR_SOURCE_SHMU, CLOCK_RADAR_SOURCE_MAX_Z_MASKED}) {
    ClockConfig config;
    config.radarSource = CLOCK_RADAR_SOURCE_MAX_Z_MASKED;
    config.radarMode = source == CLOCK_RADAR_SOURCE_SHMU ? CLOCK_RADAR_SHMU : CLOCK_RADAR_CHMI;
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
    assert(frames == (slovakSource() ? 10 : 15));
    imageWidth = slovakSource() ? 800 : RADAR_SOURCE_WIDTH;
    imageHeight = slovakSource() ? 550 : RADAR_SOURCE_HEIGHT;
    if (slovakSource()) {
      uint8_t target[RADAR_PIXEL_COUNT];
      for (bool hatch : {false, true}) {
        workerHatching = hatch;
        for (uint8_t value : {0, 3, 255}) {
          assert(decodeSlovakRadar(&value, 1, 48.7f, 19.65f, 50, 0, target));
          assert(target[240 * 480 + 240] == (value == 255 ?
              (hatch ? slovakRadarRender::encode(0x4208) : 0) : value));
          assert(target[240 * 480 + 244] == (value == 255 ? 0 : value));
        }
      }
      workerHatching = false;
    }
    for (float farLat : {latitude, -90.f, 90.f}) {
      radarProjectionBounds(farLat, longitude, radius, cropX1, cropX2, cropY1, cropY2);
      assert(cropX1 > 0 && cropX2 < imageWidth && cropY1 > 0 && cropY2 < imageHeight);
      projectRadarPoint(slovakSource() ? 48.70f : WHOLE_COUNTRY_LATITUDE,
                        slovakSource() ? 19.65f : WHOLE_COUNTRY_LONGITUDE,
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
  puts("PASS: Jelenia Gora projection, hatching, distant locations, CZ/SK rotation and idle changes");
}
'''
with tempfile.TemporaryDirectory(prefix="radar-selection-") as tmp:
    path = Path(tmp)
    (path / "test.cpp").write_text(code)
    subprocess.run(["clang++", "-std=c++17", "-fsanitize=address,undefined",
                    "-I" + str(root / "WaveshareHodiny"), "-I" + str(root / "tools/backup_test_support"),
                    str(path / "test.cpp"), "-o", str(path / "test")], check=True)
    subprocess.run([str(path / "test")], check=True)

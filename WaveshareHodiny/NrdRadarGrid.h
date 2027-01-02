#pragma once

#include <cstddef>
#include <cstdint>

namespace nrd3 {
// Fixed contracts shared by manifest validation, decoding and the map overlay.
enum Encoding : uint8_t { DBZ = 1, RATE = 2, MASKED = 3 };
struct Grid {
  uint32_t id;
  const char *country;
  const char *product;
  uint16_t width, height;
  double west, south, east, north;
  float centerLatitude, centerLongitude;
  uint16_t overviewKm;
  Encoding encoding = DBZ;
  constexpr size_t maskBytes() const { return encoding == MASKED ? (width + 7) / 8 : 0; }
  constexpr size_t maxFrames() const { return id == 3 ? 15 : 10; }
  constexpr size_t dataOffset() const { return 36 + 4 * height; }
  constexpr size_t maxBytes() const {
    return dataOffset() + height * (maskBytes() + width + (width + 127) / 128);
  }
};

constexpr Grid SK{1, "sk", "SHMU-ZMAX", 800, 550, 13.6, 46.05, 23.79, 50.7, 48.70f, 19.65f, 260};
constexpr Grid PL{2, "pl", "IMGW-CMAX", 660, 660, 11.8, 47.9, 26.4, 56.6, 52.06f, 19.25f, 435};
constexpr Grid PL_SRI{PL.id, "pl/sri", "IMGW-SRI", PL.width, PL.height,
                      PL.west, PL.south, PL.east, PL.north,
                      PL.centerLatitude, PL.centerLongitude, PL.overviewKm, RATE};
constexpr Grid CZ{3, "cz/maxz", "CHMI-MAXZ", 598, 378, 11.266869, 48.047275,
                  19.623974, 51.458369, 49.805f, 15.475f, 260};
constexpr Grid CZ_MASKED{CZ.id, "cz/maxz-masked", "CHMI-MAXZ-MASKED", CZ.width, CZ.height,
                         CZ.west, CZ.south, CZ.east, CZ.north,
                         CZ.centerLatitude, CZ.centerLongitude, CZ.overviewKm, MASKED};
constexpr size_t MAX_BYTES = SK.maxBytes();
constexpr unsigned MAX_WIDTH = SK.width;
static_assert(PL.maxBytes() <= MAX_BYTES && PL.width <= MAX_WIDTH &&
              CZ_MASKED.maxBytes() <= MAX_BYTES && CZ.width <= MAX_WIDTH, "NRD3 decoder workspace");
}  // namespace nrd3

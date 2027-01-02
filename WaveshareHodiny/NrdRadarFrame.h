#pragma once
#include "NrdRadarGrid.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// NRD3 stores independent compressed rows of physical sample codes. Masked rows
// start with one little-endian bit per column, independent of intensity.
// The caller verifies the complete file's SHA-256 and manifest timestamp.
namespace nrd3 {
inline uint16_t u16(const uint8_t *p) {
  return uint16_t(p[0]) | uint16_t(p[1]) << 8;
}
inline uint32_t u32(const uint8_t *p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 |
         uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

struct Frame {
  const uint8_t *data = nullptr;
  size_t size = 0;
  uint32_t measured = 0;

  unsigned width = 0, height = 0;
  size_t maskBytes = 0;
  unsigned maxSample = 0;
  size_t offset = 0;
  bool open(const uint8_t *p, size_t n, const Grid &grid = SK) {
    width = grid.width;
    maskBytes = grid.maskBytes();
    maxSample = grid.encoding == RATE ? 241 : 171;
    height = grid.height;
    offset = grid.dataOffset();
    data = nullptr;
    size = 0;
    measured = 0;
    if (!p || n < offset || n > grid.maxBytes() ||
        memcmp(p, "NRD3", 4) != 0 || u16(p + 4) != 3 ||
        u16(p + 6) != 32 || u16(p + 8) != width ||
        u16(p + 10) != height || u32(p + 16) != grid.encoding ||
        u32(p + 20) != grid.id || u32(p + 24) != offset ||
        u32(p + 28) != n - offset) return false;
    if (u32(p + 32) != 0 ||
        u32(p + 32 + height * 4) != n - offset) return false;
    for (unsigned y = 0; y < height; ++y) {
      const uint32_t begin = u32(p + 32 + 4 * y);
      const uint32_t end = u32(p + 36 + 4 * y);
      if (begin >= end || end > n - offset || end - begin <= maskBytes) return false;
    }
    measured = u32(p + 12);
    data = p;
    size = n;
    return true;
  }

  // out must hold width bytes. Reject runs crossing either row boundary.
  const uint8_t *mask(unsigned y) const {
    return data && maskBytes && y < height ? data + offset + u32(data + 32 + 4 * y) : nullptr;
  }
  bool validateRow(unsigned y) const { return processRow(y, nullptr); }
  bool row(unsigned y, uint8_t *out) const {
    return out && processRow(y, out);
  }

 private:
  bool processRow(unsigned y, uint8_t *out) const {
    if (!data || y >= height) return false;
    size_t pos = offset + maskBytes + u32(data + 32 + 4 * y);
    const size_t end = offset + u32(data + 36 + 4 * y);
    size_t x = 0;
    while (pos < end) {
      const unsigned token = data[pos++];
      const unsigned count = (token & 127) + 1;
      const unsigned bytes = (token & 128) ? 1 : count;
      if (count > width - x || bytes > end - pos) return false;
      for (unsigned i = 0; i < bytes; ++i)
        if (data[pos + i] > maxSample && data[pos + i] != 255) return false;
      if (out) {
        if (token & 128) memset(out + x, data[pos], count);
        else memcpy(out + x, data + pos, count);
      }
      pos += bytes;
      x += count;
    }
    return x == width;
  }
};
}  // namespace nrd3

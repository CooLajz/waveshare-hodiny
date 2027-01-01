#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

enum class DecimalSeparator : uint8_t { Automatic, Comma, Dot };

inline char clockDecimalSeparator(DecimalSeparator mode, bool english) {
  if (mode == DecimalSeparator::Automatic) return english ? '.' : ',';
  return mode == DecimalSeparator::Dot ? '.' : ',';
}

// Only format display text. Some faces draw the fractional part in a smaller font.
inline char *formatClockNumber(char *output, size_t capacity, float value,
                               unsigned decimals, char separator) {
  if (!capacity) return nullptr;
  if (!std::isfinite(value)) {
    std::snprintf(output, capacity, "--");
    return nullptr;
  }
  const int precision = decimals > 2 ? 2 : static_cast<int>(decimals);
  std::snprintf(output, capacity, "%.*f", precision, value);
  char *point = std::strchr(output, '.');
  if (point) *point = separator;
  return point;
}

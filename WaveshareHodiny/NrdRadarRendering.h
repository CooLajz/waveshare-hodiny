#pragma once
#include "NrdRadarGrid.h"
#include <cstdint>
#include <cstddef>
#include <cmath>

namespace nrdRadarRender {
inline double mercator(double lat) { return log(tan(0.7853981633974483 + lat * 0.008726646259971648)); }
inline double edgeX(double lon, const nrd3::Grid &grid) {
  return (lon - grid.west) * grid.width / (grid.east - grid.west);
}
inline double edgeY(double lat, const nrd3::Grid &grid) {
  return (mercator(grid.north) - mercator(lat)) * grid.height /
         (mercator(grid.north) - mercator(grid.south));
}
struct View {
  const nrd3::Grid *grid = &nrd3::SK;
  double left, right, top, bottom;
  void set(double lat, double lon, double radiusKm, const nrd3::Grid &geometry = nrd3::SK) {
    grid = &geometry;
    const double dy = radiusKm / 111.32;
    const double dx = dy / cos(lat * 0.0174532925199433);
    left = edgeX(lon - dx, *grid); right = edgeX(lon + dx, *grid);
    top = edgeY(lat + dy, *grid); bottom = edgeY(lat - dy, *grid);
  }
  int sourceX(int x) const { return int(floor(left + (x + 0.5) * (right-left) / 480)); }
  int sourceY(int y) const { return int(floor(top + (y + 0.5) * (bottom-top) / 480)); }
  int mapX(double lon) const { return int(lround((edgeX(lon, *grid)-left) * 480 / (right-left) - 0.5)); }
  int mapY(double lat) const { return int(lround((edgeY(lat, *grid)-top) * 480 / (bottom-top) - 0.5)); }
};
}  // namespace nrdRadarRender

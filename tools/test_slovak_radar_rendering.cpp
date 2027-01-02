#include "../WaveshareHodiny/NrdRadarRendering.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
  using namespace nrdRadarRender;

  for (const auto &grid : {nrd3::SK, nrd3::PL, nrd3::CZ, nrd3::CZ_MASKED}) {
    assert(edgeX(grid.west, grid) == 0 && edgeX(grid.east, grid) == grid.width);
    assert(edgeY(grid.north, grid) == 0 && edgeY(grid.south, grid) == grid.height);
    for (double radius : {25., 50., 100., 260., 435.}) {
      View v; v.set(49.13571, 20.43352, radius, grid);
      assert(v.mapX(20.43352) >= 239 && v.mapX(20.43352) <= 240);
      // Mercator is not linear in latitude; all points must share raster geometry.
      for (int i = 0; i < 480; ++i) {
        const double sx = v.left + (i + .5) * (v.right-v.left) / 480;
        assert(v.sourceX(i) <= sx && sx < v.sourceX(i) + 1);
        const double lon = grid.west + sx * (grid.east-grid.west) / grid.width;
        assert(v.mapX(lon) == i);
      }
    }
  }
  puts("PASS: CZ, SK and PL pixel-center geometry");
}

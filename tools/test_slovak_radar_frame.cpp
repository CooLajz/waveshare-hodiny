#include "../WaveshareHodiny/NrdRadarFrame.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

int main(int argc, char **argv) {
  assert(argc == 2 || argc == 3);
  const std::string product = argc == 3 ? argv[2] : "sk";
  assert(product == "sk" || product == "pl" || product == "sri" || product == "cz" || product == "mask");
  const bool polish = product == "pl" || product == "sri";
  const auto &grid = product == "cz" ? nrd3::CZ : product == "mask" ? nrd3::CZ_MASKED :
                     product == "sri" ? nrd3::PL_SRI : polish ? nrd3::PL : nrd3::SK;
  std::ifstream in(argv[1], std::ios::binary);
  std::vector<uint8_t> original((std::istreambuf_iterator<char>(in)), {});
  nrd3::Frame frame;
  assert(!frame.open(original.data(), original.size(), polish ? nrd3::SK : nrd3::PL));
  assert(frame.open(original.data(), original.size(), grid));
  std::vector<uint8_t> out(grid.width);
  assert(!frame.row(grid.height, out.data()));
  for (int y = 0; y < grid.height; ++y)
    assert(frame.row(y, out.data()) && frame.validateRow(y));
  for (size_t n : {size_t(0), size_t(31), grid.dataOffset()-1, original.size()-1})
    assert(!frame.open(original.data(), n, grid));
  std::mt19937 rng(42);
  for (int t = 0; t < 2000; ++t) {
    auto p = original;
    for (int k = 0; k < 4; ++k) p[rng()%p.size()] = rng()%256;
    if (frame.open(p.data(), p.size(), grid))
      for (unsigned y = 0; y < grid.height; ++y)
        assert(frame.validateRow(y) == frame.row(y, out.data()));
  }
  std::cout << "PASS: " << grid.country << " decoder bounds, truncated files and 2000 deterministic mutations\n";
}

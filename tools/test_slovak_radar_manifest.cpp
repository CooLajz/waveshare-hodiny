#include <cassert>
#include <fstream>
#include <sstream>
#include <string>
#include "../WaveshareHodiny/NrdRadarManifest.h"

int main(int argc, char **argv) {
  assert(argc == 2 || argc == 3);
  const std::string product = argc == 3 ? argv[2] : "sk";
  assert(product == "sk" || product == "pl" || product == "sri" || product == "cz" || product == "mask");
  const bool polish = product == "pl" || product == "sri";
  const auto &grid = product == "cz" ? nrd3::CZ : product == "mask" ? nrd3::CZ_MASKED :
                     product == "sri" ? nrd3::PL_SRI : polish ? nrd3::PL : nrd3::SK;
  std::ifstream input(argv[1]);
  std::ostringstream contents; contents << input.rdbuf();
  const std::string original = contents.str();
  cJSON *root = cJSON_Parse(original.c_str()); assert(root);
  const auto *items = nrdRadar::field(root, "frames");
  const time_t now = static_cast<time_t>(nrdRadar::field(cJSON_GetArrayItem(items, cJSON_GetArraySize(items)-1), "time")->valuedouble) + 600;
  nrdRadar::Frame frames[nrdRadar::MAX_FRAMES]; size_t count;
  assert(!nrdRadar::parse(original.c_str(), now, frames, count, polish ? nrd3::SK : nrd3::PL));
  assert(nrdRadar::parse(original.c_str(), now, frames, count, grid) && count == static_cast<size_t>(cJSON_GetArraySize(items)));
  assert(!nrdRadar::parse(original.c_str(), now+1801, frames, count, grid) && count == 0);
  assert(!nrdRadar::parse(original.c_str(), 0, frames, count, grid));
  auto rejects = [&](const char *from, const char *to) {
    std::string changed = original; size_t at = changed.find(from); assert(at != std::string::npos);
    changed.replace(at, strlen(from), to);
    assert(!nrdRadar::parse(changed.c_str(), now, frames, count, grid) && count == 0);
  };
  rejects("row-packbits-v1", "unknown");
  rejects("NRD3", "NRD2");
  rejects("\"encoding_id\":", "\"invalid\":");
  rejects("EPSG:3857", "EPSG:4326");
  rejects("outer_edges", "pixel_centers");
  if (grid.id == 3) {
    rejects("11.266869", "11.26");
    rejects("19.623974", "19.62");
    rejects("\"width\":598", "\"width\":599");
  } else {
    rejects(polish ? "11.8" : "13.6", "13.7");
    rejects(polish ? "26.4" : "23.79", "23.8");
    rejects(polish ? "\"width\":660" : "\"width\":800", "\"width\":801");
  }
  if (polish)
    assert(!nrdRadar::parse(original.c_str(), now, frames, count,
                            product == "sri" ? nrd3::PL : nrd3::PL_SRI));
  const auto *prefix = product == "cz" ? "/v3/cz/maxz/frames/" :
                       product == "mask" ? "/v3/cz/maxz-masked/frames/" : product == "sri" ? "/v3/pl/sri/frames/" :
                       polish ? "/v3/pl/frames/" : "/v3/sk/frames/";
  if (polish) rejects(prefix, product == "sri" ? "/v3/pl/frames/" : "/v3/pl/sri/frames/");
  rejects(prefix, "https://evil.invalid/");
  rejects(prefix, polish ? "/v3/pl/frames/../" : "/v3/sk/frames/../");
  const char *firstId = nrdRadar::field(cJSON_GetArrayItem(items, 0), "id")->valuestring;
  rejects(firstId, "20200101000000");
  cJSON_Delete(root);
  for (const char *bad : {"{}", "null", "[]", "{", "{\"frames\":null}"})
    assert(!nrdRadar::parse(bad, now, frames, count, grid));
  printf("PASS: %s manifest, time, geometry, path restrictions and malformed inputs\n", grid.country);
}

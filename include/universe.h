#ifndef UNIVERSE_H
#define UNIVERSE_H

#include "gamestate.h"
#include <cstdint>
#include <string>
#include <vector>

namespace stars {

struct PlanetPos {
  uint16_t id = 0;
  int x = 0;
  int y = 0;
  uint16_t nameId = 0;
};

struct UniverseData {
  uint32_t gameId = 0;
  uint16_t size = 0;
  uint16_t density = 0;
  uint16_t playerCount = 0;
  uint16_t planetCount = 0;
  uint16_t startDist = 0;
  uint16_t settings = 0;
  std::string name;
  std::vector<PlanetPos> planets;

  int width() const { return (size + 1) * 400; }
};

bool parse_universe(const GameFile &xy, UniverseData &out);

} // namespace stars
#endif

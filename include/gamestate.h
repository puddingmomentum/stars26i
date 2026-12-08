#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "stars_cipher.h"
#include <vector>

namespace stars {
struct Block {
  uint8_t type;
  std::vector<uint8_t> data;
};

struct GameFile {
  stars::FileHeader header;
  std::vector<Block> blocks;
  std::vector<uint8_t> xyPlanetTrailer; // 4 * planetCount bytes after type 7
};

GameFile *gamefile = NULL;

int load_game(const char *filename);

} // namespace stars
#endif

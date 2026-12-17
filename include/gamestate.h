#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "stars_cipher.h"
#include <memory>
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
  std::vector<uint8_t> footer;
};

// std::vector<uint8_t> xyPlanetCoords; // 4 * planetCount bytes after type 7

inline std::unique_ptr<GameFile> turn;     // .M*
inline std::unique_ptr<GameFile> universe; // .XY

int load_game(const char *filename);
std::unique_ptr<GameFile> load_file(const char *filename, int &err);

} // namespace stars
#endif

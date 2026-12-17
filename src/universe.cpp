#include "universe.h"
#include "byte_reader.h"

namespace stars {

bool parse_universe(const GameFile &xy, UniverseData &out) {
  const Block *type7 = nullptr;

  for (auto it = xy.blocks.begin(); it != xy.blocks.end(); ++it) {
    if (it->type == 7) {
      type7 = &(*it); // dereference iterator to get Block, take its address
      break;
    }
  }

  if (!type7) {
    return false; // no type-7 block found
  }

  if (type7->data.size() < 64)
    return false;

  return true;
}

} // namespace stars

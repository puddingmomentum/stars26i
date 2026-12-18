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

  ByteReader br(type7->data);
  out.gameId = br.u32();
  out.size = br.u16();
  out.density = br.u16();
  out.playerCount = br.u16() & 0x3ff;
  out.planetCount = br.u16();
  out.startDist = br.u16();
  br.skip(2); // fDirty zeroed on load
  out.settings = br.u16();
  br.skip(14); // turn (2 bytes) and victory conditions (12 bytes)
  out.name = br.cstr();

  if (!br.ok() || (out.gameId != xy.header.gameId))
    return false;

  if (xy.xyPlanetTrailer.size() < static_cast<size_t>(out.planetCount) * 4)
    return false;

  out.planets.clear();
  out.planets.reserve(out.planetCount);

  ByteReader tr(xy.xyPlanetTrailer);
  int x = 1000;

  for (uint16_t id = 0; id < out.planetCount; ++id) {
    uint32_t record = tr.u32();
    int dx = record & 0x3ff;
    int y = (record >> 10) & 0xfff;
    uint16_t nameId = (record >> 22) & 0x3ff;

    out.planets.push_back(PlanetPos{id, x, y, nameId});
  }

  return tr.ok();
}

} // namespace stars

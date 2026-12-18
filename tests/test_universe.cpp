#include "byte_reader.h"
#include "gamestate.h"
#include "universe.h"

// #include <cstdint>
#include <iostream>
// #include <string>
// #include <vector>

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const char *name) {
  if (cond) {
    ++g_passed;
  } else {
    ++g_failed;
    std::cerr << "FAIL: " << name << "\n";
  }
}

bool test_parse_universe() {
  int err = 0;
  stars::UniverseData ud;
  auto gf = stars::load_file("resources/stars_sav/1.XY", err);
  if (!gf || err != 0)
    return false;

  check(stars::parse_universe(*gf, ud), "Parse universe");
  check(ud.gameId == 0x035f91ca, "Universe Data: gameId");
  check(ud.size == 1, "Universe Data: size");
  check(ud.width() == 800, "Universe Data: width");
  check(ud.playerCount == 3, "Universe Data: playerCount");
  check(ud.density == 2, "Universe Data: density");
  check(ud.planetCount == 160, "Universe Data: planetCount");
  check(ud.startDist == 1, "Universe Data: starDist");
  check(ud.settings == 0x0004, "Universe Data: settings");
  check(ud.name == "A Barefoot JayWalk", "Universe Data: name");
  check(ud.planets.size() == 160, "Universe Data: planets size");
  if (ud.planets.size() >= 3) {
    check(ud.planets[0].id == 0 && ud.planets[0].x == 1012 &&
              ud.planets[0].y == 1393 && ud.planets[0].nameId == 418,
          "Universe Data: test element 0");
    check(ud.planets[1].id == 1 && ud.planets[1].x == 1014 &&
              ud.planets[1].y == 1641 && ud.planets[1].nameId == 391,
          "Universe Data: test element 1");
    check(ud.planets[2].id == 2 && ud.planets[2].x == 1021 &&
              ud.planets[2].y == 1322 && ud.planets[2].nameId == 200,
          "Universe Data: test element 2");
  }

  bool bounds = true;
  for (const stars::PlanetPos &p : ud.planets) {
    if ((p.x < 1000) || (p.x > 1800))
      bounds = false;
  }

  check(bounds, "Universe Data: all planet coords in [1000, 1000]");

  return g_failed == 0;
}

} // namespace

int main() {
  bool test_result = test_parse_universe();
  std::cout << g_passed << " passed, " << g_failed << "failed" << std::endl;

#include "gamestate.h"
#include "stars_cipher.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace stars {

int load_game(const char *filename) {

  int errM = 0;
  auto m = stars::load_file(filename, errM);

  if (!m)
    return 10 + errM;
  if (m->header.filetype() != FileType::Turn)
    return 31;

  std::filesystem::path xy_upper(filename);
  xy_upper.replace_extension(".XY");

  int errXY = 0;
  auto xy = stars::load_file(xy_upper.string().c_str(), errXY);
  if (!xy && errXY == 1) {
    std::filesystem::path xy_lower(filename);
    xy_lower.replace_extension(".xy");
    xy = stars::load_file(xy_lower.string().c_str(), errXY);
  }

  if (!xy)
    return 20 + errXY;
  if (xy->header.filetype() != FileType::Universe)
    return 30;
  if (m->header.gameId != xy->header.gameId)
    return 32;

  turn = std::move(m);
  universe = std::move(xy);

  return 0;
}

std::unique_ptr<GameFile> load_file(const char *filename, int &err) {

  size_t pos = 0;
  stars::Cipher c;
  auto gf = std::make_unique<GameFile>();
  bool gotHeader = false;
  bool gotFooter = false;

  std::ifstream f(filename, std::ios::binary);
  if (!f) {
    err = 1; // couldn't open stream/file.
    return nullptr;
  }

  std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});

  while (pos + 2 <= d.size()) {
    uint16_t hdr = d[pos] | d[pos + 1] << 8;
    int type = hdr >> 10, len = hdr & 0x3ff;

    if (pos == 0 && type != 8) {
      err = 4;
      return nullptr;
    }

    if (pos + 2 + len > d.size()) {
      std::fprintf(stderr, "truncated block at %zx\n", pos);
      err = 2;
      return nullptr;
    }

    // uint8_t *p = &d[pos + 2];
    uint8_t *p = d.data() + pos + 2;

    if (type == 8) {
      if (len < 16 || gotHeader) {
        err = 4;
        return nullptr;
      }
      gf->header = stars::parse_header(p);
      if (std::memcmp(gf->header.magic, "J3J3", 4) != 0) {
        err = 4;
        return nullptr;
      }
      if (!gf->header.is_supported_version()) {
        err = 5;
        return nullptr;
      }
      gotHeader = true;
      stars::init_from_header(c, gf->header);
    } else if (type != 0) {
      c.crypt(p, len); // decrypt in place
      gf->blocks.push_back(
          {(uint8_t)type,
           std::vector<uint8_t>(p, p + len)}); // then load each block into
                                               // Blocks, one uint8_t at a time.
    } else {
      gf->footer.assign(p, p + len);
      gotFooter = true;
    }

    pos += 2 + len; // 2 + len to match the block's layout in the file: a 2-byte
                    // header first, then len bytes of payload

    if (type == 7 && len >= 12) {
      size_t n = 4 * ((p[10] | p[11] << 8) & 0x3ff); // .xy planet records
      if (pos + n > d.size()) {
        err = 2; // no footer or not Stars! file
        return nullptr;
      }

      gf->xyPlanetTrailer.assign(d.begin() + pos, d.begin() + pos + n);

      pos += n;
    }

    if (type == 0)
      break;
  }

  if (!gotHeader) {
    err = 4;
    return nullptr;
  }
  if (!gotFooter) {
    err = 2; // truncated or not valid Stars! save
    return nullptr;
  }

  if (pos != d.size()) {
    err = 3; // junk after footer
    return nullptr;
  }

  err = 0;
  return gf;
}

} // namespace stars

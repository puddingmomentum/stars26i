// Stars! 2.6i block cipher, reimplemented from stars26i.exe.
//   Cipher_A    = FUN_1038_89aa  (seed from type-8 header)
//   Cipher_Next = FUN_1038_8a1e  (L'Ecuyer combined LCG, Schrage form)
//   Cipher_B    = FUN_1038_8ae6  (XOR payload in place; encrypt == decrypt)
// Checked against the original machine code under emulation.
#pragma once
#include <cstddef>
#include <cstdint>

namespace stars {

// CS:8554 in segment 1038. Entry 55 is 279 (not prime) and precedes 271,
// exactly as in the binary.
inline constexpr int16_t kPrimes[64] = {
    3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,
    47,  53,  59,  61,  67,  71,  73,  79,  83,  89,  97,  101, 103,
    107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173,
    179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241,
    251, 257, 263, 279, 271, 277, 281, 283, 293, 307, 311, 313};

class Cipher {
public:
  int32_t s1 = 0, s2 = 0; // DS:24e8, DS:24ec

  // Arguments in the order ReadBlock pushes them (see header_params below).
  void init(uint32_t gameId, int16_t salt, int16_t turn, int16_t player,
            int16_t shareware) {
    int i1 = salt & 0x1f;
    int i2 = (salt & 0x3e0) >> 5;
    if (salt & 0x400)
      i1 += 32;
    else
      i2 += 32;
    s1 = kPrimes[i1];
    s2 = kPrimes[i2];
    int rounds =
        ((player & 3) + 1) * ((int)(gameId & 3) + 1) * ((turn & 3) + 1) +
        shareware;
    while (rounds-- > 0)
      next();
  }

  // Returns s1 - s2 (mod 2^32); the game never adds the modulus back here.
  uint32_t next() {
    // s = s*A + (s / -D) * M  ==  A*(s % D) - R*(s / D)   (Schrage)
    int64_t t1 = (int64_t)s1 * 40014 + (int64_t)(s1 / -53668) * 2147483563LL;
    s1 = (int32_t)(uint32_t)t1;
    if (s1 < 0)
      s1 += 2147483563;
    int64_t t2 = (int64_t)s2 * 40692 + (int64_t)(s2 / -52774) * 2147483399LL;
    s2 = (int32_t)(uint32_t)t2;
    if (s2 < 0)
      s2 += 2147483399;
    return (uint32_t)s1 - (uint32_t)s2;
  }

  void crypt(uint8_t *buf, size_t len) {
    size_t full = len & ~(size_t)3, i = 0;
    for (; i < full; i += 4) {
      uint32_t k = next();
      for (int b = 0; b < 4; ++b)
        buf[i + b] ^= (uint8_t)(k >> (8 * b));
    }
    if (len & 3) {
      uint32_t k = next();
      for (; i < len; ++i, k >>= 8)
        buf[i] ^= (uint8_t)k;
    }
  }
};

enum class FileType : uint8_t {
  Universe = 0, // .XY
  Log = 1,      // .X1
  Host = 2,     // .HST
  Turn = 3,     // M1
  History = 4,  // .H1
};

struct FileHeader {    // type-8 payload, DS:4db2..
  char magic[4];       // "J3J3"
  uint32_t gameId;     // 4db6
  uint16_t version;    // 4dba
  uint16_t turn;       // 4dbc
  uint16_t playerSalt; // 4dbe: low 5 bits player, >>5 salt
  uint16_t flags;      // 4dc0: low byte file type, bit 12 shareware
  static constexpr uint8_t kVersionMajor = 2;
  static constexpr uint8_t kMinVersionMinor = 49;
  static constexpr uint8_t kMaxVersionMinor = 81;

  uint8_t version_major() const { return version >> 12; }
  uint8_t version_minor() const { return (version >> 5) & 0x7f; }
  uint8_t version_inc() const { return version & 0x1f; }

  bool is_supported_version() const {
    return version_major() == kVersionMajor &&
           version_minor() >= kMinVersionMinor &&
           version_minor() <= kMaxVersionMinor;
  }

  int16_t salt() const { return (int16_t)playerSalt >> 5; }
  int16_t player() const { return (int16_t)(playerSalt << 11) >> 11; }
  int16_t shareware() const { return (flags >> 12) & 1; }
  FileType filetype() const { return static_cast<FileType>(flags & 0xff); }
};

inline FileHeader parse_header(const uint8_t *p) {
  auto w = [&](int o) { return (uint16_t)(p[o] | p[o + 1] << 8); };
  FileHeader h;
  for (int i = 0; i < 4; ++i)
    h.magic[i] = (char)p[i];
  h.gameId = w(4) | (uint32_t)w(6) << 16;
  h.version = w(8);
  h.turn = w(10);
  h.playerSalt = w(12);
  h.flags = w(14);
  return h;
}

inline void init_from_header(Cipher &c, const FileHeader &h) {
  c.init(h.gameId, h.salt(), (int16_t)h.turn, h.player(), h.shareware());
}

} // namespace stars

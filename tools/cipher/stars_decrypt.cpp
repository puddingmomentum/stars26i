// Decrypt every block of a Stars! file. Build: g++ -std=c++17 -O2 stars_decrypt.cpp
// usage: stars_decrypt <in> [out]
#include "stars_cipher.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: %s <in> [out]\n", argv[0]); return 1; }
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});
    stars::Cipher c;
    size_t pos = 0;
    while (pos + 2 <= d.size()) {
        uint16_t hdr = d[pos] | d[pos + 1] << 8;
        int type = hdr >> 10, len = hdr & 0x3ff;
        if (pos + 2 + len > d.size()) { std::fprintf(stderr, "truncated block at %zx\n", pos); return 2; }
        uint8_t* p = &d[pos + 2];
        if (type == 8) {
            auto h = stars::parse_header(p);
            stars::init_from_header(c, h);
            std::printf("%06zx type  8 len %4d  game %08x ver %04x turn %u player %d salt %d sw %d\n",
                        pos, len, h.gameId, h.version, h.turn, h.player(), h.salt(), h.shareware());
        } else if (type != 0) {
            c.crypt(p, len);
            std::printf("%06zx type %2d len %4d ", pos, type, len);
            for (int i = 0; i < len && i < 16; ++i) std::printf(" %02x", p[i]);
            std::printf("\n");
        } else {
            std::printf("%06zx type  0 len %4d  (footer)\n", pos, len);
        }
        pos += 2 + len;
        if (type == 7 && len >= 12) pos += 4 * ((p[10] | p[11] << 8) & 0x3ff);  // .xy planet records
        if (type == 0) break;
    }
    if (argc > 2) std::ofstream(argv[2], std::ios::binary).write((const char*)d.data(), d.size());
}

#include "byte_reader.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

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

void test_integers() {
  const std::vector<uint8_t> buf = {
      0xFF,                         // u8=255 / i8=-1
      0x34, 0x12,                   // u16=0x1234
      0xFE, 0xFF,                   // i16=-2
      0x78, 0x56, 0x34, 0x12,       // u32=0x12345678
      0xFC, 0xFF, 0xFF, 0xFF,       // i32=-4
  };
  stars::ByteReader br(buf);
  check(br.remaining() == buf.size(), "integers: initial remaining");
  check(br.i8() == -1, "integers: i8");
  check(br.u16() == 0x1234, "integers: u16 LE");
  check(br.i16() == -2, "integers: i16 LE");
  check(br.u32() == 0x12345678, "integers: u32 LE");
  check(br.i32() == -4, "integers: i32 LE");
  check(br.ok() && br.eof(), "integers: ok and eof at end");

  check(br.u8() == 0 && !br.ok(), "integers: u8 past eof sets failed");
}

void test_var_uint_and_skip() {
  const std::vector<uint8_t> buf = {0xAA, 0x02, 0x01, 0x78, 0x56, 0x34, 0x12};
  stars::ByteReader br(buf);
  check(br.var_uint(0) == 0, "var_uint(0)");
  check(br.var_uint(1) == 0xAA, "var_uint(1)");
  check(br.var_uint(2) == 0x0102, "var_uint(2)");
  check(br.var_uint(3) == 0x12345678, "var_uint(3)");
  check(br.ok() && br.eof(), "var_uint: consumed all");

  stars::ByteReader bad(buf);
  check(bad.var_uint(4) == 0 && !bad.ok(), "var_uint: invalid code fails");

  stars::ByteReader sk(buf);
  sk.skip(3);
  check(sk.ok() && sk.remaining() == 4, "skip: valid");
  sk.skip(10);
  check(!sk.ok(), "skip: past eof fails");
}

void test_cstr() {
  const std::vector<uint8_t> buf = {'h', 'i', '\0', '\0', 'x'};
  stars::ByteReader br(buf);
  check(br.cstr() == "hi" && br.ok(), "cstr: normal");
  check(br.cstr() == "" && br.ok(), "cstr: empty NUL");
  check(br.remaining() == 1, "cstr: stops after NUL");

  const std::vector<uint8_t> unterminated = {'a', 'b'};
  stars::ByteReader u(unterminated);
  (void)u.cstr();
  check(!u.ok(), "cstr: unterminated sets failed");
}

void test_stars_string_real_saves() {
  // Exact encoded race names from resources/stars_sav/1.M1 (type 6 blocks)
  auto decode = [](const std::vector<uint8_t> &raw, bool &ok, bool &eof) {
    stars::ByteReader br(raw);
    std::string s = br.stars_string();
    ok = br.ok();
    eof = br.eof();
    return s;
  };

  bool ok = false, eof = false;
  check(decode({0x06, 0xb7, 0xde, 0xdb, 0x16, 0x74, 0xd6}, ok, eof) ==
                "Humanoid" &&
            ok && eof,
        "stars_string: Humanoid");
  check(decode({0x07, 0xb7, 0xde, 0xdb, 0x16, 0x74, 0xd6, 0x9f}, ok, eof) ==
                "Humanoids" &&
            ok && eof,
        "stars_string: Humanoids (trailing 0xF pad)");
  check(decode({0x04, 0xb6, 0x75, 0x2d, 0xbf}, ok, eof) == "Golem" && ok && eof,
        "stars_string: Golem");
  check(decode({0x06, 0xc3, 0x84, 0xa4, 0xe3, 0x74, 0xd6}, ok, eof) ==
                "Tritizoid" &&
            ok && eof,
        "stars_string: Tritizoid");

  // Consecutive strings (singular + empty plural, as in 1.M1 player 1)
  const std::vector<uint8_t> pair = {0x04, 0xb6, 0x75, 0x2d, 0xbf, 0x00};
  stars::ByteReader br(pair);
  check(br.stars_string() == "Golem", "stars_string: pair first");
  check(br.stars_string() == "" && br.ok() && br.eof(),
        "stars_string: pair empty second");
}

void test_stars_string_tables_and_escapes() {
  // Base table (0x0..0xA): " aehilnorst"
  {
    const std::vector<uint8_t> raw = {0x06, 0x01, 0x23, 0x45, 0x67, 0x89, 0xaf};
    stars::ByteReader br(raw);
    check(br.stars_string() == " aehilnorst" && br.ok(),
          "stars_string: base table 0x0..0xA");
  }

  // First char of each escape table: B0='A', C0='Q', D0='6', E0='w'
  {
    const std::vector<uint8_t> raw = {0x04, 0xb0, 0xc0, 0xd0, 0xe0};
    stars::ByteReader br(raw);
    check(br.stars_string() == "AQ6w" && br.ok(),
          "stars_string: tables 0xB..0xE");
  }

  // Raw 0xF-escaped ASCII: '@' = 0x40 (lo=0, hi=4), padded with trailing 0xF
  {
    const std::vector<uint8_t> raw = {0x02, 0xf0, 0x4f};
    stars::ByteReader br(raw);
    check(br.stars_string() == "@" && br.ok() && br.eof(),
          "stars_string: 0xF raw ASCII '@'");
  }

  // Raw 0xF-escaped ASCII followed by another char: "@a" (F 0 4 1)
  {
    const std::vector<uint8_t> raw = {0x02, 0xf0, 0x41};
    stars::ByteReader br(raw);
    check(br.stars_string() == "@a" && br.ok() && br.eof(),
          "stars_string: 0xF does not stop early");
  }
}

void test_stars_string_edge_cases() {
  // Empty string (byte_len == 0)
  {
    const std::vector<uint8_t> raw = {0x00};
    stars::ByteReader br(raw);
    check(br.stars_string() == "" && br.ok() && br.eof(),
          "stars_string: empty string");
  }

  // Empty buffer (missing length byte)
  {
    const std::vector<uint8_t> empty;
    stars::ByteReader br(empty);
    check(br.stars_string() == "" && !br.ok(), "stars_string: empty buffer");
  }

  // Truncated payload (byte_len > remaining)
  {
    const std::vector<uint8_t> raw = {0x04, 0xb6};
    stars::ByteReader br(raw);
    check(br.stars_string() == "" && !br.ok(),
          "stars_string: truncated payload");
  }

  // Already-failed reader stays failed
  {
    const std::vector<uint8_t> raw = {0x01, 0x11};
    stars::ByteReader br(raw);
    br.failed = true;
    check(br.stars_string() == "" && !br.ok(), "stars_string: already failed");
  }

  // Long string (byte_len = 200 >= 128 -> 400 spaces, checks no uint8 overflow)
  {
    std::vector<uint8_t> raw(201, 0x00);
    raw[0] = 200;
    stars::ByteReader br(raw);
    std::string s = br.stars_string();
    check(s.size() == 400 && s == std::string(400, ' ') && br.ok() && br.eof(),
          "stars_string: byte_len >= 128");
  }
}

} // namespace

int main() {
  test_integers();
  test_var_uint_and_skip();
  test_cstr();
  test_stars_string_real_saves();
  test_stars_string_tables_and_escapes();
  test_stars_string_edge_cases();

  std::cout << g_passed << " passed, " << g_failed << " failed\n";
  return g_failed == 0 ? 0 : 1;
}

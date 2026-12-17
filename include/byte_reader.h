#ifndef BYTEREADER_H
#define BYTEREADER_H
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace stars {

struct ByteReader {
  const uint8_t *data = nullptr;
  size_t size = 0;
  size_t pos = 0;
  bool failed = false;

  size_t remaining() const { return pos <= size ? size - pos : 0; }
  bool has(size_t n) const { return !failed && n <= remaining(); }
  bool ok() const { return !failed; }
  bool eof() const { return pos >= size; }
  void skip(size_t n) {
    if (!has(n)) {
      failed = true;
    } else {
      pos += n;
    }
  }

  ByteReader(const uint8_t *d, size_t s) : data(d), size(s) {}
  ByteReader(const std::vector<uint8_t> &&) = delete;
  explicit ByteReader(const std::vector<uint8_t> &buf)
      : data(buf.data()), size(buf.size()) {}

  std::string cstr() {
    std::string result;

    while (has(1)) {
      uint8_t ch = u8();
      if (ch == '\0')
        break;
      if (eof()) {
        failed = true;
        break;
      }
      result.push_back(static_cast<char>(ch));
    }

    return result;
  }

  uint8_t u8() {
    if (!has(1)) {
      failed = true;
      return 0;
    }

    uint8_t result = data[pos];
    pos++;

    return result;
  }

  uint16_t u16() {
    if (!has(2)) {
      failed = true;
      return 0;
    }

    uint16_t lo = data[pos];
    uint16_t hi = data[pos + 1];
    pos += 2;

    return static_cast<uint16_t>(lo | (hi << 8));
  }

  uint32_t u32() {
    if (!has(4)) {
      failed = true;
      return 0;
    }
    uint32_t lo16 = u16();
    uint32_t hi16 = u16();

    return static_cast<uint32_t>(lo16 | (hi16 << 16));
  }

  int8_t i8() { return static_cast<int8_t>(u8()); }
  int16_t i16() { return static_cast<int16_t>(u16()); }
  int32_t i32() { return static_cast<int32_t>(u32()); }

  uint32_t var_uint(int code) {
    switch (code) {
    case 0:
      return 0;
    case 1:
      return u8();
    case 2:
      return u16();
    case 3:
      return u32();
    default:
      failed = true;
      return 0;
    }
  }

  std::string stars_string() {
    uint8_t byte_len = u8();
    size_t total_nibbles = byte_len * 2;
    size_t start = pos;

    if (!ok() || byte_len == 0) {
      return "";
    }
    if (!has(byte_len)) {
      failed = true;
      return "";
    }
    pos += byte_len;

    size_t nib = 0;
    auto next_nibble = [&]() -> uint8_t {
      uint8_t b = data[start + (nib / 2)];
      uint8_t n = (nib % 2 == 0) ? (b >> 4) : (b & 0x0f);
      ++nib;

      return n;
    };

    std::string result;
    while (nib < total_nibbles) {
      uint8_t n = next_nibble();
      if (n <= 0xA) {
        result.push_back(" aehilnorst"[n]);
      }
      if (n >= 0xB && n <= 0xE) {
        if (nib < total_nibbles) {
          uint8_t n2 = next_nibble();
          switch (n) {
          case 0xB:
            result.push_back("ABCDEFGHIJKLMNOP"[n2]);
            break;
          case 0xC:
            result.push_back("QRSTUVWXYZ012345"[n2]);
            break;
          case 0xD:
            result.push_back("6789bcdfgjkmpquv"[n2]);
            break;
          case 0xE:
            result.push_back("wxyz+-,!.?:;'*%$"[n2]);
            break;
          }
        }
      }
      if (n == 0xF) {
        if ((total_nibbles - nib) < 2) {
          break;
        }
        uint8_t lo = next_nibble();
        uint8_t hi = next_nibble();
        result.push_back(static_cast<char>((hi << 4) | lo));
      }
    }
    return result;
  }
};
} // namespace stars
#endif

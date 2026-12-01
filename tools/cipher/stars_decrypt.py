#!/usr/bin/env python3
"""Standalone Stars! 2.6i block decryptor.

Reimplements, instruction for instruction:
  Cipher_A  FUN_1038_89aa  (seed from the type-8 file header)
  Cipher_Next FUN_1038_8a1e (L'Ecuyer combined LCG, Schrage form)
  Cipher_B  FUN_1038_8ae6  (XOR a block payload with the stream)
as called from ReadBlock FUN_1068_305a / WriteBlock FUN_1068_579a.

usage: stars_decrypt.py <in-file> [out-file]
  Prints one line per block. With out-file, writes the file back with every
  payload decrypted (headers untouched), for loading in a hex editor.
"""
import struct, sys

# CS:8554 in segment 1038, 64 words. Note entry 55 is 279 (=9*31, not prime)
# and sits before 271: that is what the binary has, so keep it.
PRIMES = [3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67,
          71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139,
          149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223,
          227, 229, 233, 239, 241, 251, 257, 263, 279, 271, 277, 281, 283, 293,
          307, 311, 313]

M1, A1, D1 = 0x7FFFFFAB, 0x9C4E, -0xD1A4   # 2147483563, 40014, -53668
M2, A2, D2 = 0x7FFFFF07, 0x9EF4, -0xCE26   # 2147483399, 40692, -52774


def s32(x):
    x &= 0xFFFFFFFF
    return x - 0x100000000 if x & 0x80000000 else x


def idiv(a, b):  # x86 IDIV: truncate toward zero
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


class StarsCipher:
    def __init__(self):
        self.s1 = self.s2 = 0          # DS:24e8, DS:24ec

    def init(self, game_id, salt, turn, player, shareware):
        """Cipher_A. Arguments exactly as ReadBlock pushes them."""
        i1 = salt & 0x1F
        i2 = (salt & 0x3E0) >> 5
        if salt & 0x400:
            i1 += 32
        else:
            i2 += 32
        self.s1 = PRIMES[i1]
        self.s2 = PRIMES[i2]
        rounds = (((player & 3) + 1) * ((game_id & 3) + 1) * ((turn & 3) + 1)
                  + shareware)
        for _ in range(rounds):
            self.next()

    def next(self):
        """FUN_1038_8a1e: returns s1 - s2 as a 32-bit value (no wrap fix-up)."""
        s1 = s32(self.s1 * A1 + idiv(self.s1, D1) * M1)
        if s1 < 0:
            s1 += M1
        s2 = s32(self.s2 * A2 + idiv(self.s2, D2) * M2)
        if s2 < 0:
            s2 += M2
        self.s1, self.s2 = s1, s2
        return (s1 - s2) & 0xFFFFFFFF

    def crypt(self, buf):
        """Cipher_B, in place on a bytearray. Same op encrypts and decrypts."""
        n = len(buf)
        full = n & ~3
        for i in range(0, full, 4):
            k = self.next()
            v = struct.unpack_from('<I', buf, i)[0] ^ k
            struct.pack_into('<I', buf, i, v)
        if n & 3:
            k = self.next()
            for i in range(full, n):
                buf[i] ^= k & 0xFF
                k >>= 8


def header_params(p):
    """Pull Cipher_A's arguments out of a type-8 payload (DS:4db2...)."""
    magic = bytes(p[0:4])
    game_id, version, turn, pw, flags = struct.unpack_from('<IHHHH', p, 4)
    salt = s32(pw << 16) >> 21            # (int16)pw >> 5
    player = s32(pw << 27) >> 27          # SHL 11 / SAR 11: signed 5 bits
    shareware = (flags >> 12) & 1         # bit 4 of byte DS:4dc1
    return dict(magic=magic, game_id=game_id, version=version, turn=turn,
                salt=salt, player=player, shareware=shareware)


def walk(data):
    """Yield (offset, type, plaintext payload, extra raw bytes)."""
    c = StarsCipher()
    pos = 0
    while pos + 2 <= len(data):
        hdr = struct.unpack_from('<H', data, pos)[0]
        btype, size = hdr >> 10, hdr & 0x3FF
        payload = bytearray(data[pos + 2:pos + 2 + size])
        start = pos
        pos += 2 + size
        extra = b''
        if btype == 8:
            h = header_params(payload)
            c.init(h['game_id'], h['salt'], h['turn'], h['player'], h['shareware'])
        elif btype != 0:
            c.crypt(payload)
            # .xy planets block: planet positions follow as raw 4-byte records
            if btype == 7 and len(payload) >= 12:
                nplan = struct.unpack_from('<H', payload, 10)[0] & 0x3FF
                extra = data[pos:pos + 4 * nplan]
                pos += len(extra)
        yield start, btype, payload, extra
        if btype == 0:
            break


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    data = open(sys.argv[1], 'rb').read()
    out = bytearray()
    for off, t, p, extra in walk(data):
        line = f'{off:06x} type {t:2d} len {len(p):4d}  {bytes(p[:16]).hex(" ")}'
        if t == 8:
            line += '  ' + str(header_params(p))
        print(line)
        out += struct.pack('<H', (t << 10) | len(p)) + p + extra
    if len(sys.argv) > 2:
        open(sys.argv[2], 'wb').write(out)


if __name__ == '__main__':
    main()

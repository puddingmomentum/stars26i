# Stars! 2.6i file cipher (Cipher_A / Cipher_B)

All addresses are stars26i.exe as loaded in Ghidra (DS = 1110).

## Where it runs
`ReadBlock` (FUN_1068_305a) reads the 2-byte block header into DS:2910
(`type = hdr >> 10`, `len = hdr & 0x3ff`) and the payload into DS:4db2. Then:

* **type 8** (file header): plaintext. Calls **Cipher_A** to seed the stream, then returns.
* **type 0** (footer): plaintext, nothing called.
* **any other type**: **Cipher_B**(DS:4db2, len) decrypts in place.

`WriteBlock` (FUN_1068_579a) does exactly the same before writing, since XOR is its own inverse.

## Cipher_A — FUN_1038_89aa(gameId, salt, turn, player, shareware)
ReadBlock builds the arguments from the type-8 payload:

| arg | source | note |
|---|---|---|
| gameId | dword DS:4db6 | |
| salt | `(int16)[4dbe] >> 5` | 11 bits used |
| turn | word DS:4dbc | |
| player | `(int16)([4dbe] << 11) >> 11` | low 5 bits, sign-extended |
| shareware | bit 12 of word DS:4dc0 | bit 4 of byte DS:4dc1 |

1. `i1 = salt & 0x1f`, `i2 = (salt >> 5) & 0x1f`. If `salt & 0x400` then `i1 += 32`, else `i2 += 32`.
2. `s1 = primes[i1]`, `s2 = primes[i2]`. The table is 64 words at CS:8554 in segment 1038.
   They are the primes 3..313, but entry 55 is **279** (9·31, not prime) and sits before 271. Copy the table as it is.
3. Discard `((player&3)+1) * ((gameId&3)+1) * ((turn&3)+1) + shareware` outputs of Cipher_Next.

## Cipher_Next — FUN_1038_8a1e (state DS:24e8 = s1, DS:24ec = s2)
L'Ecuyer's 1988 combined LCG, written in Schrage form with 32-bit IDIV/IMUL:

```
s1 = s1*40014 + (s1 / -53668) * 2147483563   (mod 2^32); if s1 < 0: s1 += 2147483563
s2 = s2*40692 + (s2 / -52774) * 2147483399   (mod 2^32); if s2 < 0: s2 += 2147483399
return s1 - s2   (32-bit; unlike textbook L'Ecuyer, no "+M if <= 0" fix-up)
```
`s*A + (s / -D)*M` is the same as `A*(s % D) - R*(s / D)`, with R = 12211 and 3791.

## Cipher_B — FUN_1038_8ae6(buf, len)
For each whole dword, `*(u32*)p ^= next()`. If `len & 3` is non-zero, take one more `next()` and XOR its bytes, low byte first, into the 1 to 3 leftover bytes.

## Files
* `stars_cipher.h` / `stars_decrypt.cpp`: C++17 implementation and a block dumper (`g++ -std=c++17 stars_decrypt.cpp`).
* `stars_decrypt.py`: Python reference and dumper. `stars_decrypt.py in.m1 out.bin` writes a fully decrypted copy.
* `extract.py` / `emu.py`: verification. extract.py pulls the bytes of 1038:8554–8b46 out of the Ghidra listing export.
  emu.py (needs `pip install unicorn`) runs the original machine code and compares it with the Python implementation.
  300 random seeds and buffers of 0–1023 bytes: 0 mismatches.

## Checked on real saves
All 9 files in a turn-76 test game (`1.HST`, `1.M1`-`M3`, `1.H1`-`H3`, `1.X1`, `1.XY`) walk cleanly from the header to the footer, ending exactly at end of file.
The plaintext is consistent across files:
* The `.xy` type-7 block decrypts to the game id from the header (`ca 91 5f 03`) and a planet count of 160.
  160 x 4 trailing bytes lands exactly on the footer, which confirms the type-7 trailer handling.
* The same block holds the same plaintext in files whose keys differ. For example, player 0's type-6 block is
  `00 10 .. 14 30 07 01 66 00 01 00 ...` in both `1.HST` and `1.M1`.

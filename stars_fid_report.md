# Function ID on stars26i.exe: why no labels

Tested with Ghidra 12.0.4 headless on 2026-10-26, against a **copy** of
`~/source/RE/projects/stars` (the GUI has the live project open), using
`-readOnly`, so nothing was saved.

## Facts

- Program language / compiler spec: `x86:LE:16:Protected Mode` / `default`. This is an exact match for the FidDb library.
- FidDb `~/source/RE/projects/llibcew.gpr.fidb`: one library, `msc8 1.0.0 x86:16`,
  lang `x86:LE:16:Protected Mode` v4.6, cspec `default`. It is active in preferences.
- In a fresh JVM, `FidFile.canProcessLanguage` and `FidService.canProcess` both return **true**.
- `FUN_1108_0c98` hashes to FH `1221293bac2382db` (103 code units, +10 specific), XH `e2ac6d25ec63473e`.
  It matches `_memmove` and `__fmemmove` with a score of 109.7, which is above the multi-match threshold of 30.
  It gets labelled.
- Whole program, threshold 8, multi-match threshold 30, Always Apply off:
  - **38** functions match.
  - **33** of them get labels. `ApplyFidEntriesCommand` returned true and labelled 33 locations.
  - 2 already have USER_DEFINED names: `CalculateExportDataSize` is `__filelength` and `WinMain` is `__stubmain`.
  - 3 have several candidate names and score below 30: `_strlen/__fstrlen`, and `__matherr` (twice).

## Root cause

This is a stale cache in the running Ghidra GUI. The FidDb and the language are both fine.

`FidFile` computes its `supportedLanguages` set the first time the database is
opened and never recomputes it (see `FidFile.getFidDB` / `canProcessLanguage`).
The GUI's application.log shows the order of events:

1. 12:08:32, Oct 24: the current Ghidra GUI process starts.
2. 12:27:58: the FidDb is created empty.
3. 12:28:47: the FidDb is first opened while it still has no libraries. Its language set is cached as empty.
4. 12:33:13: the FidDb is populated with 838 functions. The cached empty set is not refreshed.
5. Every Function ID run on stars26i.exe since then logs
   `FidAnalyzer: No FID Libraries apply for language x86:LE:16:Protected Mode` and returns silently.
   The last run was 11:49 on Oct 26.

## Fix

Restart Ghidra, or detach and re-attach `llibcew.gpr.fidb` under Tools → Function ID.
Then run Analysis → One Shot → Function ID on the whole program, with no selection.
Expect 33 labels. Lower the Multiple Match Threshold to about 12 to also label `strlen` and `matherr`.

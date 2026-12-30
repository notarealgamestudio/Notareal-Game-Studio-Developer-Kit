# DominoRecomp deep dive (30 December 2026)

The owner gave the link <https://github.com/nikeymikey/DominoRecomp> and asked for a deep dive and a
decision on what can be used to fix Mr. Domino 2. This pass cloned the repo, built its recompiler,
generated the original's C on this machine, read the parts that matter for the sequel's rules, and
changed the one rule that was off. Scratch files stayed in `/tmp` (`/tmp/DominoRecomp`, `/tmp/psxr`,
`/tmp/drgen`, `/tmp/origx`); no disc data and no generated code are in the repo.

## 1. What the link is

`nikeymikey/DominoRecomp` is a wrapper project for **static recompilation** of the original US disc
(`SLUS-00804`): the PS1 MIPS code is translated to C and compiled as a native x64 program. The repo
holds **no game code, no disc image and no BIOS** (its README says so: "only configuration, build
scripts and notes"). Its content:

| Part | What it is |
|---|---|
| `game.toml`, `game_options.toml`, `disc_probe.json` | disc identity (`SLUS-00804`, data track md5 `430321edbfffcd5afe023776789bed0a`, entry `0x80047E64`, load `0x80010000`) and runtime options (`overlay_cache = true`) |
| `seeds/ghidra_funcs.txt` | 735 seed addresses: first-pass boot-EXE JAL targets (the start points the recompiler is told about) |
| `symbols.toml`, `psx_symbols.h`, `tools/sync_symbols.py` | a progressive name map with one entry (`BootEntry 0x80047E64`); `emit=false`, nothing emitted |
| `tools/ram_hunt.py` | talks to the runtime's TCP debug server (RelWithDebInfo builds only): RAM snapshot/diff, write-trace with the guest PC, memory pokes, and `stage N` (writes the stage counter so the next stage end loads stage N) |
| `docs/stage-select-findings.md` | stage counter `0x800B2D98` only drives advancing; save-load routine `0x80030D4C..0x80030E40`; stage advance `0x800130E0..0x80013118` |
| `mods/preloaded/` | empty (no packages) |
| `.gitmodules` | `psxrecomp` (pinned at `cf96cd63`, framework `v0.3.1-alpha-691`) and `recomp-ui` (empty dirs in a plain clone) |

The README claims: boots at correct speed, all six stages covered by 437 native overlay shards,
77 interpreted instructions per frame left (BIOS-assembled code).

## 2. What the pipeline gives (done on this machine)

The framework's recompiler (`psxrecomp/recompiler`, `psxrecomp-game`) is a **GCC/C++ emitter**: it
turns each MIPS instruction into a statement of C that operates on a `CPUState`. It is not a
decompiler: the output is annotated disassembly, one statement per instruction, with the raw word
and the address in a comment. Example (`func_8001D220`, the lay routine):

```c
cpu->gpr[3] = 0x800B << 16;                              /* 0x8001D228: 0x3C03800B */
cpu->gpr[3] = psx_cyc_load_half(cpu, cpu->gpr[3] + 32372, 3, 0x8u);  /* 0x8001D22C: 0x94637E74 */
```

Build and run (Linux, gcc, cmake, ninja; about 10 s to generate):

```
git clone --recurse-submodules https://github.com/nikeymikey/DominoRecomp /tmp/DominoRecomp
git clone https://github.com/mstan/psxrecomp /tmp/psxr && git -C /tmp/psxr checkout cf96cd63
cmake -S /tmp/psxr/recompiler -B /tmp/psxr/build-recompiler -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/psxr/build-recompiler      # target psxrecomp-game
/tmp/psxr/build-recompiler/psxrecomp-game <extracted>/SLUS_008.04 \
    --seeds /tmp/DominoRecomp/seeds/ghidra_funcs.txt --out-dir /tmp/drgen --strict
```

Result: exit 0; 97 shards `SLUS_008.04_full_00..96.c` (12.9 million lines, 306 MB),
`SLUS_008.04_decls.h` (5227 functions), `SLUS_008.04_dispatch.c`, `SLUS_008.04_full.ranges`.

**Overlays.** The README's "overlay cache" is for code the game streams into RAM while playing;
the repo holds no capture. For this game the stage code is on disc after all:
`STAGE01/STAGE01.BIN` .. `STAGE06/STAGE06.BIN` are the six stage overlays and load at
**`0x800C2000`** (file offset = address − `0x800C2000`). Our own
`games_source/mr_domino_2_psx/tools/overlay_dis.py` already decodes them (switch stubs, boards,
tiles). So the recomp repo's overlay machinery is not needed for rule work; a plain disassembler
on the disc file is enough.

## 3. Decision: what is usable for Mr. Domino 2

**Usable**

1. **The generated C as a check for main-EXE rules.** The original's score, speed and stage code
   lives in the main EXE; the recompiled C gives every address with its instruction. This pass used
   it to confirm four rules and to find one wrong one (section 4).
2. **The address map** (5227 functions, the stage table) for any later question about the original.
3. Nothing else. No data, no code to copy: the runtime is an x64 PC program that runs the original
   on a PC; the sequel is a PSn00bSDK PSX executable.

**Not usable**

- There is no original source and no decompilation in the repo (only the 735 seed addresses and one
  symbol), so there is nothing to port.
- `ram_hunt.py`, the TCP debug server, save states and the mod loader are tools for playing and
  poking the original; our checks already run the original in pcsx_rearmed with scripted input and
  RAM dumps.
- The overlay capture/compile path only makes the original faster on a PC. It does not describe the
  stage rules; the stage code itself is on the disc (section 2).

## 4. Rules checked against the recompiled original

| Rule | Original (address) | Mr. Domino 2 | Change |
|---|---|---|---|
| Score add and clamp | `0x8002272C`: `score += a0`; if `< 0` → 0; if `> 0x000F423F` → 999,999; last delta `0x800A52E4` = `a0`, or 0 when a negative add was clipped at 0 | `score_add()` clamps 0..999,999 | none |
| Speed score | `0x8001A688..0x8001A764`: state from buttons (`0x800B76FC` & `0x800A5DDE` = up → 2, & `0x800A5DE0` = down → 0, else 1); delta −1 for state 0, +1 for state 2, +3 for state 3, none for state 1. Once per 2-frame tick | UP +1, DOWN −1, accel state +3, every 2 frames | none |
| Forced speed state | setter `0x80019B24`, tile id = `(cell >> 19) & 0xf` read at `0x80019A50`; timer `0x800B2E98` counted down at `0x8001B68C`. **Kind 1 (acceleration): 20 ticks** of state 3 → fast speed and +3 a tick = **+60 points**, then the button state returns. Kind 2: 5 ticks of state 0 (−1 a tick) | accel tile: `fast_t = TILE_TIME` **150 frames**, one-off **+100**, +3 a tick while it runs (+325 in all), popup `SPEED BONUS +100` | **fixed**: `ACCEL_TIME 40` (20 ticks of 2 frames), +3 a tick only (**exactly 60**), `SPEED UP!` banner, no lump, `tile_pop_t` popup removed |
| Trick payout and popup | `STAGE01.BIN` at `0x800C2000`, stub `0x800C28D4..0x800C2928`: if FAST flag `0x800A5248` ≠ 0: `score_add(K × link × 2)` and popup `(K×2, link)`; else `score_add(K × link)` and popup `(K, link)`; popup call `0x800341A0(base, link)` | `base = val × (speed_sel ? 2 : 1)`, `cut_pay = base × chain_tricks`, `pop_bonus = base`, `pop_mul = chain_tricks` | none (first check in code) |
| Clear bonus | `0x80021808`: `score_add((stock − cells) × 10)` with stock `0x800A5E3C` (starts at 88) and cells `0x800B7E74` (88) | `2000 − 10 × standing` | none (not settled, see 6) |
| Score clear | `0x8002717C` (`score = 0`). The EXE never calls it; every stage overlay calls it in its stage entry/retry code: `STAGE01.BIN` `0x800C214C` and `0x800C2154` (handler `0x800C2128`, reached from the stage table `0x80010018`, stages 1..6 → `0x8001319C..0x800131EC`), `STAGE02.BIN` `0x800CD67C`, `STAGE04.BIN` `0x800C21FC`, `STAGE05.BIN` `0x800C9334`, `STAGE06.BIN` `0x800C25EC`, `STAGE14.BIN` `0x800C2144`/`0x800C2154` | score kept by the reset tile | none (closes the open item; no reset-tile caller) |

Notes:

- The stage table at `0x80010018` has 14 entries: stages 1..6 go to the overlay handlers, 7..13 to
  the default `0x8001320C`, 14 to `0x800131FC`.
- The acceleration burst change makes a lap about 130 frames longer than before (150 frames of
  fast speed become 40; a bot lap that fired at frame 2420 fires at 2552). Three host-test bot
  loops and the stage 8 branch-geometry check (the play-room toy dart volley shifted into the
  run-up to the fork) were adjusted to that; see `ds/tests/domino2_host_dump.c`.
- The 20 ticks are exact: `update_run` reads `fast_t` before the frame's count-down into
  `accel_t`, and the score block uses `accel_t`, so the 40 fast frames pay 20 ticks × 3 = 60
  points with no off-by-one (the host check is `score - sc_tile == 60`).

## 5. Changes made in this pass

- `games_source/mr_domino_2_psx/src/main.c`: `ACCEL_TIME 40`; `TILE_TIME` stays for the
  deceleration tile; `TK_ACCEL` sets `fast_t = ACCEL_TIME`, banner `SPEED UP!`, no `score_add(100)`;
  the `tile_pop_t` / `SPEED BONUS +100` popup is removed.
- `ds/tests/domino2_host_dump.c`: two new checks (the burst is 40 frames; the whole burst pays
  exactly 60 points, no lump), three bot loops 2500 → 3200 frames, the stage 8 branch test skips
  the play-room dart frames.
- This file; `docs/MR_DOMINO_FUNCTION_DEEP_DIVE.md` open items; `docs/SESSION_LOG.md`;
  `ds/kit/nrknowledge.js` (`mr-domino-recomp-rules`); `games_source/mr_domino_2_psx/README.md`
  (thirty-fourth build).

Build (PSn00bSDK 0.24, `/tmp/d2build`): host tests 733 pass 0 fail; `mrdom2.exe` 970,752 B md5
`88fb64c45bbfdb79b1e2862f3d42ef69`, ISO 323,195,376 B md5 `894dfbd05284fb6d93edbab6b6419241`,
cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`, zip 280,333,150 B md5 `7514b2b507f1ef3fc18c6bfedbb350cb`.

## 6. Still open

- **Clear bonus.** `score_add((stock − 88) × 10)` at `0x80021808` is guarded by a counter
  `0x8009CECC >= 6000` and a call `0x800183B0() == −1`, and the longplay's results screen shows
  `+ 9500` with `DOMINOES LEFT BEHIND 0`; how 9500 comes out of that formula is not settled (it
  needs a RAM dump at the results screen). The sequel keeps `2000 − 10 × standing`.
- **Deceleration tile.** Kind 2 sets 5 ticks of state 0, while the measured half-speed lasts about
  120 frames (`overlay_dis.py` notes) and the sequel uses 150 frames of `slow_t`. The speed half and
  the score half are not separated yet; the sequel is unchanged.
- **Not seen in pcsx_rearmed.** The accel tile change was checked in the host harness only (bot
  run); the emulator run was not repeated.

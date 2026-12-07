# Handoff: Squared Circle Icons (N64) — make it run at a playable speed

Owner of this work from here: Freebuff. Claude is working on everything else in the kit and will not touch `ds/engine/wrestling64` or `n64/nr_present32.h` until this is handed back.

Game: `ds/engine/wrestling64/` (ROM `nr_wrestling64.z64`). Do not rename it.

## Status (2026-12-03)
- Menus, Men's Story card and matches all run and look right in the headless emulator (see "Test" below). `test_wrestling64` passes (39 checks).
- **Not playable yet.** Headless frame cost is roughly 10 harness frames per game frame. The emulator's timer likely overstates real time by 3-5x, but this has **not been measured on real hardware or on the RG DS Plus**. Treat every number below as emulator scale, useful for ratios only.
- Not yet checked: later story chapters, win/loss progression, audio.

## Why it is slow
`source/soft.h` is a CPU software rasteriser: a 320x240 BGR555 framebuffer `fb`, `fill_poly` (flat), `fill_poly_tex`, `fill_poly_gouraud`, `obox`, `seg`, `zbuf`. The RDP is idle. The VR4300 FPU is slow and not pipelined, divide is ~29 cycles, `floorf`/`ceilf`/`sinf` are library calls. No Mercy and WrestleMania 2000 hand polygons to the RSP/RDP, which fills textured, shaded, z-buffered triangles in hardware while the CPU prepares the next frame.

Current per-frame split (profile ticks/47000, emulator ms): cache ~10, wrestlers ~95, HUD ~3, present ~25. Wrestlers are about 70% of the remaining cost.

## Already done (committed or in the working tree you receive)
- Integer-stepped textured and gouraud loops, perspective once per 8 px.
- 32-bit fixed-point 1/z depth buffer; dirty-row `zclear()`.
- `obox` back-face culling; one light value per ring vertex in `fig.c`.
- Static layer cache in `main.c` `draw_match_scene`: `cacheA` (stands, stage, ramp, truss), `cacheR` (barricade + ring, 0 = transparent), `cacheF` (finished backdrop, crowd refreshed every 4th frame). Camera quantised to 1/8 m (bypassed while `G.shake>0` or `WR_BARB`). Invalidate with `ck_valid = 0`.
- `ifloor`/`iceil` instead of libm calls.
- `nr_present32_bgr555_lut` in `n64/nr_present32.h` (opt-in, 128 KB table, 4-px unrolled). Shared kit file, other N64 games use `nr_present32_bgr555`.
- Clock to reach game-frame 20000: 4:41 -> 4:33 after the last round (not a big win; the CPU path is near its limit).

## Recommended fix: move the world to the RDP
1. Use libdragon `rdpq` (`/opt/libdragon`): set a 32-bit RGBA surface as the colour image and a 16-bit z surface; draw wrestler boxes/limbs, ring, barricade and stands as `rdpq_triangle` (shade + zbuf, textured where the arena textures are used). Keep the existing mesh/animation code in `fig.c` and only replace the fill calls.
2. Draw the HUD (bars, names, timer, text) after the RDP finishes, onto the same 32-bit surface.
3. The **RG DS Plus (stock ParaLLEl)** decodes CPU-written 16-bit framebuffers wrongly, which is why the game presents through a 32-bit display. An RDP-rendered 32-bit surface avoids that CPU copy entirely and should display correctly. The user cares most that it looks right on that device; verify the first shot visually against `/tmp`-style emurun screenshots and keep the look (flat-lit blocky wrestlers, red/blue ring, NOTAREAL stage screen).
4. Remove the CPU cache path once RDP drawing is in; keep `soft.h` available only if something still needs it.
5. Low-poly discipline: the speed of the reference games comes from small polygon counts and tuned display lists, not just the RDP. Check the wrestler box count in `fig.c` and merge limbs where the silhouette allows.

Interim cuts if the rewrite is delayed: skip crowd refresh when the camera is still, draw wrestlers at half resolution when far, reduce wrestler box count at distance.

## Build
```
cd ds/engine/wrestling64
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
touch source/*.c      # soft.h is not a make dependency
make
```
`NOTAREAL_KIT ?= ../../../n64` must resolve to `/<repo>/n64`.

## Test
```
cd ds/tests && node test_wrestling64.js        # 39 checks
python3 tools/emurun.py ds/engine/wrestling64/nr_wrestling64.z64 /tmp/w 3200 --shots 3100 \
  --keys "100-130:START,1050-1075:DOWN,900-925:A,1300-1325:A,1700-1725:A,2100-2125:A,2500-2525:A,2900-2925:A"
```
Emulator input lags badly: hold buttons >= 25 frames and space presses out. N64 pad A maps to libretro B. Expected shot at frame 3100: ring match, "GET READY", STEVE vs JOE (roster changed 2026-12-07).

## Profiling inside the ROM
Build with `-DWR_PROF`, read `TICKS_READ()` around each draw stage, print with the on-screen text. ticks/47000 is the emulator-scale "ms". Use ratios, not absolutes.

## Rules (from the owner)
- Never present a placeholder as finished; report speed honestly (hardware unverified, audio unheard).
- Keep every engine's tools and timeline mode intact; document every fix for the internal AI Joy in `ds/kit/nrknowledge.js` (entry `n64-soft-renderer-speed` already exists — extend it).
- Commit and push each chunk to main (fetch/merge first); check CI.

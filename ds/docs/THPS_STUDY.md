# THPS 1/2/3 (N64) study — what was used for the DS skate engine

## Honest limits
- Level geometry in the THPS ROMs is compressed and could NOT be extracted. Layout notes come from captured emulator frames plus general knowledge of the games, not from decoded level data.
- Menus past the first screens of THPS2/3 were not reached in the emulator.

## Applied to engine/skate3d
- Vert: launch vy = 0.14 + spd*0.95 (cap 0.34), speed drops to 40% on launch; hang-time gravity x0.5 near apex; apex turn; air travel heading = yaw + spin so spinning does not bend the flight path.
- Spin counted per 180 degrees at landing; yaw += spin then spin = 0 so heading is kept.
- Lip stall on coping (UP = nose, DOWN = tail, none = axle) with drop-in; coping check uses `lip = vert` captured at the top of try_grind (clearing vert first made it a plain 50-50 — bug fixed).
- REVERT (R) within 22 frames of a vert/wall landing; +150.
- Combo banks after a delay (bank_t) so tricks chain like THPS.
- Bowl layout: wall-to-wall flow line (left-wall rail plus two manual-pad ledges). Layout principles from THPS: manual pads before vert walls, perimeter quarter pipes, gaps, several heights.

## Test harness quirks (DeSmuME python)
- Needs SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy.
- X/Y read as held until emu.input.keypad_update(0).
- Write memory with emu.memory.write_long; get symbol addresses from `nm` on the ELF (rebuilds move them).
- Game loop runs about half speed per emu.cycle(): hold keys about twice as long.

## Not verified yet
Revert and grab-hold in vert; Bowl layout only checked visually (ledge pad renders).

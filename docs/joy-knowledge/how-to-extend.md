# Legend Of Stevie — how to extend

## Add an enemy type

1. Add a row to `FK[]` in `ds/engine/stevie3d/source/main.c`: name and the four message strings, then health, damage,
   `blocks`, `ranged`, sight, patrol speed, chase speed, strike reach, body scale, radius, wind-up seconds, wake
   seconds, and the ranged stand-off in metres (0 for a melee enemy).
2. Set `FOE_N` to the new count, add a row of patrol posts to `POST`, and add the name to the `FOE_` enum.
3. Nothing else: `foe_update`, `hit_foe`, `draw_foe`, the collision loop and the spawn loop all read the table.
4. Add a panel row if the new enemy needs one, and keep the rows inside y = 130..157, 9 px apart.
5. Build, run, and read the row back with `ds/tools/readpanel.py` — do not trust your eye on the small font.

## Change a fight number

1. In the ROM, press `SELECT` twice: the bottom screen becomes the fight-number page (49 rows).
2. `UP`/`DOWN` picks a row (hold to scroll), `LEFT`/`RIGHT` changes the value (hold to repeat), `B` puts the row back.
3. The game reads the same variable, so the next swing uses the new number. `SELECT` closes the page and writes the save.
4. The defaults are the initialisers of `lightDmg`, `heavyDmg`, the rest of the `PL_` block, and the `FK_DEF[]` table in
   `source/main.c`; `tune_defaults()` copies `FK_DEF` into the live `FK` at boot and records `plDef[]`.
5. The save is unproven on a chip (see `docs/STATUS.md`): if the page prints `NO SAVE CHIP`, a reboot restores the
   defaults and only the in-run change is real.

## Add a number to the fight-number page

1. Ash or sword: add a variable, its pointer to `pl_ptr()`, then a row in `PLF[]` (name, low, high, step) and its default
   to the initialiser list. `PL_N` is the row count, so update it.
2. Enemy: add the field to `FoeKind`, a row to `FKF[]` with `offsetof()`, `isInt` and the limits, a name to `FKF_NAME[]`,
   and a value to every `FK_DEF[]` row. `TUNE_N` grows by itself.
3. Keep the page at 11 visible rows (`TUNE_ROWS`); the scroll bar and the `ROW n OF m` line follow the table.
4. Read the value back with `ds/tools/readpanel.py` or a screenshot, not your eye on the small font.

## Change the music

1. In the ROM, open the game-numbers page (`SELECT` twice) and scroll to the last eight rows: `MUSIC ON`, `MUSIC TRACK`
   (0 = auto, 1 = GRIME, 2 = BOSS), `TEMPO`, and the master, bass, stab, bleep and drum volumes. The footer prints the
   live position, e.g. `GRIME BAR 1 STEP 29  MUSIC ON`.
2. The notes are 32-step tables in `source/music.c`: `G_BASS`, `G_STAB`, `G_BLEEP`, `G_KICK`, `G_SNARE`, `G_HAT` for
   GRIME and the `B_` set for BOSS. A value is a MIDI note (69 = A4); 0 is a rest. The kick is MIDI 24 on the PSG.
3. Add a track by writing six tables, a row in `TR[]`, and raising the track limit in `music_set()` (`MUS_TRACK`).
4. The channels are fixed: 8 bass, 9 detuned bass, 10/11 stab, 12 bleep, 13 kick, 14 noise. The noise channel carries
   both snare and hats, so a snare on a step replaces that step's hat.
5. The tempo uses the frame time the ROM measures, not 1/60 s; keep that, or the music slows with the frame rate.
6. Sound cannot be heard in this workspace. Every DS harness run is muted, so a claim about how it sounds needs the
   owner's hardware.

## Add a blow that the shield can block

Call `hurt_ash(dmg, kx, kz, message)` with `kx, kz` pointing **away** from the blow (Ash's knockback direction). The
shield test turns that into the direction of the blow and blocks it when it comes at Ash's front.

## Move the level layout

1. In the ROM, press `SELECT`: the bottom screen becomes the level page.
2. `L` / `R` pick a marker (spawn, nine posts, chest, four props), the pad moves it, `A` puts Ash beside it, `B` puts
   it back, `X` changes the draw radius, `SELECT` closes the page.
3. The values live in `POST[]`, `PILL[]`, `chest.x/z` and `spawnX/Z`. Their defaults are `POST_DEF`, `PILL_DEF`,
   `CHEST_X/Z` and `(0, 18)`, copied by `layout_defaults()` at boot. Closing the page writes the save; whether the chip
   answers is printed on the fight-number page (`NO SAVE CHIP` when it does not).

## Add a marker to the level page

1. Extend `SEL_N` and the index mapping in `marker_get`, `marker_set`, `marker_reset`, `marker_label` and `marker_sub`.
2. Draw it in `level_page()` with `map_sx`/`map_sy` and give it a colour in `marker_col`.
3. Keep the label at most 12 characters; it starts at x = 180 and the screen ends at 255.
4. Test it with a throwaway build whose `sel` starts at the new index: the harness drops some short `L` presses, so
   cycling nine markers is not a reliable test route.

## Test a fight change

1. `python3 ds/tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/x 700 --keys "300-660:Y" --shots 400,690`
   The harness runs this ROM at about one frame a second, so keep a run under about 250 frames or the 5-minute command
   limit cuts it. `--save 2` (or 5) forces a save type, `--savin`/`--savout` carry a `.dsv` between runs.
2. `python3 ds/tools/readpanel.py /tmp/x_00690.png 157 "KILLS 0   SWORD 30/30"`
3. Quote only numbers that a frame showed, and say plainly what no frame showed.

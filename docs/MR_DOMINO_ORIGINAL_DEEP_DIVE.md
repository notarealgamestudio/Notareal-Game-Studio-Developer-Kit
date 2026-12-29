# No One Can Stop Mr. Domino — Deep Dive and Scope for Mr. Domino 2

Date: 2026-12-25. Author: Freebuff. Purpose: a full study of the original game (its ROM and its
documented design) so the sequel's scope is clear and nothing is guessed.

Two evidence streams:

1. **The owner's US disc** (`SLUS_008.04`, extracted to `/tmp/orig_extract/`): file inventory, MIPS
   executable disassembly (capstone), data tables, save code, ranking code, stage overlays, DMN
   animation files, movie and sound banks. Addresses below are PlayStation RAM addresses (the EXE
   loads at `0x80010000`; stage overlays load at `0x800C0000`). Tools used: `/tmp/dom/mdis.py`,
   `/tmp/dom/xref.py`, `/tmp/dom/ptrs.py` (session scratch, same methods as `ds/tools/psx_rip/`).
2. **Published sources**: US manual PDF, GameFAQs FAQ 4684 (Tseng, 1999), GameFAQs cheats and
   reviews, speedrun.com guide "Character Info and Unlocks" and leaderboards, TCRF, Wikipedia,
   MobyGames, Hardcore Gaming 101, psx-spx, and the DominoRecomp project's stage-select notes.

A companion machine-readable summary is in `ds/kit/nrknowledge.js` (entries starting
`domino2-original-`). This document is the design reference for plan §21.

---

## 1. Release facts

| Item | Value |
|---|---|
| Titles | JP ドミノ君をとめないで。 / US **No One Can Stop Mr. Domino** / EU **Mr. Domino** |
| Developer / publishers | Artdink; JP Artdink, US Acclaim, EU JVC Music Europe |
| Serials & dates | JP SLPS-01095 (8 Jan 1998), JP Best Choice SLPS-02536 (6 Jan 2000), EU SLES-01354 (Sep 1998), US **SLUS-00804** (30 Nov / 2 Dec 1998) |
| Players / save | 1 player, no 2P mode; **1 memory card block**, one save per card |
| Credits | Director Tomotsu Satō, producer Masahisa Okamoto, programmer Tatsuo Oku, artist Shuji Kasai, composer Shingo Murakami |
| JP ending theme | 「KICKがカンジン」 by FUNNY GENE (not in the US disc) |
| Campaign length | about 20 minutes played clean; under 12 minutes with constant acceleration; speedrun record 9:15 (Any% Slow, D△M•?0, Turbo) |
| Not present | no stage select, no bonus stages, no 2P, no difficulty setting (SLOW/FAST is a scoring choice) |

Genre: Artdink calls it a "domino-chain action game"; the US box says "3D strategy puzzle". The
honest description is **run-and-lay puzzle racing**: you drive an unstoppable domino around a closed
course, build a chain, trigger stage gadgets, and then chase a score rank.

---

## 2. The six stages

Names are the in-game English titles (FAQ 4684; corroborated by the speedrun guide and the
Japanese titles on Artdink's site / ja.wikipedia). "Tricks" are the stage's required gadget switches;
"supply" is the starting domino count. C = floor TMD objects, O = prop TMD objects, measured from the
disc headers (`C0n.TMD` / `O0n.TMD`).

| # | English title | Japanese title | Place at giant scale | Tricks | Supply | C / O | Texture pages |
|---|---|---|---|---|---|---|---|
| 1 | **Phat Tony's Casino** | あそびに行くからね。 | Casino floor: billiards, dice, chess, dominoes, playing cards, chips | 5 | 88 | 40 / 91 | B0100–0102, B0109 |
| 2 | **Shop Till You Drop** (also "Shop 'till you drop") | コンビニにほえろ！ | Japanese convenience store: giant snack boxes (real brands, two renamed in US/EU), shelves, a climb to the top shelf | 7 | 130 | 57 / 96 | B0200–0204, B0209 |
| 3 | **Grandpa's in the House** | じいちゃんがフルパワー。 | Japanese family home: kitchen, fridge, living room, stairs to a raised room; every switch carries a family member's face | 5 | ~130–150 | 30 / 296 | B0300–0304, B0309 |
| 4 | **Tripping in the Park** | 晴れた日は、ドドドドド。 | Public park: trees, stone paths, benches, fire, ladders; has optional side areas with extra switches | 5 required + extras | ~130–150 | 54 / 165 | B0400–0404, B0409 |
| 5 | **Fun Park Massive** | グッナイエブリバディ。 | Night amusement park: Carousel, Rocket, Bumper Cars, Big Top, Ferris wheel, coaster, train, pirates, fireworks | 8 required + extras | ~130–150 | 60 / 177 | B0500–0504, B0509 |
| 6 | **No One Can Stop Mr. Domino** | ドミノ君をとめないで。 | Town in **three sub-stages**: sewer, street/sidewalk, building rooftop; tanks appear; the character's ending plays after the rooftop | 3 parts (6-1, 6-2, 6-3; 6-3 has 1+3 = 4 required) | ~130–150 | 86 / 159 | B0600–0603, B0609 |

Trick-count evidence: speedrun guide ("remaining 6 switches" on stage 2, "1 switch + 4 switch" on
stage 3, "5 required switches plus one extra" on stage 4, "8 required switches plus two extra" on
stage 5, "6-1 and 6-2 full combo, then 6-3 is 1 switch then 3 switches" on stage 6); stage 1's 5
from a full playthrough write-up. The FAQ's "activate all of the trick tiles" is loose wording; the
manual says "activate the target number of tricks", and each stage has its own target.

Other stage facts:
- Tricks restore a set number of dominoes when fired (supply economy is part of each stage's design).
- Alternate routes/branches exist (stage 4's extra area; stage 3 has different routes; stage 2's
  shelf climb; stage 5's rides). Only the required tricks must fire to clear; extra switches pay
  score.
- Stage-specific mechanics: rising/falling floor panels and a freezer on stage 2, family trick
  reactions on stage 3 (chaining all tricks changes the last reaction), park side areas on stage 4,
  the three-part finale on stage 6.
- Chaining a trick into the next switch through a **Hint Tile** pays a multiplied bonus; a
  one-push full combo is the designed high-score route.

See `docs/MR_DOMINO_STAGES_4_6_DEEP_DIVE.md` (26 Dec 2026, re-decoded after the owner sent the disc) for the
full study of stage 4 (open park, 5 required + 4 optional switches, prop cues, 81-node branch rail with 7
forks) and stage 6 (three sub-stages in one town model: sewer, street and rooftop, each with its own start
and lane grid; 11 switches 3+4+4; tile kinds 6/7/8).

### 2.1 Rank ladder and thresholds (decoded from the ROM)

The ROM holds the rank names as a pointer table at `0x80073440`:
`TOWN, CITY, COUNTY, COUNTRY, U.S., WORLD, EARTH, UNIVERSE` (8 ranks, low to high).
The screen composes `YOU ARE THE BEST` (`0x80010DD4`) + `IN THE` / `ON THE`
(`0x80010DF4` / `0x80010DEC`) + the rank word.

The score thresholds are a table of **6 stages × 8 u32** at **`0x800734C4`** (index = score must
reach this value for that rank). The rank compare routine at `0x80036F10` reads the stage number,
the stage score, loops the 8 thresholds and keeps the highest rank reached. The results screen
(`0x80038FB8` onwards) draws the rank word from the pointer table.

| Stage | TOWN | CITY | COUNTY | COUNTRY | U.S. | WORLD | EARTH | UNIVERSE |
|---|---|---|---|---|---|---|---|---|
| 1 Phat Tony's Casino | 1000 | 1800 | 3000 | 5000 | **8000** | 12000 | 15000 | 25000 |
| 2 Shop Till You Drop | 2000 | 4600 | 6000 | 8000 | **12000** | 18000 | 30000 | 40000 |
| 3 Grandpa's in the House | 2000 | 2800 | 4000 | 6000 | **8000** | 13000 | 18000 | 28000 |
| 4 Tripping in the Park | 1800 | 3000 | 5000 | 7000 | **9000** | 20000 | 30000 | 40000 |
| 5 Fun Park Massive | 3000 | 5000 | 8000 | 18000 | **28000** | 42000 | 60000 | 70000 |
| 6 No One Can Stop Mr. Domino | 1000 | 3000 | 5000 | 7000 | **10000** | 20000 | 30000 | 40000 |

Cross-check: the speedrun guide's "Best in the U.S." minimums on the SLOW setting are 8000, 12000,
8500, 10000, 28000 and 10000. The ROM table matches stages 1, 2, 5 and 6 exactly; stages 3 and 4
differ by 500 (8000 vs 8500, 9000 vs 10000) — guide measurement or a regional/version difference.
The guide also notes FAST pays nearly double score for the same threshold.

**Unlock rules tied to the ladder**:
- **Bruce**: finish/beat the game with Mr. Domino or Miss Domino.
- **Pierre-Domino**: "Best in the County" (JP 県内一) or better on **all six stages**, then finish the game.
- **D△M•?0** (the alien domino): "Best in the U.S." (JP 東洋一) or better on **all six stages**, then finish the game.

Per-stage best rank is saved (see §5): 6 bytes at payload offset `+0x14`.

Results-screen wording (partly from the current build and reviews; rank words and thresholds are
confirmed from the ROM): `CLEAR STAGE`, `SCORE`, `RANK IN`, `NAME ENTRY`, `CONTINUE`, placing
(1st–10th), `DOMINOES LEFT BEHIND`, `NUMBERS LEFT`, final score and the `YOU ARE THE BEST ...` rank
line. A review confirms the dominoes-left-standing penalty and a chain-colour high-score entry with
non-letter name entry.

---

## 3. Characters

Five playable characters. Only the first two are available at the start; the other three also appear
on courses as **intruder/obstacle characters** ("jama" in the code — Japanese 邪魔, "obstacle") when
not selected.

| # | US name | JP name | Speed / trait | Unlock | Ending | DMN vertex count |
|---|---|---|---|---|---|---|
| 1 | **Mr. Domino** | ドミノ君 | normal (default) | start | Jumps from the rooftop, shatters into an ordinary domino; a young woman picks him up | 90 |
| 2 | **Miss Domino** | ドミーナちゃん | same as Mr.; skips instead of running (cosmetic) | start | Runs into a wall, becomes a normal domino; Mr. Domino joins her | 120 |
| 3 | **Bruce** | ドミノザエモン | slightly faster, harder to control | beat the game | Explodes into a normal domino; a black bird carries him off into the sunset | 98 |
| 4 | **Pierre-Domino** | ピエール・ドミノ | slowest, runs out of breath fastest | County (or better) on all six + beat the game | Collapses exhausted into a domino; the sky rains on him | 88 |
| 5 | **D△M•?0** | ド☆ミ△○ | fastest, moves "very unusually"; the glyph string is the name | U.S. (or better) on all six + beat the game | Melts to goo, becomes a domino, a UFO beams him up | 120 |

- The **SELECT NUMBER** screen picks top and bottom pips (0–9 each; DOWN changes the lower half).
  No source shows a mechanical effect for the pips — they are a cosmetic/identity choice.
- The player character cannot be changed mid-game.
- Speed hierarchy: Pierre < Mr. Domino = Miss Domino < Bruce < D△M•?0.
- Manual copy: "Characters other than Mr. Domino or Miss Domino appear as intruders but once you
  finish the game using either Mr. Domino or Miss Domino, you can play with different characters."
- Manual on intruders: "These troublemakers appear on the course and get in your way." Getting hit
  does **not** kill: Dom reels and is shoved into an adjacent lane, breaking the chain being laid.

---

## 4. Rules, controls and scoring

### 4.1 Controls (default; BUTTON ASSIGN lets every action be remapped)

- D-pad **Up** accelerate, **Down** slow down, **Left/Right** shift lane diagonally.
- **Square / Circle / Cross / Triangle** = drop a domino behind you. All four do the same; the
  button must be **held**, not tapped.
- **START** = pause / confirm. L1/L2/R1/R2 unused by default.

### 4.2 The loop

1. Dom runs around a closed course on his own; the player steers lanes and throttles speed. The
   camera is a quarter/behind view that pre-rotates into corners (a well-known quirk).
2. Holding a face button drops one domino per tile behind him from a fixed stock.
3. **Trick switch**: a raised switch tile in front of a gadget. A domino laid on it is "armed"; the
   falling chain fires it.
4. **Lap bump**: after a full lap Dom runs into the **first standing domino**; he stops and the
   chain falls. A **gap** (more than one tile between dominoes) stops the chain; dominoes past the
   gap stay standing for the next pass. A gap is not a game over.
5. **Hint Tile** (glowing crosshairs): a domino laid on it continues a chain from the trick that
   just fired, so a chain can run switch → hint → switch and link tricks. Linking tricks multiplies
   their bonus; a single-pass full combo pays the most.
6. **Trick cutscene**: firing a switch cuts to a short camera shot of the gadget doing its comedy
   routine; the gadget's debris/mechanism lands on the next Hint Tile to continue the chain.
7. **Clear**: fire the stage's required number of tricks (not necessarily all in one chain).
8. **Dominoes**: changing tricks restores a set number of dominoes. Running out before the required
   tricks fails the stage.
9. **Stamina**: drains constantly; Dom's body darkens as it falls; at zero he turns into a plain
   domino → GAME OVER. Recover Tiles refill it. Stamina is roughly "just over two laps" at base
   speed on stage 1.
10. **Continues**: a pool of restarts is granted per run (the "RESTART Xn" count on the menu and the
    saved byte). Running out sends the player back to the start. Pause menu: **RESTART** (restart
    current stage), **RETIRE** (back to title), **EXIT** (resume).

### 4.3 Floor tiles

| Tile | Manual name | Effect |
|---|---|---|
| Hint Tile | Hint Tile | Continues a chain from the trick that just fired to the next switch; needed for combos |
| Reset Tile | Reset Tile | Wipes laid dominoes and re-arms tricks — **does not refill stamina and does not clear the score**. The standard score-banking technique: fire tricks short of the clear count, hit Reset, repeat |
| Recover | Recover Tile | Refills all stamina, single use (red cross) |
| Acceleration | Acceleration Tile | Forces a burst of speed (blue flashing); dangerous near obstacles |
| Deceleration | Deceleration Tile | Forces slow-down (red flashing) |
| Stage-specific | — | e.g. stage 2's rising/falling floor panels and freezer; stage 4's side routes |

### 4.4 Scoring

- **Speed is score**: holding Up increases score continuously; Down drains score (easier to
  survive). The SLOW/FAST start choice changes the rate (FAST ≈ double score for the same rank
  thresholds). *(Correction, 29 Dec 2026, measured on the original: UP = +1 point every 2
  frames, DOWN = −1 point every 2 frames, no throttle at normal speed = flat, and the SLOW/FAST
  choice alone gives no points. The score is clamped to 0..999,999. See
  `MR_DOMINO_FUNCTION_DEEP_DIVE.md` §1.)*
- **Domino Power Gauge**: a thermometer that fills with the current chain; the longer the chain, the
  more points per falling domino. It changes colour as it fills.
- **Trick bonus**: multiplied when tricks are linked in one chain (double, triple, …).
- **Clear bonus** and a penalty for **dominoes left standing** at results; "NUMBERS LEFT" is the
  remaining supply.
- One-push full combos are worth more than the same tricks in separate passes. Stage-design
  thresholds for the top rank are in §2.1.

### 4.5 A played run: stage 1 (Quick Mart) in the built sequel, pcsx_rearmed, 2026-12-27

The sequel disc (pack 26e, `mr_domino_2.cue`) was played start to finish on stage 1 with scripted
pad input in the pcsx_rearmed harness (`ds/.emu-libs`, HLE BIOS) and the engine's own variables
read from the RAM dump at each checkpoint. This is what the game did, screen by screen.

- **Front end:** title ("PRESS ANY BUTTON!") -> START -> opening cinema (START skips) -> menu
  (START / RESTART X0 / OPTION) -> START -> SELECT CHARACTER (Mr. Domino, the default) -> START ->
  SELECT NUMBER (2 and 5) -> START -> SELECT SPEED (SLOW) -> START -> stage card "QUICK MART / STAGE
  1 - OPEN ALL NIGHT" -> START -> 3-2-1 countdown -> run.
- **Run, lap 1 (90 dominoes, SLOW = 12.5 units a frame, course 16288 units):** holding a face
  button lays one domino every 60 world units behind Dom; a flashing light pad shows where a switch
  is. A pad is armed only when a domino is laid within 70 units along the course and 130 to the
  side of the switch: "TRICK SET: SODA TOWER" (s 2016, lane 0), REGISTER JACKPOT (4064, 90), ICE
  CREAM FREEZE (6080, -90), FIREWORKS (10176, -70), CART RUN (12192, 40). The BARCODE SCAN line
  started 84 units past its pad, so it never armed. Recover tiles print "STAMINA FULL!". Two reset
  tiles (7104 at lane 60, 9152 at -60) are missed at lane 0 (their reach is 55); the accel tile at
  11168 must be crossed away from lane 0 or the speed jumps; the intruder patrols s 5700-7700 at
  lane 100 and is kept 60+ away.
- **Bump and one-bump combo:** when Dom returns to the first standing domino in its lane (90 either
  side) the game prints "BUMP! WATCH THE CHAIN..." and the run freezes while the row falls. The
  chain fell thirteen dominoes, pressed SODA TOWER, cut to the gadget, the cutscene knocked the
  next marked row down ("CHAIN REACTION! THE NEXT ROW FALLS" / "THE FALLING DOMINO SETS OFF THE
  TRICK"), then REGISTER JACKPOT, ICE CREAM FREEZE, FIREWORKS and CART RUN in the same pass. Points
  seen: dominoes 10 + chain length each; the first trick in a chain 500, then 1000, 1500, 2000,
  2500; every trick gives dominoes back (70 each here). The chain stopped at the gap after CART
  RUN ("GAP! THE CHAIN STOPS") because SLUSHIE GEYSER was not armed: the 5 last dominoes stayed
  standing and supply was back to 350 (0 + 5 x 70). 90 dominoes cannot arm all seven pads on one
  lap (about 16 per line, 7 lines = 112), so the stock runs out at the sixth line.
- **Lap 2 and clear:** Dom passes the first standing domino 100+ units to the side of its lane so
  it is not bumped, lays a new line starting 60 units past the last standing domino and one lane
  70 to the side (within the pad's 130 reach and within the 150 gap), then steers into the lane.
  The bump chain runs through the 5 old dominoes and the new ones, presses SLUSHIE GEYSER (combo
  500), and with 5 of 5 required tricks `cleared` is set: after the cutscene the tail falls, the
  result screen opens with "STAGE CLEAR!", PLACE 1ST, TRICKS 5/5, DOMINOES LEFT BEHIND 0, NUMBERS
  LEFT 415, FINAL 12852 (clear bonus 2000, no standing dominoes), and NEXT STAGE 2. START shows the
  TOY STORE card (supply 100).
- **Numbers worth knowing while playing:** at SLOW speed the score drops 1 every 16 frames and at
  FAST it gains 1 every 4 frames, so points bleed while you wait; a trick refunds its own number
  of dominoes; the clear bonus is 2000 minus 10 for each domino left standing; supply 0 with no
  domino standing and the stage not clear is a GAME OVER, as is stamina 0 (4800 on stage 1, about
  2.2 laps at base drain).
- **Correction (2026-12-27):** the sentence that used to sit here ("the original itself was not played
  here; only a partial extract exists") was wrong. The full disc image was on the build machine all
  along (`/tmp/nodisc/track1.bin`). See §4.6 for the original played in the same harness and for the
  differences that playing it showed.

### 4.6 The original played: front end, stage 1 and its controls, pcsx_rearmed, 2026-12-27

**Disc.** `/tmp/nodisc/track1.bin`: 230,959,344 B, volume `NO_ONE_CAN_STOP_MR_DOMINO`, 114,030
sectors, MODE2/2352, every file of the disc (CHARA DMN, STAGE01-06, STAGE13, STAGE14.BIN, STR movies,
SLUS_008.04). It was downloaded on 26 December by an earlier session of this chat. `/tmp/nodisc/nod.cue`
names a Track 2 that is not in the folder; a cue with a single `TRACK 01 MODE2/2352` entry
(`/tmp/orig_full/orig.cue`) boots the disc in the harness (`ds/.emu-libs/bin/emu_fe` +
`pcsx_rearmed_libretro.so`, HLE BIOS) with no keys and no extra files.

**Front end (no keys, emulator frames):** Acclaim notice ~200-700, Acclaim logo ~800-1100, ARTDINK
logo ~1400-1700, memory-card notice, title "NO ONE CAN STOP Mr. DOMINO / PRESS ANY BUTTON!" ~6500, then
attract demos (a long chain, "300", "673 point"). Keys that work: START at the title -> menu
`START / RESTART X0 / OPTION`; START -> `SELECT CHARACTER` (Mr. DOMINO); CIRCLE -> `SELECT NUMBER`
(domino pips); CIRCLE -> `SELECT SPEED` (`SLOW` / `FAST`); CIRCLE -> NOW LOADING -> stage card
"Phat Tony's Casino" -> READY -> GO!! -> run. (Correction, 29 Dec 2026, from a second run with the
harness pad names checked: OK = Cross, Square, Triangle, START and EXIT = Circle, with the hints
"△ ✕ ▢ OK ◯ EXIT"; the earlier note that called Circle OK and Cross exit had the pad names swapped.
See `MR_DOMINO_FUNCTION_DEEP_DIVE.md` §1.4.)

**Stage 1: Phat Tony's Casino, 5 tricks, 88 dominoes.**
- Dom runs the loop by himself through rooms (chessboard -> red dice carpet -> green board game ->
  pool table / bar -> roulette -> billiards room -> toy train room -> ...). The view changes with
  each room and a white flash marks the room change.
- **All four face buttons lay** while held (CROSS, CIRCLE, SQUARE and TRIANGLE each dropped the stock
  from 88 to 72 the same way). The stock counter sits bottom-right with a domino icon.
- **LEFT / RIGHT shift the lane**: steering right across the dice carpet and left again moved the
  line onto another part of the board and the chain crossed other tiles.
- **UP** prints "1 point" and speeds Dom up; **DOWN** slows him down and pays nothing.
- **START** -> `PAUSE!` screen: `RESTART X5` (first row, selected with diamonds), `RETIRE`, `EXIT`,
  with "(X) OK  (X) EXIT" hints. START again resumes the run; EXIT resumes too; the rows wrap with
  UP / DOWN.
- **HUD:** top-left a vertical gauge with a green gem, beside it 5 diamonds (the pips of the number
  picked in SELECT NUMBER); top-right "N point" (68, 132, 142, 148, 166 seen); bottom-right domino
  icon and stock.
- **Falling chain:** when Dom comes round to the first standing domino the row falls (falling
  dominoes glow) and the point counter climbs as it goes.
- **Gadget:** the chain reaching a gadget (a white die on the floor near the red carpet, another at
  the chessboard) shows a ring of red neon letters `GADGET!!` round it, then a full white flash:
  the stock jumps back up (20 -> 80 at the first one) and the score display drops back (it read 0
  after the flash). First gadget ~10760-10790 emu frames with laying held from READY.
- **Day end:** with no keys and with laying held alike, blue `HURRY UP` flashes ~14140-14500, then
  `GAME OVER!!` with `CONTINUE?  YES / NO` ("(X)O OK  (O) EXIT") ~15580-15740: about 6000 emu frames
  (100 s) after READY. So the game ends by the clock, not by laying.
- **CONTINUE? YES** (CIRCLE at 15800): the stage restarts at once: "Phat Tony's Casino" card ->
  GO!! -> run with 88 dominoes and 0 point.

**Not done on the original yet:** firing 5 tricks in one day to see the clear screen, RETIRE, the
answer NO to CONTINUE?, the exact scoring rule behind "point", and what the green-gem gauge measures.
*(29 Dec 2026: the scoring rule, the day clock, the pause dialog (RESTART/RETIRE ask ARE YOU SURE?)
and the front-end buttons were measured in a second pass: `MR_DOMINO_FUNCTION_DEEP_DIVE.md`.)*

**Differences that playing the original showed, and what pack 26f of the sequel does:**
1. *Pause.* Original: `PAUSE!`, rows `RESTART X5` / `RETIRE` / `EXIT`, START or EXIT resumes. Sequel
   was `PAUSED` with `RESUME` / `RESTART` / `RETIRE` and 3 restarts; pack 26f: `PAUSE!` with
   `RESTART Xn` / `RETIRE` / `EXIT` (START or EXIT resumes, RETIRE returns to the title, RESTART
   opens the stage card again) and 5 restarts per new game (`CONTINUES_NEW 5`). *(29 Dec 2026:
   RESTART/RETIRE now ask `ARE YOU SURE? YES/NO` with NO first, and YES on RESTART spends a
   continue; see `MR_DOMINO_FUNCTION_DEEP_DIVE.md` §2.)*
2. *Day length.* Original: ~6000 frames (100 s) from READY to GAME OVER on stage 1. Sequel was 4800
   frames (80 s) at base drain; pack 26f: `STAM_MAX 6000`.
3. *HURRY UP.* Original flashes blue `HURRY UP` late in the day. Sequel had no warning; pack 26f
   flashes it when 1500 frames (25 s at base drain) are left (`HURRY_UP`).
4. *GAME OVER.* Original: `GAME OVER!!` then `CONTINUE? YES / NO` (YES picked first), and YES
   restarts the stage through the stage card. Sequel was `GAME OVER` + "PRESS START"; pack 26f:
   `GAME OVER!!`, `CONTINUE?`, `YES` / `NO` (LEFT / RIGHT picks, X or START confirms), YES spends
   one restart and opens the stage card, NO returns to the title.
5. *Controls.* The same in both: any face button lays while held, LEFT / RIGHT lane, UP / DOWN
   speed and score, START pause. The original's SELECT NUMBER picks the pips shown top-left (the
   sequel's 2 and 5), SELECT SPEED picks SLOW / FAST. The original's front end has no opening
   cinema; the sequel plays its opening on the first START.
6. *Tricks.* Original: the trick fires when the falling chain reaches the gadget on the floor; the
   screen shows the `GADGET!!` ring and a white flash, and the stock jumps up. The sequel marks a
   switch when a domino is laid within reach of it ("TRICK SET: name"), fires it when the chain
   arrives, plays a 160-frame cutscene and refunds the switch's own number of dominoes. Still
   unproven: whether the original needs the domino laid on that tile or only the falling chain over
   it.
7. *Stage 1.* The original's stage 1 is Phat Tony's Casino (5 tricks, 88 dominoes); the sequel's is
   Quick Mart (5 of 7 tricks required, 90 dominoes). The stage names and layouts are the sequel's own.

### 4.7 How the domino line is really placed (measured on the original disc, pcsx_rearmed, 27 Dec 2026)

This corrects the "a domino laid on the switch tile is armed" wording in §4.2: on the original stage 1
the dominoes are never laid on the track or on the trick pads. They stand on the floor cells just
**outside** the walker's lane.

- **Floor grid.** The stage floor is a grid of 100-unit cells; centres are x = -1450, -1350, -1250,
  -1150 ... and z ends in 50. The placed dominoes are a list of cells in RAM at 0x800aecb8 (40-byte
  records: x s16 at +0x20, z u16 at +0x24; the list ends at the first zero word) and each record is one
  cell centre. The record stays in the list after the row falls.
- **One domino per cell beside the lane.** A face button held lays one domino every 8 frames and the
  domino goes into the cell one column to the side of the lane the walker is on, quantised to the grid:
  - default path on the red-dice rug (lane x about -1300): row at **x = -1150**, e.g. a lay of
    10010-10140 gives 13 dominoes at (-1150, 250..1450); 10010-10300 gives 19 and then turns
    (-1050,1650), (-950,1750), (-850,1850).
  - LEFT held at the start junction (9700-10300): the lane swings left and the row is laid at
    **x = -1450** (the rug's left column, where the red dice stack stands): 10140-10280 gives
    (-1450, 350..1550) then (-1350,1650); 9980-10300 gives 22 cells (-1450, -250..1550) then
    (-1350,1650), (-1250,1750), (-1150,1850). Rows ending exactly at (-1450,1150) or (-1450,1250) come
    from windows such as A 10140-10250, 10160-10258, 10200-10256 and 10200-10258.
- **Track layout on the rug (map 2).** Switch pad 1 (the red switch tile) is at (-1350,750), i.e. on
  the track between the lane (x -1300) and the left rail. The blue acceleration tiles are at
  (-1450,950) and (-1150,950), the orange deceleration tiles at (-1350,1250) and (-1250,1250), the
  hint ring near the rug's top edge. The red dice stack (the trick's prop) stands at (-1450,1250), in
  the left rail column. The TAS video shows the trick: the row's last falling domino tips the stack,
  the stack falls right across the wavy tiles onto a standing green row beyond the rug's top-right
  corner, 200 points pop and trick 1 fires.
- **Still open.** On lap 2 the walker passing the rug lane (x about -1300) knocks the rail row down
  (stock returns to 88) for every row tried at x = -1450 - ends 1150, 1250, 1350, 1550 - yet switch
  work 0x800d2d10 stays 0 and the stack stays standing. Short rows (ending at or before z 1250) leave
  the walker free to run on over the rug top; longer rows put him back near the rug's top edge. The
  exact moment switch 1 fires (a falling domino lying on the pad cell (-1350,750), the row reaching
  the stack, or the stack reaching the wavy tile) is not reproduced yet, so stage 1 is not cleared.

**TAS inputs and longplay compared (27 Dec 2026).** The TASVideos 5731S movie input log (`Input Log.txt`, 41250 frames, one line a frame at 59.4 fps) shows how a full stage-1 clear is played:
- Stage 1 starts at movie frame 2435 (CROSS); the player holds UP from frame 3501 (58.9 s) and holds a face button almost without a break from frame 3751 to 4501 (63.1-75.8 s): one long row laid all round the loop, stock 88 down to about 10. Inside the lay stretch there are only short LEFT / RIGHT taps (steering round the course) and a few Cross releases.
- From frame 4690 (78.9 s) to 6444 (108.5 s) NO button is pressed at all: the walker runs the second lap by himself, bumps the row and the whole chain plays (80-107 s); the inputs that resume at 6444 are the menus after the clear (Circle / Cross / START then RIGHT presses on the next select screens). So the whole clear is one lap of laying and one bump.
- TAS video around the bump: the row's first domino is the single white domino at the rug's near-left corner cell (-1450,750); at 81.0-81.2 s the walker reaches it, it falls to +x onto the red switch pad (-1350,750), the camera moves to the red dice stack at the rug's far-left corner, and at 82.0-82.2 s the stack tips right across the wavy deceleration tiles onto the green row beyond the rug's top-right corner; "200" pops at 82.6 s and the chain carries on round the course.
- Longplay (PSX Longplay 232, 110-185 s for stage 1): the same shape. READY at 110 s; the player holds a face button 112-140 s (stock 88 to 10, the row on the chessboard, the rug and the next rooms); at 144-146 s the walker is at the rug's near-left corner with one white domino standing beside him and the dice stack at the far-left corner and a green row at the top-right corner; 148 s: the dice have fallen across the wavy tile, the green row falls, "200" pops; then the chain moves on through the green board room, the pool table ("240x2", "300x3") and CLEAR STAGE!! at 180 s (SCORE 7047 + 9500, DOMINOES LEFT BEHIND 0, then 16547 "YOU ARE THE BEST IN THE EUROPEAN UNION").
- Harness check of the single-domino case (same rail, same cell): a run with LEFT 9700-10300 and A 10200-10208 lays ONE domino at (-1450,750); the walker on lap 2 stops at (-1309,1050), moves to (-1300,1199) and waits; the domino's rotation words at 0xaecb8+8 go from (3895,-1261) to (-4096,0), i.e. it falls to -x (away from the lane), getting the stock back to 88; switch work stays 0 and the stack never falls. So the lap-2 bump direction in the harness is the opposite of the TAS (+x onto the pad).

**Single-domino bump tests on both rails and the switch code (27 Dec 2026).** With one domino on the left rail at (-1450,750) (LEFT 9700-10300, A 10200-10208, lap-2 LEFT hold 12050-12600) the lap-2 bump turns its rotation words at 0xaecb8+8 from (3895,-1261) to (-4096,0): the fall is in -x, away from the lane. With one domino on the default rail at (-1150,650) or (-1150,550) (A 10060-10062 / 10050-10052, no lap-2 LEFT) the walker stops at (-1300,1099 / 999) just past it and the rotation goes from (4096,0) to (0,-4096): a different axis, along the rail. So the bump direction follows the rail side; neither single-domino case fired a switch.
Switch code addresses (RAM dump, capstone): the handler table at 0x800c2034 holds five stubs at 0x800c2898 + 8i ("j 0x800c28d4; addiu s1,zero,K", K = 100, 120, 150, 200, 250). Overlay init at 0x800c2c90 calls EXE 0x80017424(0x800d2d10 work table, 0x800cba50, 0x800cba78, 5), which stores 0x800b8478 = 0x800cba50, 0x800b847c = 0x800cba78, 0x800b7e90 = 0x800d2d10 and 0x800b7e88 = 5. The tile-number list at 0x800cba78 starts 20, 32, 36 (the switch tile numbers 9, 20, 24, 32, 36 seen earlier). Per-frame readers of the switch work table: 0x800c4bc4, 0x800c4c58, 0x800c4dd4 (pad pointer / work entry) and 0x800c8c0c (pad x at 0x800d3950).

**Chain-fall poses and a shifted TAS replay (27 Dec 2026).** Domino records at 0xaecb8 (10 words): rotation words at +8..+0x10. Standing: (4096,0 | 0,0 | -4096,0). A chain-fallen domino: (1056,-3956 | 0,-3956 | -1056,0) (a 75 degree lean about the Z axis). The LAST domino of a row goes to (0,-4096 | 0,-4096 | 0,0) (90 degrees, flat). The same on both rails (row (-1450, 350..750) and row (-1150, 250..750)); the x/z cell of a record never changes during the fall. A single bumped domino at (-1450,750) ends at (-4096,0 | -4096,0 | 0,0), a different pose from a row's last domino.
Replaying the TASVideos input log in our emulator with a frame shift of +6100 reproduces the TAS's first rug domino: A window around our 10200-10300 lays (-1450,750) first, then (-1350,850), (-1250,950), (-1250,1050..1450), (-1150,1550), (-1050,1650), (-850,1850). Shifts of +6175 and +6200 put the row on the default rail (-1150) instead, so the row is very sensitive to the shift (the steering taps must land on the same junctions). A full shifted replay still drifts at the bottom-left obstacle: the walker is reset at about our frame 11600 (stock 88, score 0) because the TAS's RIGHT dodge is timed to position, not time.

**Tile notes from the videos (TAS + PSX Longplay 232), 27 Dec 2026.**

- Table/board tiles. Three kinds are seen on the rug, the chessboard, the roulette table and the pool table. (1) Blue chevron tile: the speed-up tile (the walker runs faster across it). (2) Orange zig-zag tile: the slow-down tile. (3) Green ring tile with a round button: the switch pad (the tile a gadget finish clears).
- Rug trick (TAS 81.2-82.6 s; longplay 148 s). The walker rides the wood strip at the rug's left edge. In the TAS frame 80.6 the walker is on the wood below the rug's near-left corner with the white domino pillar at (-1450,750) just ahead of him. He bumps the pillar; it falls. The walker then goes on up the left lane, the red dice stack at the rug's far-left corner (-1450,1250) topples to the right, the dice roll across the wavy tiles (-1350,1250)/(-1250,1250) and the nearby green domino line, and the pop "200" shows (score 32 -> 300 in the longplay frame). The rug's wavy tiles slow the dice; the dice end on the wood beyond the rug's far edge.
- Roulette table (longplay 152 s). The green domino row on the table falls one after another across the numbered table tiles; the score pop is "343". A red number tile sits inside the green board.
- Pool table (longplay 158 s). The room floor is green felt. The domino row stands at the table's near edge; the pool table has a black pocket (reset marker) at its corner, and pool balls (purple, white) roll when hit. The score is 855.
- Reset marker. Our harness: the walker at the bottom-left diagonal obstacle cell (-655,-2696) is reset: stock 88 (full), score 0, the domino records stay. The pool-table pocket is the same kind of hole marker.
- HUD. Top-left: a row of five domino icons (the stage's five gadgets); an icon lights (green) when its gadget finishes, and a big gem shows above the row. Below the icons, at the far left: a vertical gauge with a gem at the bottom (the health/timer gauge). Top-right: the score "NNNN points". Bottom-right: a dice icon and the stock number (10 at the start).
- Left lane vs default lane bump rule (from our runs, unverified in the TAS). A domino on the left rail (-1450) is bumped only while the walker rides the left lane (LEFT held as he reaches the rug). In the shifted TAS replay (TG1) the walker passed the rug on the default lane (x = -1288) with 11 left-rail dominoes standing and bumped none of them; the same row is bumped at (-1300, 700) when LEFT is held (Z2 run).
- TAS-modified replay. TAS log + shift 6100 + RIGHT 11340-11440 + UP 11200-11700 gets the walker past the bottom-left obstacle on lap 1 (no reset). The same run with RIGHT 11380-11480 is slower and reaches the roulette table on lap 2 with all 11 dominoes still standing.

**Gadget check 0x8001d990, decoded with mnemonics (27 Dec 2026).**
- `idx = lh 0x800a4be0`; `cell = byte[0x800a57b7 + idx]`. The table reads 255,0,1,2,3,4,5,6,7,8,9,255... so for idx 1..10 the cell is idx-1; idx 0 means no cell. Our RAM: idx = 0 in normal play, idx = 10 once (TH frame 12400).
- `w = lw [0x800b2edc + cell*8]` (the shared cell record array, 8 bytes per cell, 12 cells used: low word and a high word, e.g. 0x00181021).
- `level = w >> 10`; `row = (w >> 3) & 7`; `col = w & 7`; `threshold = byte[0x8006ec38 + 5*row + col]` (thresh table = 8 rows of 5 bytes: row 0 = 90,68,68,125,120; row 1 = 75,68,68,90,90; ...).
- If `level < threshold`: nothing. If `level >= threshold` and `0x800a4be8 > 0`: sound 0x80044560(a0=0x21,a1=0x73,a2=0x73) once, then call 0x8001dbc8(p-1, threshold-level) = START gadget with n = threshold - level. If p <= 0: call 0x8001dc98(p-1) = FINISH.
- Measured levels (low word >> 10) in the shift-6100 TAS replay at frame 12400: cells 0..5 = 75 (low 0x12c08), cell 6 = 57 (0xe408), cell 7 = 27 (0x6c08), cell 8 = 0 (low 8); at 12500 all = 0 (low 8); in early play all 0. At 12400 idx = 10 gives cell 9 (level 0, threshold 90) so the check does not fire.
- Gadget work after a start (TH 12400): 0x800b83cc+0..2 = 0x1000 each, 0x800b7e94+0..4 = 16, busy 0x800b7e8c = 0.

**What this means for the sequel rules.** The built sequel places dominoes ON the track at the
walker's lateral position on a spline (`place_domino`, `track_pos(ps, plat)`) and arms a switch when
one is laid within PICK_ALONG 70 / PICK_SIDE 130 of it. That is not the original's model. The
original model is: a 100-unit cell grid, the walker on a lane of cells, the lay button filling the
cell one column beside the lane, the trick pads and props standing in track cells, and the falling
row sweeping those cells. The sequel rework must start from that cell-grid model.

---

## 5. Save data and rankings (decoded from the ROM)

#### 4.7 addendum 2 - the trigger seen in play (RAM dumps, TAS replay, frames 12320-12500)

Dumps D12320.ram .. D12500.ram in /tmp/work (2 MB RAM base 0x80000000). Level = w >> 10 of the word at 0x800b2edc + cell*8; threshold = byte[0x8006ec38 + 5*((w>>3)&7) + (w&7)].

| frame | cnt 4be0 | cur 4be4 | p 4be8 | levels of cells 0..7 | walker x,z |
|---|---|---|---|---|---|
| 12320 | 13 | 3 | 0 | 75,75,57,27,0,... | -1291,707 |
| 12340 | 13 | 6 | 0 | 75,75,75,75,75,39,9,0 | -1297,944 |
| 12360 | 13 | 8 | 0 | ...,57,0 | -1299,1123 |
| 12380 | 13 | 11 | 0 | 75 x 8 | -1283,1407 |
| 12400 | 13 | 12 | 0 | 75 x 8 | -1256,1500 |
| 12460 | 13 | 12 | 0 | 75 x 8 | -1168,1723 |
| 12480 | 0 | 12 | 0 | 0 x 8 | -1300,667 |

- In play the cell of the current cursor climbs to its threshold 75 and stops there; the cursor steps 3 -> 6 -> 8 -> 11 -> 12 while the walker walks along the row. cnt - 1 = 12 here.
- The second half of the gadget update (0x8001d7b4-0x8001d830): when 0x8007138c == 1 (cell check returns > 0), a sound plays and `cur` (0x800a4be4) += 1.
- 0x8001d9e0-0x8001da88 decides at `cur == cnt-1`: `level < threshold` -> keep waiting; `level >= threshold` and `p > 0` -> START 0x8001dbc8(p-1, threshold-level); `level >= threshold` and `p <= 0` -> FINISH 0x8001dc98(p-1). FINISH is what happened at frame 12480 (cnt and all levels went to 0).
- p (0x800a4be8) is written in one place only: 0x8001ea04 `sw v0, -8(s2)` (s2 = 0x800a4bf0), v0 = 0x80016308(a0,a1,a2) = (map word >> 8) & 0xf, the gadget id of the map tile the chain head is on. It is zeroed at 0x80015ef8 and 0x8001d654 (cell list init).
- Every dump so far (1071 files) has p = 0, so no run has yet had the chain end on a tile with a gadget id. The START branch has therefore not been seen live yet; the level -> threshold -> FINISH branch has.

#### 4.7 addendum - the gadget start path (ROM disassembly, 0x8001d8d0-0x8001d9c8)

- `cnt = lh 0x800a4be0`, `cur = lh 0x800a4be4`.
- If `cur != cnt-1`: call cell(cur, 0). Result > 0 sets 0x8007138c = 1.
- If `cur == cnt-1`: the cell level of the current gadget rises every frame.
  - 0x800b3688 <= 0: call cell(cur, 0), go to the threshold check.
  - 0x800b368a == 0: call cell(cur, 0), store result in 0x800b368a, go to the threshold check.
  - else: call cell(cur, 1) (level += table step), 0x800b368c += 12, 0x800b2e90 = 0x168 - 0x800b368c (a timer from 360, 30 frames), then the threshold check.
- Threshold check at 0x8001d990: `level >= threshold` (and 0x800a4be8 > 0) -> sound + START 0x8001dbc8; `p <= 0` -> FINISH 0x8001dc98.
- So the only way to the START is: cursor at the last gadget of the row -> level climbs by the table step each frame while the timer runs -> level reaches the threshold -> gadget starts. Code path proven from the ROM; not yet seen live in a harness run (no run so far had the walker hit a real pad).


#### 4.7 addendum 3 - dodge windows and RUNF0/SHIFT sweeps (28 Dec 2026)

Further harness runs on stage 1 (research rig `/tmp/origbot/fe`, logs in `/tmp/origbot/tF`, `/tmp/origbot/sw_*`, `/tmp/origbot/sh_*`). None of these changed the engine or the disc.

- **Right-side reset tile (2061,646), tile kind 14.** It is reached at about emu frame 9000, so LEFT must be held *before* 9000 to pass it. Holding LEFT 8800-9200 clears it (walker reaches z -2746 with no position jump); the documented 9700-10300 window is too late and the walker resets at 9000-9100. With LEFT 8800-9200 the walker then reaches the bottom-left obstacle and turns up the left side.
- **tF dodge run (LEFT 9800-10151 + RIGHT 11800-12301 + LEFT 14000-14501, UP throughout).** Position jumps (resets) still occurred at emu 9829, 11673 and 12749, so those windows did not fully dodge both reset tiles. The diagonal reset at (-655,-2696) needs RIGHT 11540-11640 (documented) applied before the walker arrives; the tF windows missed it.
- **RUNF0 sweep (2200-4000, step 50/100, run length 10500).** No run laid a domino at (-1450,750). Laid rows started at x = -1150 / -1250 / -1350. The walker never reached the left lane during laying, because RUNF0 alignment does not reproduce the TAS steering taps at the junctions.
- **SHIFT sweep (6000-6250, step 50, TASLOG driven, no menu script).** All runs laid the same 39-domino row starting at (-1350,1150) on the default lane; none reached (-1450,750).
- **Conclusion.** The left-lane bump of the rug row (TAS: white domino at (-1450,750) falls +x onto the pad (-1350,750)) is still not reproduced in the harness; stage 1 is not cleared in the harness. The blocker is reproducing the left-lane steering through the stage opening, not a missing RAM address.

#### 4.7 addendum 4 - player control vs. overlay load (28 Dec 2026)

Further runs (`/tmp/origbot/rugrow`, `/tmp/origbot/att0`, `/tmp/origbot/dseries`, `/tmp/origbot/att_inj`, `/tmp/origbot/ms_*`).

- **Left-lane lay reproduced.** Menu-script run with LEFT 8000-8100 + UP 7925-12000 + lay 8400-8700 lays 40 dominoes starting at (-1450,-250) and includes a domino at (-1450,750) at frame 8493. So the left-lane steering tap (LEFT 8000-8100) is sufficient to put a domino on the rug's pad cell.
- **Gadget init needs the overlay.** In menu-script runs (real player entry) cnt (0xa4be0) stays 0 and the switch work table (0xd2d10) reads as uninitialised, so no trick can fire and there is no CLEAR. The stage overlay (STAGE01.BIN) is not loaded on this path. In attract-mode runs the overlay loads and cnt reaches 3-30, p becomes a gadget id (3, 4) and sw0 fires (1650).
- **Attract mode fires 2 tricks, not 5.** Attract-mode runs (no keys or injected keys) fire gadget ids 3 and 4 (p transitions 0->3->4->3->4) with sw0=1650 in two ranges. The attract AI's row starts at (850,-2750) and lays the rug left column from z=1150, skipping z=750, so the rug trick (gadget 1) never fires and the stage is not cleared. Injected keys on the attract path (LEFT at 8000-8100 or 9000-9100) do not shift the AI's row to include (-1450,750).
- **Conclusion.** Capturing trick 1 firing and CLEAR STAGE!! needs a player-controlled run with the overlay loaded. The menu-script path lacks the overlay; the attract path lacks player control over the rug row. Bridging the two (overlay load + player steering) is the remaining blocker; it likely requires a save-state or a mid-run input switch, which the current harness (fe.c) does not support.

#### 4.7 addendum 5 - single-button sweep and RUNSTART attempts (28 Dec 2026)

Further harness runs (`/tmp/origbot/swb_*`, `/tmp/origbot/runstarttest`, `/tmp/origbot/startlong`, `/tmp/origbot/att_early`). None changed the engine or the disc.

- **Single-button sweep.** Injected one button (START, A, B, X, Y, SELECT) for 3 frames at 9269, 9300, 9400, 9500, 9600, 9700 and 9800 during attract play. At 9300-9700 (walker on the rug, cnt 3-30) every button aborts the run to mode 0 (game-over/title state) at 9900; the overlay state (cnt 3 or 30) is retained but the walker freezes and no player control is gained. At 9800 (walker past the rug, cnt 30) the button is ignored and attract keeps running (mode 14). No button or timing produced mode 1 with cnt > 0.
- **RUNSTART=9300.** Attract plays to 9300 (overlay loads, cnt 3), then switches to TAS input. The lap reset at 9900 clears cnt to 0 before the TAS steering matters; the run ends at mode 1, cnt 0. No overlay retained.
- **Earlier harness.** The /tmp/work D*.ram result (mode 1, cnt 13, levels 75, cur 3->12, FINISH branch at 12460) was produced by an earlier harness whose timestamp (15:11 on 27 Dec) predates fe.c (21:37 on 27 Dec). That harness is not available, so the bridge cannot be reproduced in fe.c.
- **Conclusion.** The attract->player bridge with the overlay loaded is not reproducible in the current fe.c harness. Capturing trick 1 firing and CLEAR STAGE!! remains blocked pending save-state support (retro_serialize) in fe.c or recovery of the earlier harness.


### 5.1 Card side

- Product/file name string in the EXE: **`bu00:BASLUS-00804DOM`** (`0x80010DA4`); both ports
  (`bu00:*`, `bu10:*`) are probed. One 8 KB block, one save per card.
- UI strings in the EXE and in the front-end overlay (`STAGE13.BIN`): `MEMORY`, `CARD`,
  `CARD 1`, `CARD 2`, `SAVE`, `LOAD`, `OVER WRITE`, `FORMAT`, `YES`, `NO`, `OK`,
  `ARE YOU SURE`, `NOW SAVING`, `NOW FORMATTING`, `SAVE ERROR`, `FORMAT ERROR`,
  `NO MEMORY CARD EXISTS`, `NO DATA EXISTS IN THE MEMORY CARD`, `DATA EXISTS ON MEMORY CARD`,
  `NO EMPTY BLOCK IN THE MEMORY CARD`, `UNFORMATTED MEMORY CARD`, `IN MEMORY CARD SLOT%d`.
- Save path: OPTION → MEMORY CARD → SAVE / LOAD / OVERWRITE / FORMAT. Load then CONTINUE on the menu.
  Only the stage in progress and the high-score/ranking data are written, so you cannot bank a
  cleared stage directly from the clear screen.

### 5.2 RAM layout and routines

- Card block buffer: **`0x800B0CC0`** (8 KB). Checksum = sum of `0x1FFC` bytes (u32 words) stored at
  **`0x800B2CBC`**; `0x80030D4C` verifies it, then copies the 2200-byte payload from card to
  **`0x800B3748`** and unpacks fields.
- Save builder: `0x800307EC` (writes the payload fields, copies default ranking tables into it, then)
  `0x80030D14` computes the checksum and `0x80030D48` stores it.
- Load unpacks: `0x3748`→stage (`0x800B2D98`), `0x3749`→character (`0x800B36B6`), `0x374C`→speed mode
  (`0x800A5248`), `0x374D`→BGM volume (`0x800B6BBC`, via `0x800469B0`), `0x374E`→SE volume
  (`0x800B45A8`, via `0x80044534`), `0x3750/52/54/56/58`→five 16-bit config fields
  (`0x800A5DDE/E0/DA/DC/D8`).

Payload at `0x800B3748` (2200 bytes = `0x898`):

| Offset | Size | Default | Meaning |
|---|---|---|---|
| `+0x00` | 1 | 0 | stage index (0 = new game → stage 1) |
| `+0x01` | 1 | 1 | character (0–4) |
| `+0x02` | 1 | 2 | saved with 2, not unpacked by load (unknown) |
| `+0x03` | 1 | 5 | saved with 5, not unpacked (unknown) |
| `+0x04` | 1 | 1 | speed mode (SLOW/FAST) |
| `+0x05` | 1 | 0xFF | BGM volume |
| `+0x06` | 1 | 0xFF | SE volume |
| `+0x08` | 2×5 | 0x1000, 0x4000, 0x2000, 0x8000, 0x00F0 | five 16-bit config fields restored to `0x800A5DD8..E0` (a button-assign set: the four face-button bits and the D-pad mask fit these values) |
| `+0x14` | 6 | 0 | **best rank per stage** (stage 0–5), compared in the ranking routine (`0x800B375B+stage`) |
| `+0x1A` | 2 | — | padding/unknown |
| `+0x1C` | 5 | 0 | **character unlock flags**; `0x800B3764` is the byte the GameShark "Bruce Unlocked" code writes |
| `+0x24` | rest | copied tables | 6 stages × 10 high-score entries: score (u32), 11-byte colour/flag set, 10 pattern bytes, 6-color bytes — copied from the default tables below; the player's own entry is merged in |

Default ranking tables in the EXE (the rival list each stage starts with):

- **Scores**: 60 u32 at **`0x80072598`** (10 per stage, descending). Per stage:
  1. 5000, 4200, 3600, 3000, 2600, 2200, 1800, 1600, 1400, 1200
  2. 8000, 7200, 6400, 5600, 4800, 4000, 3200, 2800, 2500, 2200
  3. 6000, 5500, 5000, 4500, 4000, 3500, 3000, 2800, 2600, 2400
  4. 7000, 6400, 5800, 5200, 4800, 4200, 3600, 3000, 2500, 2000
  5. 18000, 16000, 14000, 12000, 10000, 8000, 7000, 6000, 5000, 4000
  6. 7000, 6400, 5600, 4800, 4000, 3400, 2800, 2200, 1500, 1200
- **Colour/flag sets**: `0x80072688`, 110 bytes per stage (10 entries × 11 bytes; values 0–5 plus
  0xFF filler).
- **Pattern bytes**: `0x8007291C`, 100 bytes per stage (10 entries × 10 bytes of 0/1 — the little
  domino rack picture shown for each entry, since a review notes the ranking shows the chain and its
  colours).
- **Colour bytes**: `0x80072B74`, 60 bytes per stage (10 entries × 6 bytes, values 0–0x2C).
- The rival *names* seen on the original's ranking screen (stage 1: DOMINO, CHESS, DICE, PAGE1,
  POKER, B. JACK) are not plain ASCII in the EXE or overlay files; they are drawn from the
  front-end texture sheets or another encoded table. Only the stage-1 six names were read from
  emulator screens; the other stages' names are still unknown.
- Ranking screen layout: `STAGE n RANKING`, 3 rows visible scrolled by UP/DOWN, rank position, name,
  score with `PTS`, and a domino-chain colour strip per entry; `YOU` is inserted with the player's
  best score.

### 5.3 Cheat/debug addresses (GameShark, US)

`800B6BAC` byte = continues (set 5 → infinite); `800B2D98` halfword = stage; `800B2D54` halfword =
"time" (0x0A50 = 2640); `8008CEE0` 32-bit = score (max code writes 99,999,999); `8008CC04`
halfword = health/stamina (21) with `800B76B6` = 0x7BDE; `800B3764` byte = Bruce unlocked;
`800B76FC` halfword = debug flag (Select+Left/Right per TCRF; code `D00B76FC 1100 / 3006EA9A 0001 /
D00B76FC 4100 / 3006EA9A 0000`).

Independent confirmation from DominoRecomp: the stage-advance routine at
`0x800130DC..0x80013118` reads the stage counter and either stores 1 (new game path) or
current+1; the save-load routine at `0x80030D4C` reads the stage byte from the payload. The
recomp notes' "0x800BCC0" is a typo for our **`0x800B0CC0`** (capstone shows `lui 0x800b` +
`addiu 0xcc0`).

---

## 6. Front end, menus and flow

From the manual, the disc strings, and the original booted in pcsx_rearmed (earlier session):

- **Boot**: Acclaim and Artdink logos; memory-card notice; beige `NO ONE CAN STOP Mr. DOMINO!` /
  `NOW LOADING!` card with a wavy line; the **OPENING** movie (about 44 s, XA stereo): rings of
  light, white flash, Dom rising out of mist, hills at dusk, the heroes; then the front end.
- **Menu**: logo, `START` (red), `CONTINUE` when a save is loaded, `RESTART Xn` (dim and skipped
  while n = 0; grows with GAME OVER retries), `OPTION` (blue); diamonds on both sides of the cursor.
- **OPTION**: `SCORE RANKING` (green), `SOUND MIXING` (yellow; BGM + SE; the current build adds a
  VOICE bar, which is not confirmed by the manual), `BUTTON ASSIGN` (orange; remaps functions,
  SETTING / DEFAULT), `MEMORY CARD` (red; SAVE / LOAD / OVERWRITE / FORMAT), `OPENING`, `EXIT`.
  Manual text names MEMORY CARD, SCORE RANKING, SOUND MIXING, BUTTON ASSIGN and EXIT; OPENING is
  player-attested.
- **SELECT CHARACTER** (5 slots; locked ones unavailable), **SELECT NUMBER** (top/bottom pips,
  DOWN changes the lower half), **SELECT SPEED** (SLOW/FAST), stage card, countdown with `READY` /
  `GO` / `HURRY UP` (`0x80010DBC..`), run.
- **Results**: placing, tricks, dominoes left behind, numbers left, score, rank (`RANK IN` for a new
  entry, `NAME ENTRY` with symbol/character choices).
- **Endings**: one per character (END1–END5 on the disc; about 25–27 s each). **STAFF** roll
  (JP: live-action photo montage of Domino merchandise in a city; US/EU: plain credit crawl),
  `ADLOGO` (9 s). All five endings are the rooftop finale of stage 6 followed by the character's
  own tag.
- **Movies on the disc**: `ADLOGO.STR`, `OPENING.STR`, `END1..END5.STR`, `STAFF.STR` (paths
  `\STR\...;1` in the EXE), plus the XA music streams `STAGE.STR` and `COMMON.STR`.

---

## 7. Disc inventory (US `SLUS_008.04`)

Root: `SYSTEM.CNF`, `SLUS_008.04` (612,352 B), folders `CHARA`, `STAGE01`–`STAGE06`, `STAGE13`,
`STAGE14`, `STR`. Total content ≈ 181 MB STR + ≈ 12 MB stage data.

| Folder | Files | Notes |
|---|---|---|
| STAGE01 | C01.TMD (185,228), O01.TMD (128,484), B0100–0102.TH4 (3×65,536), B0109.TH4 (57,344), PALET01.BIN (45,056), STAGE01.BIN (85,840), STAGE01.DAT (42,048), STAGE01.SET (8,149), STAGE01.VH (34,336), STAGE01.VB (482,832) | 40 floor + 91 prop objects |
| STAGE02 | C02 220,344; O02 118,688; B0200–0204 (5×65,536); B0209 57,344; PALET02 45,056; STAGE02.BIN 120,328; .DAT 42,048; .SET 8,652; .VH 43,552; .VB 491,376 | 57 floor + 96 props |
| STAGE03 | C03 203,772; O03 262,104; B0300–0304 (5×65,536); B0309 57,344; STAGE03.BIN 203,360; .SET 10,529; .VH 50,208; .VB 474,176 | 30 floor + 296 props |
| STAGE04 | C04 388,036; O04 201,920; B0400–0404 + B0409; STAGE04.BIN 159,962; .SET 8,098; .VH 48,160; .VB 496,976 | 54 floor + 165 props |
| STAGE05 | C05 106,020; O05 230,912; B0500–0504 + B0509; STAGE05.BIN 169,125; .SET 11,587; .VH 44,576; .VB 489,920 | 60 floor + 177 props |
| STAGE06 | C06 303,060; O06 223,508; B0600–0603 (4×65,536); B0609; STAGE06.BIN 184,460; .SET 11,150; .VH 50,208; .VB 501,392 | 86 floor + 159 props |
| STAGE13 | C13.TMD 94,040 (5 character meshes + chunks), B1300/B1301.TH4, B1305/B1306.TH4, B1306.TV4 57,100, C01/C02.TIM, MEM001–003.TIM 77,344 each (card icons), LEGEAL.TIM 38,464, ACCLAIM.TIM 77,344, STAGE13.BIN 129,200 (front-end overlay), .SET 5,890, .VH 11,296, .VB 448,176 | character/front-end assets |
| STAGE14 | STAGE14.BIN 71,717 | title/attract overlay (`PRESS ANY BUTTON`, gadget strings) |
| CHARA | DOMINO01–05.DMN (38,884 / 53,448 / 40,932 / 32,484 / 58,204) | one animation file per character |
| STR | ADLOGO 2,768,896; COMMON 38,715,392; END1–5 8,404,992 / 8,323,072 / 7,782,400 / 8,323,072 / 8,323,072; OPENING 13,680,640; STAFF 55,293,952; STAGE 37,666,816 | movies + XA music |

### 7.1 Formats and code findings

- **Overlays** (`STAGEnn.BIN`, `STAGE13.BIN`, `STAGE14.BIN`) load at **`0x800C0000`** (the main EXE
  calls overlay code at `0x800Cxxxx`; the first words are a string/pointer header, e.g. STAGE01.BIN
  starts `05 00 00 00`, the gadget error string, then pointers `0x800C2898…`). Each stage overlay
  carries its own gadget and obstacle code: strings like `Error:In InitializeGadget gadget_no[%d]`,
  `Clut Change Failed!!` (stage 1), `Error:InitializeS3Mat No Support Mat[%d]` and `Error:DoorProc!!`
  (stage 3), `Error:Add Gadget Point gadget_no[%d]` (stage 4), `Jama NotSupport` /
  `Error:SetJamaAction1 Dir[%d]` (obstacles) in all of them. `STAGE13.BIN` holds the front-end
  strings (`RESTART`, `START`, `OPTION`, `SELECT CHARACTER`, `SELECT NUMBER`, `SLOW`, `FAST`,
  `SELECT SPEED`, memory-card messages, `SCORE RANKING`, `SOUND MIXING`, `BUTTON ASSIGN`,
  `MEMORY CARD`, `STAGE1..6`, `RANKING`, `BGM`, `SETTING`, `DEFAULT`, `SAVE`, `LOAD`);
  `STAGE14.BIN` holds the title screen (`PRESS ANY BUTTON`).
- **Running the real thing** (DominoRecomp): the game streams stage overlays from disc as code and
  all six stages have separate overlays; the recomp project covers them with 437 native shards.
- **`STAGEnn.DAT`** (42,048 B each): starts with 16-bit colour data (white `0x7FFF` then a 5-bit
  grey/colour ramp) — a runtime palette/CLUT bank used by the stage overlay's "Clut Change" code —
  followed by further stage tables. Not decoded yet. This is the missing piece for the half-finished
  runtime palettes (`PALETnn.BIN` covers only the static area).
- **TMD**: `Cnn.TMD` floor tiles, `Onn.TMD` props; standard PSX TMD (magic `0x41`). Object counts
  in §2.
- **TH4**: 64 KB = 512×256 4-bit pages (57,344 = 512×224 for the `..09` page).
- **`PALETnn.BIN`** 45,056 B = 704×32 CLUT area at VRAM (64,480); palettes past x=512 are set at
  run time.
- **SET/VAB**: each stage's `STAGEnn.SET` is a pQES bank (141–185 pQES markers: short jingles and
  the SE sequences; 27 distinct SE sequences were mapped in `src/se.h` from STAGE04's SET, songs
  1..39 matching STAGE01/STAGE13); `STAGEnn.VH/.VB` is the instrument/sample bank (≈ 480–500 KB of
  VB). Music itself is on the XA streams `STAGE.STR` / `COMMON.STR` (US build), 1–2 minutes each;
  the Zophar PSF set names COMMON streams of 1:04, 2:01 and 0:54 plus OPENING 0:44, END1 0:25,
  STAFF 2:59. The PC/disc has one CD audio track too.
- **DMN animation** (per-character vertex-morph clips):
  - Header: `u32 76`, then 16 descriptors `type<<24 | offset`; 8 clips (indices 0–7) plus 8 small
    auxiliary tables (8–15).
  - Clip data: 12-byte chunk header (type, 0, parameter), then frames. A frame is
    `u32 vertex_count` + `vertex_count` × 8-byte delta (`int16 dx,dy,dz,pad`); 90-vertex frames
    sit 732 bytes apart (724 bytes of frame + 8 bytes of metadata, 0 in the files seen). The
    morphing vertex count matches each character's mesh: 90 (Domino), 120 (Miss, D△M•?0), 98
    (Bruce), 88 (Pierre).
  - Chunk types 1, 3, 4, 5, 6, 7, 8, 9 occur; dense clips start at chunk offset 12 with a `u32` count equal to the character's own vertex count and stride `12 + nv*8` (last frame has no 8-byte trailer) - `dmn.py` reads all five characters this way since 2026-12-26; types 3/4/6 include partial/sparse clips (e.g. Domino's clip 3 starts 59 vertices,
    clip 6 starts 28 — sub-part or secondary-part morphs). Clips 8–15 are small keyframe/index
    tables. The remaining types 3 and 6 and the auxiliary tables are still unmapped.
- **Other**: `STAGE13.SET` (5,890 B, 113 pQES markers) is the front-end jingle/SE bank. There are
  leftover dev strings (`SCREEN_0.BMP`, `Saving : %s -->`, `Done`), plus debug strings and an
  assertion handler (`Assertion failed: file "%s", line %d`, `GAGE.c`).

---

## 8. Documented design intent (why the game works)

From the manual foreword, Artdink's site, reviews (GameSpot 6.9, IGN 7.8, EGM 7.5, Famitsu 25/40,
GameRankings 71%) and HG101:

- **You author a Rube Goldberg machine, then watch it fire.** The fun is the plan, the run and the
  pay-off (tricks are "benign catastrophes" — a boxing glove, a bomb, a groin punch, a
  schoolgirl's trick, tanks, a UFO).
- **Hybrid racing + puzzle.** Speed is both risk and score; memorising a course and routing a
  full combo is racing-line logic applied to a puzzle.
- **One ordinary place at giant scale.** Players are the size of a normal domino in an oversized
  room; each stage is a single location, not a world.
- **Score chase + unlock ladder.** Eight rank words per stage, ten rivals per stage to beat,
  three unlockable characters, per-stage best ranks saved, reset-tile score farming as the
  expert route.
- **Surreal, benign humour** and a lovable mascot; six short stages, about 20 minutes played clean.
- **Criticism to avoid in a sequel**: grid-mushy movement and camera pre-rotation; no stage select;
  no save immediately after a clear; finite continues in a score-attack game; stage 2's tight
  domino economy; switches hard to tell from scenery; no incentive for big chains beyond points;
  only six stages and no unlockable stages.

---

## 9. Scope for the sequel: what "No One Can Stop Mr. Domino 2" should be

The sequel should be the original game's **complete experience** — every rule, screen, sound,
save and reward the original has — with **new places at giant scale** as its content (plan §6).
The current build (`games_source/mr_domino_2_psx`) is an excellent remake-style base: real
characters, six real stage floors/props/textures, SE, original-style front end, loop/bump chain,
tricks with cutscenes, tiles, stamina, results. But it is still a **subset** of the original's
scope. Below is the full scope, as a gap list and a build order.

### 9.1 Feature checklist (original → current build → needed)

| Area | Original (evidence) | Current build | Needed for full scope |
|---|---|---|---|
| Core loop | Run, lane, speed, held-button lay, lap bump, gap leaves standing, trick switch, clear when required tricks fire | Yes (4 tricks per stage all required) | Required-trick counts per stage; hint-tile chain continuation; trick-domino refunds; gaps keep standing dominoes (verify) |
| Tricks per stage | 5, 7, 5, 5+extras, 8+extras, 3-part (6-1/6-2/6-3) | 4 each | Stage table per real stage with the real required counts; extra/optional switches for combo score |
| Hint tiles | Chain continues trick → hint → next switch; combos multiply | Missing | Add Hint tile kind and combo logic (paid by the original's design) |
| Obstacles | Unselected characters intrude ("jama"), hit = reel + lane shove, breaks the chain; tanks on stage 6 | Missing | Per-stage intruders with identity and behaviour, hit reaction, no death |
| Continues | Pool of restarts ("RESTART Xn"); saved; GAME OVER spends one; zero → back to start | `restarts` counter exists on menu but no pool/game-over spend | Real continue pool with save byte and menu row |
| Pause | RESTART / RETIRE / EXIT | START pause (RESUME / TITLE only) | Pause menu with RESTART, RETIRE, EXIT |
| Scoring | Speed score (+/−), Domino Power Gauge, chain length pays more, trick combo multiplier, clear bonus, standing-domino penalty, NUMBERS LEFT | Simplified (fixed chain points, 500×tricks, 2000−10×standing, generic placing) | Scoring model and results text to match the original's categories and feel |
| Ranks | 8 ranks TOWN…UNIVERSE; per-stage thresholds from ROM (`0x800734C4`); `YOU ARE THE BEST IN/ON THE …`; `RANK IN` | Fixed CORD placing only; no worded rank | Use the ROM thresholds table; show `YOU ARE THE BEST …`; per-stage best rank saved; placing from the 10-entry table |
| Characters | 5; only Mr./Miss at start; Bruce = beat game; Pierre = County all six; D△M•?0 = U.S. all six; glide/skip differences; distinct endings | 5 selectable, all unlocked; no speed differences; one ending card | Unlock flags (save `+0x1C` bytes), speed/breath traits, locked select screen, 5 endings |
| Pips (SELECT NUMBER) | Top/bottom 0–9, DOWN picks the half, LEFT/RIGHT changes it; cosmetic | Yes (drawn in 3D on the model's back; CDEF defaults) | Keep; defaults 2/5 (Mr.), 3/4 (Miss), 6/6, 1/1, 9/9, read from the original's SELECT NUMBER screen |
| Stage select/no | None; campaign is linear; one save per card | Linear six-stage flow | Keep linear campaign; no stage select (or add as a deliberate sequel extra) |
| Stage fidelity | Real tile layouts, real switch positions, real gadget behaviours, alternate routes, stage-specific mechanics (stage 2 panels/freezer, stage 3 faces/reactions, stage 4 side route, stage 6 multipart sewers→street→rooftop, tanks) | Real floor/prop models, **our** traced loops, 4 chosen gadget props, no real switch placement, no alt routes, stage 6 single rooftop ring | Decode/observe placements (STAGEnn.BIN + STAGEnn.DAT) or rebuild from emulator capture; add per-stage mechanics and multipart stage 6 |
| Front end | Logos → NOTAREAL (studio rule) → title/menu START/CONTINUE/RESTART Xn/OPTION → OPENING → select char/number/speed → card → READY/GO/HURRY UP | NOTAREAL splash, title, in-engine opening (910 f), menu START/RESTART/OPTION, select, results | Add CONTINUE, HURRY UP/countdown wording, OPENING in menu, attract/demo, real OPENING.STR or an improved in-engine one |
| OPTION | SCORE RANKING / SOUND MIXING (BGM+SE) / BUTTON ASSIGN (working remap) / MEMORY CARD (save/load/overwrite/format) / OPENING / EXIT | 4 rows; ranking stage 1 only with 6 hard-coded rivals; SOUND MIXING (SE live, BGM/VOICE stored); BUTTON ASSIGN is a HOW TO PLAY page; MEMORY CARD says no card | Full ranking screen (6 stages × 10 rivals from ROM tables + YOU, scroll, chain colours); real button remap stored in save; real memory card UI; opening toggle |
| Save | 1 block, `BASLUS-00804DOM`, 8 KB card buffer with checksum, 0x898-byte payload (stage, char, speed, volumes, config, per-stage best ranks, unlock flags, rankings); SAVE/LOAD/OVERWRITE/FORMAT from OPTION; CONTINUE on menu | None | Implement save/load/format/overwrite; decide whether to use the original format or a compatible one (see §9.3) |
| Audio | XA music streams (STAGE/COMMON), stage VAB banks, SET SE and jingles, XA opening/ending/staff audio, 1 CD audio track, JP ending theme | Original SE bank (27 sequences, 29 samples) on SPU; no music/voice | Music route decision (see §9.4); per-stage BGM + title + results + staff; voice if kept; SOUND MIXING must drive real BGM/SE/VOICE |
| Movies | OPENING (44 s), END1–5 (25–27 s each), STAFF (3 min), ADLOGO (9 s), all STR/MDEC | In-engine opening (910 frames), no endings/staff, no STR playback | STR playback path (MDEC) or better in-engine cinematics; endings per character; staff roll; sequel's own intro and final ending (plan §5, §8b) |
| Extras | Debug mode, no 2P, JP/US differences (brands, nosebleed gag, credits, rank names) | — | Optional; not required for the sequel's identity |
| Editor / no-code (studio rule) | — | Stage data hard-coded in `main.c` `STAGES[]`, `tracks.h`, `make_track.py` | The studio completion test: expose stages, tricks, tiles, scoring, character stats, music, text in the editor with live preview and persistence |

### 9.2 What the sequel adds beyond a faithful remake (plan §6)

- **Seven new stages**, each one ordinary place at giant scale, never reusing the original's six
  places: stage 1 slot **owner to pick** (the earlier high-roller idea is the first game's casino —
  rejected), Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station, and the final
  **Domino Factory** ("the mother domino"). Per stage: a closed loop about the original's length
  (Stage 1 is 15,776 units; our traced stages are 16,000–24,416), 5–8 required tricks plus extra
  switches, 2–3 shortcuts, 8–12 gadgets, 8 tiles, about the original's object budgets: C 30–86 floor
  objects, O 91–296 prop objects, 3–5 texture pages + one 224-row page, one palette area.
- **Sequel presentation**: new title with "2", new opening, new stage cards, new trick names and
  gadgets, a story hook (owner picks), final ending through all new stages, per-character ending
  tags, staff roll.
- **Characters**: keep the five originals exactly (mesh, faces, pips, animation); optional sixth
  character only if the owner wants one. Speed traits/endings as in the original.
- **Audio**: new music in the original's style through the original VAB instruments; SE already
  done; the opening/final-ending cues.
- **Deliberate quality-of-life improvements** (owner to confirm): stage select after a clear, save
  from the results screen, a retry option that does not eat continues, widescreen-free PSX-correct
  320×240 stays, fewer "gotcha" switches (clearer switch art).

### 9.3 Save format decision

Option A — **be compatible with the original US save block** (product name `BASLUS-00804DOM` would
clash with a real save on the same card, so use a distinct product name such as
`BASLUS-00804DOM2` or `BASLUS-DOMINO2` and the same structure). Pros: the original layout is now
fully mapped (§5.2), and a 1-block save on the RG DS Plus is proven. Cons: none for the sequel; the
card icon can reuse the original's MEM001–003.TIM style.
Option B — a new, simpler format for the sequel's larger ranking (7 stages) and unlock flags.
Recommended: **B with the same 1-block, checksum-at-end structure**, unless the owner wants
cross-compatibility.

### 9.4 Music route decision

**Correction (2026-12-25, sequel plan session):** an earlier note said `mkpsxiso` cannot embed
mode-2/XA streams. That is wrong. `mkpsxiso` 2.03 (the copy shipped with PSn00bSDK 0.24) supports
`<file type="mixed">` for CD-XA and STR files inside the data track, and `<track type="audio">`
for CD-DA tracks. PSn00bSDK also ships two working examples: `cdrom/cdxa` (XA audio playback with
`CdlSetmode` RT/SF/Speed, `CdlSetfilter`, `CdlReadS`) and `mdec/strvideo` (STR video + XA audio
using `psxpress.h`, MDEC DMA and per-sector demux). So the original's STAGE.STR/COMMON.STR music
(and the OPENING/END/STAFF movies) are technically playable in our ROM. Options, in order of
fidelity:

1. **XA on disc (`type="mixed"`)**: put `.XA` music files (or the original XA streams) in the
   image and play them with the cdxa recipe; volume through SOUND MIXING (SPU CD volume). Highest
   fidelity; encoding needs an XA encoder (e.g. `psxavenc`, build from source). Test in
   pcsx_rearmed and on the RG DS Plus.
2. **BGM from the original VAB + SEQ**: sequence the stage themes with the original's instruments
   (`make_se.py` already parses VAB/SET; `mid2seq`-style writer needed) and play them on SPU while
   keeping the SE bank. Fits in the EXE/disc data, fully under our control, but is a re-performance
   of the original music rather than the XA stream.
3. **CD-DA**: a `<track type="audio">` on the cue/bin. Only one continuous audio track is easy;
   per-track seeking for many stage themes is awkward. Not recommended for BGM.

Recommendation: option 1 first (it also unlocks opening/ending/staff audio via the `strvideo`
pipeline); keep option 2 as fallback. Check the owner's asset rules: the original audio is
owner-disc material and stays local, like the models. Details: `docs/MR_DOMINO_2_SEQUEL_PLAN.md`
§6.

### 9.5 Suggested build order for the full scope

| Phase | Deliverable | Acceptance check |
|---|---|---|
| S0 (now) | Deep-dive document, research entries, roadmap | This document reviewed by the owner |
| S1 Core rules complete | Hint tiles, trick refunds, continue pool, pause menu (RESTART/RETIRE/EXIT), obstacle intruders, chain gauge, real scoring and rank ladder with ROM thresholds, `YOU ARE THE BEST …` rank line, results categories | Host test extends `test_domino2.js`; bot clears all stages; rank thresholds/graded cases covered |
| S2 Stage fidelity | Real switch/tile placement and gadget behaviour per stage (from overlays/observation), per-stage required trick counts, alternate routes, stage-specific mechanics, multipart stage 6; real rival names/ranking data per stage; official titles on cards ("Shop Till You Drop", etc.) | Side-by-side emulator frames against the original for each stage's flow and tricks |
| S3 Front end + save | CONTINUE/RESTART menu, full OPTION (ranking 6×10, working BUTTON ASSIGN, MEMORY CARD SAVE/LOAD/OVERWRITE/FORMAT), attract/demo, unlock gating | Save survives a reboot in pcsx_rearmed; unlocks trigger at the documented thresholds; ranking matches original stage 1 scores |
| S4 Audio | Music route decision implemented; SOUND MIXING drives real BGM/SE/VOICE; staff/results music | Music audible in pcsx_rearmed; RG DS Plus check |
| S5 Cinematics | OPENING, five endings, staff roll, final ending (STR if feasible) | Movies play in the emulator and on the RG DS Plus with sound |
| S6 Sequel content | Seven new stages (toy store, diner kitchen, video arcade, beach boardwalk, train station, domino factory final, owner's stage 1), each with 5–8 tricks, titles, music, palettes, props; new intro/ending/story hook | Every stage beatable start to finish; owner playtest on RG DS Plus |
| S7 Editor/customisation | No-code controls for stages, tricks, tiles, characters, scoring, text, music; presets; undo/redo; persistence | Studio north-star test: a non-coder can turn this game into a different game on screen |

---

## 10. Open questions for the owner

1. Stage 1 theme for the sequel (plan §6 slot 1); the other six proposals stand unless changed.
2. Story hook for the intro.
3. Keep the five characters only, or add a sixth?
4. Should the sequel keep the six original stages as playable remakes (the current build's base)
   alongside the seven new stages, or replace them?
5. Music route (§9.4): XA on disc (`type="mixed"`, recommended) or VAB-sequenced BGM?
6. Quality-of-life departures from the original (stage select, save on results, continue-free
   retry) — allowed or keep the original's quirks?
7. Save: original-compatible layout or a clean sequel layout (§9.3)?

## 10.5 Trick 1 firing as captured in /tmp/work (player mode, 13 dominoes)

This is the one successful player-mode run that laid dominoes in front of a gadget and
showed the second-lap knockover. It was captured as `/tmp/work/D12320.ram` ..
`D12500.ram` with frames in `/tmp/work/shots_bump2/`.

- **Row laid.** 13 dominoes at x=-1150, z=250,350,...,1450 (one cell east of the gadget).
  The gadget (switch) for trick 1 sits at (-1350,750), one cell west of the row's
  middle domino (z=750).
- **Lay phase (frames ~12320-12400).** cnt climbs 0 -> 3 -> 13. cur climbs 3 -> 6 -> 8 ->
  11 -> 12 as the player passes the gadget cells. The gadget cursor p stays 0 while laying.
- **Second lap (12420).** Walker turns back toward the start; target becomes (-1300,650).
  cnt still 13, cur=12. The row is standing, waiting to be knocked over.
- **Fall (12460 -> 12480).** cnt drops 13 -> 0. cur stays 12. The standing row falls onto
  the gadget at (-1350,750) and triggers trick 1.
- **After the fall (12480+).** Walker moves toward (885,...); cnt=0 (dominoes spent);
  cur=12 (trick fired and recorded).
- **Score.** The on-screen score reads `126 points!` across frames 12460-12495; the trick's
  score value is not separately visible in these frames.
- **Visual evidence.** `/tmp/work/shots_bump2/shot_12460.png` .. `shot_12495.png` show the
  rug, the row's location and the walker during the fall. The laid dominoes are a thin
  vertical line at x=-1150 that the screenshot capture does not resolve sharply.
- **Limit.** Only trick 1's gadget was captured in a successful run. The other four
  gadgets (1250,2050), (2050,450), (750,-2750), (-1150,-2250) were not laid in front of
  in any run I can reproduce, because player mode with the overlay loaded is not
  reachable from attract mode by button injection in the current harness.

## 11. Unknowns / limits of this study

- Trick names as printed on the original's cards are not in the US EXE as plain ASCII (they may be
  in the overlays' textures); our project's trick names are our own.
- Rival names for stages 2–6 in the ranking table are still unknown; the score defaults and
  colours are decoded.
- `STAGEnn.DAT` layout (runtime palettes + tables) is not decoded; the Clut Change code is in the
  stage overlays.
- DMN clip types 3/4/6 and auxiliary chunks 8–15 are not fully decoded (the 0–7 clip types 7/8
  and the per-character vertex counts are known).
- STR files in the extract do not open with ffprobe directly (raw/variant stream header); durations
  are from the Zophar PSF set and the project's earlier art-pack notes, not measured here.
- The stage overlay code (gadget behaviour, obstacle AI, switch placement) was only inspected at
  the string/header level; decoding it with a disassembler is the next RE step for stage fidelity.
- The manual PDF is image-only (no embedded text); manual quotes come from the web research pass.
- No new ROM build or emulator run was part of this task; the current build's 188-check host test
  result stands from the previous session and was not re-run here.

## 12. Sources

- Disc extract: `/tmp/orig_extract/` (owner's US SLUS_008.04; not in the repo).
- Manual (US): https://romtail.net/wp-content/uploads/2026/07/playstation-manual-No-One-Can-Stop-Mr.-Domino.pdf
- FAQ 4684 (Tseng): https://gamefaqs.gamespot.com/ps/198207-no-one-can-stop-mr-domino/faqs/4684
- Character info & unlocks + thresholds: https://www.speedrun.com/nocsmd/guides/1lt0h
- Speedrun boards: https://www.speedrun.com/nocsmd
- Cheats: https://gamefaqs.gamespot.com/ps/198207-no-one-can-stop-mr-domino/cheats ,
  https://gamehacking.org/game/89338 ,
  https://github.com/libretro/libretro-database/blob/master/cht/Sony%20-%20PlayStation/No%20One%20Can%20Stop%20Mr.%20Domino%20%28USA%29%20%28GameShark%29.cht
- Regional differences / debug: https://tcrf.net/No_One_Can_Stop_Mr._Domino ,
  https://www.mobygames.com/game/25101/no-one-can-stop-mr-domino
- Release data / credits / reception: https://en.wikipedia.org/wiki/No_One_Can_Stop_Mr._Domino! ,
  https://ja.wikipedia.org/wiki/ドミノ君をとめないで。 , https://gamefaqs.gamespot.com/ps/198207-no-one-can-stop-mr-domino/data ,
  https://www.artdink.co.jp/japanese/title/domino , https://psxdatacenter.com/games/U/N/SLUS-00804.html
- Reviews: GameSpot https://www.gamespot.com/reviews/no-one-can-stop-mr-domino-review/1900-2548484 ,
  IGN https://www.ign.com/articles/1998/12/03/no-one-can-stop-mr-domino ,
  HG101 https://hardcoregaming101.net/no-one-can-stop-mr-domino
- Formats: https://psx-spx.consoledev.net/cdromfileformats/ (TMD in DATA/DOT1 archives)
- Recomp project: https://github.com/nikeymikey/DominoRecomp (stage counter / save routines,
  overlay streaming), https://raw.githubusercontent.com/nikeymikey/DominoRecomp/main/docs/stage-select-findings.md
- PSF track names/durations: https://www.zophar.net/music/playstation-psf/no-one-can-stop-mr-domino

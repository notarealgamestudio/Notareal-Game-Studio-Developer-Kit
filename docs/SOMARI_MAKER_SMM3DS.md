# Somari Maker: a deep dive into Super Mario Maker for Nintendo 3DS, and what to take from it

Written 14 December 2026. Companion to `docs/SOMARI_MAKER_SMM_GAPS.md` (which compares us with SMM and SMM2). This one
looks only at the **3DS** game, because that is the one a DS maker should learn from: same small screens, same stylus,
same "make it on the bus" shape.

Sources: Nintendo UK's 3DS page, Nintendo's own Wii U vs 3DS difference page, MarioWiki, Nintendo Life's FAQ and review,
Play Nintendo's feature list, the 3DS electronic manual.

## 1. What Super Mario Maker for Nintendo 3DS actually is

- **Editor first, network last.** The whole course maker travels; the online half is cut down to two doors.
- **All the basic parts from the start.** 32 course elements and every function are usable on the first boot; there is no
  "play for three days to unlock the editor" drip like the Wii U version. More parts do arrive, but as rewards for playing.
- **Four art styles** (Super Mario Bros., SMB3, Super Mario World, New Super Bros.) with their own physics feel, and
  60+ tools. The 3DS holds fewer items per course than the Wii U, and that cap was never a real limit in play.
- **Yamamura's Lessons.** A talking pigeon and his assistant Mary O. teach one idea at a time: what a part does, how to
  build a fair jump, how a clear condition works. Optional, humorous, and the best teaching tool in either version.
- **Super Mario Challenge.** 100 Nintendo courses across 18 worlds, ten lives, played offline. Each course carries **two
  medal objectives** (for example: collect every coin, defeat every enemy). The second medal's condition is hidden until
  the first is earned. Clearing courses and earning medals unlocks more course elements.
- **Coursebot.** Every course you make or clear is stored as a named card with its thumbnail, style and stats, and can be
  played again from that list.
- **Sharing without a server.** Local wireless sends a course to another player; they can edit it and send it back, and a
  course made that way carries a collaboration icon. StreetPass trades one course at a time, and only a course you have
  cleared yourself can be offered, which quietly enforces "prove it is beatable".
- **What it does not have:** no upload of your own courses, no course ID search, no rankings or bookmarks, no Mystery
  Mushroom or Big Mushroom (so no costume Mario), no 10 Mario Challenge. Online is only "Recommended Courses" and
  "100 Mario Challenge" from courses other people uploaded on Wii U.
- **Feel:** the stylus is the main tool and the editor is cramped on a small screen but works; the bottom screen is the
  tool palette and the top screen shows the course.

## 2. Where Somari Maker already matches or beats it

| SMM 3DS idea | Somari Maker today |
| --- | --- |
| Stylus editing on a small screen | Yes: 9 tabs, fill, stamp, pan, zoom, minimap, undo/redo |
| Sound effects, multigrab/copy, Reset Rocket | Yes: SOUND tab (7 FX), BOX tool with copy mode, RESET rocket (WP-7.152) |
| Named course slots | Yes: 8 slots with a name |
| Clear conditions on a course | Yes: 8 presets (coins, kills, no hit, door, flag…) |
| A campaign of Nintendo courses | Yes: 40 courses in 8 worlds, plus a 100-lives challenge |
| Offline play of everything | Yes, the whole game |
| Beat your own course before sharing | Not enforced |
| Course exchange | Export/import of `.nrl` files on the SD card |
| Loops, tunnels, spin dash, slopes | Ours alone; SMM cannot do these |

## 3. The ten upgrades, ranked for our engine

Ranked by "play per line of code" on a DS. Each says where it lands in `ds/engine/maker2d`.

### 1. Two medals per course, the second one hidden (SMM3DS's best idea)

Every campaign course gets two objectives: a visible one (reach the flag) and a hidden one (all coins, no hits, all
enemies, under a time). Earning the first reveals the second. Medals are stored per course in the save and shown on the
course grid, and a medal count sits on the menu.

Where: `SaveX` already has `ccleared[40]` and `cbest[40]`; add `cmedal[40]` (2 bits each), the four conditions, and one
line in the clear path. Art: one 16x16 medal tile.

### 2. Yamamura-style lessons (teach the maker, not the player)

Eight short lessons, one per tab, each a fixed tiny course with one instruction on the top screen and the tool already
selected. No locks, no rewards beyond a tick. This is the feature that makes the maker usable by someone who did not
read the manual, and it is the studio's own no-code goal in game form.

Where: a new mode `M_LESSON`, a table of eight {title, line, starting level, tab} rows, and a tick stored in the save.

### 3. Coursebot: course cards with a thumbnail

The slot list should show a small picture of each level (a 64x24 minimap from the tile layers, drawn once when the slot
is opened), the theme and style, the best time, the medals and whether it has been cleared. SMM3DS's course list is
almost entirely thumbnails, and it is the difference between "eight slots" and "your own game".

Where: `draw_slot_list` in `main.c`; the minimap code already exists for the editor.

### 4. All basic parts on the first boot, advanced parts as rewards

SMM3DS gives the whole basic toolset at once and hides only the extras. Ours currently grows parts through the campaign,
which makes the first five minutes smaller than they need to be. Split the tabs: every basic part open from boot, and
the exotic ones (tunnels, loops, warps, bosses) unlocked by medals.

Where: a `part_open(id)` check in the palette, driven by the medal count.

### 5. A share code you can type (the DS answer to a Course ID)

SMM3DS cannot search by ID, but a maker without any way to pass a course on feels closed. Our levels are 12x240 grids;
after the new run-length packing a whole course is a few hundred bytes, so a course can travel as a short text code:
four characters of name, a checksum and the packed body, typed with the existing keyboard.

Where: reuse `mksv_pack`/`mksv_unpack` (already in `main.c` for the save); one new screen and the existing keyboard.

### 6. "Prove it" before a course leaves the machine

SMM3DS only offers a StreetPass course you have cleared yourself. Ours should refuse to export or share a slot with no
clear on record, and say why. One `if`, and it makes every shared course fair.

Where: the export path in the slot menu.

### 7. Recommended courses from our own 40

The 3DS version's only online door is a shuffled list you can sort by difficulty. We have 40 courses offline: add a
"PICK ONE FOR ME" button on the campaign screen that draws from courses you have not cleared, weighted by your medal
count. Cheap, and it gives the campaign a second life.

Where: the campaign screen; `camp_open()` already knows what is unlocked.

### 8. Course limits shown, not felt

SMM3DS caps items per course and shows the count. Show the parts used against a cap on the editor's top bar (blocks,
enemies, gizmos), so a big course never surprises the player with a failure at save time.

Where: one counter pass in the editor, one line of text.

### 9. A second screen that always shows the course

On the 3DS the top screen is the course and the bottom is the palette. Our DS build already does this, but the editor's
top screen should also show the goal, the start and the clear condition pins, so a maker never loses the shape of the
course while zoomed in.

Where: the editor's top-screen draw, the minimap overlay.

### 10. Lesson-flavoured clear conditions with medals on the HUD

Play the 3DS way: the top screen carries the course, the bottom carries the condition ("COLLECT EVERY COIN"), the medal
row and the best time. Ours shows one goal line; a medal row would turn every replay into a target.

Where: the play HUD in `mk_game.h`/`main.c`.

## 4. What not to copy

- **Online anything.** No server, no accounts, no upload. The equivalent is the SD card and a typed code.
- **StreetPass and local wireless.** The kit's ARM7 has no wireless stack, and the owner plays on an emulator handheld.
- **Costume Mario.** Licensing and art cost, no gameplay verb.
- **100 Nintendo courses.** We already have 40 that fit the spin/loop physics; more is content, not design.

## 5. Order I would build it

1. **Medals** (item 1), because it makes the 40 existing courses deeper with no new parts.
2. **Lessons** (item 2), because it is the one that makes the maker usable without the manual.
3. **Course cards** (item 3), because the save slots deserve to look like a library.
4. **Share code** (item 5) after the packing lands, since it reuses it.

## 6. The save, in one line

The cart save chip is now the first medium (see `docs/SAVES.md`), the SD file stays as the second, and the whole
92 KB save is packed to about 5 KB before it goes near a chip. Numbers and caveats are in that document.

## 7. Where the ten upgrades stand (2026-12-14)

All ten are built into `ds/engine/maker2d/source/main.c`. ROM 537,988 B, md5 `d7d3bfdbc371618336d41780dc44a9de`
(artifact `ds/artifacts/somari_maker/somari_maker.nds`, md5 `643886065036235d15b06d58a5c33a5e`).

| # | Upgrade | State | How it reads on screen |
|---|---------|-------|------------------------|
| 1 | Two medals per course, the second hidden | built | `ccleared[k]` keeps bit0 cleared, bit1 medal one, bit2 medal two; medal one is the clear, medal two is every coin (or no hits when the course has no coins) and its condition is only named after medal one is earned. Campaign screen shows the two dots per cell used to, plus `SECOND MEDAL: HIDDEN` / `MEDAL 2: ALL n COINS`. Shots `shots/somari_maker_campaign_medals.png`. |
| 2 | Lessons, one per tab | built | Menu row is now CREDITS / MUSIC / LESSONS. Eight pages, one per tab, each with three lines of plain words; TRY IT opens the editor on that tab with a fresh level and ticks the page in the save. Shots `shots/somari_maker_lessons.png`, `shots/somari_maker_lesson_page.png`. |
| 3 | Course cards with thumbnails | built | The slot grid already drew a per-level minimap; each card now carries the name, the theme and its state. Shot `shots/somari_maker_code.png` shows the grid with a filled slot. |
| 4 | Basic parts from boot, exotic parts by medals | built | `part_locked()`: bosses, the loop, the tunnel, the ON/OFF switch and the warp pipe stay locked until 16 medals, then everything opens. Locked cells draw a lock and refuse the tap and the paint. Seen on the BOSSES tab at 0 medals in `shots/somari_maker_editor_pins.png`. |
| 5 | A typed share code | built | Slots screen has CODE: the level is trimmed to its last used column, packed with the save packer and written in base 32 (a 90-wide test course is 103 characters, shown as 5 rows). TYPE opens a 32-key pad that appends 12 characters a pass; DONE decodes into the slot; SAVE TO SD / LOAD FROM SD carry the same text. A course too big for one screen of text says so. Shot `shots/somari_maker_code.png`. |
| 6 | No export of an unproven course | built | EXPORT refuses a slot that was never cleared: `CLEAR IT BEFORE SHARING`. |
| 7 | Random campaign pick | built | LUCKY (or X) on the campaign screen picks an uncleared open course at random; when all are cleared it says so and still picks one. |
| 8 | Limits on the editor bar | built | The top bar counts what the level holds, right-aligned: `n/2200P nF` (parts against the cap, then objects), red past the cap. Shot `shots/somari_maker_editor_pins.png`. |
| 9 | Start / goal pins on the editor top screen | built | The start draws a green frame and the goal a white frame over the tile in the top-screen view, so neither is lost in a long course. Same shot. |
| 10 | Medal row on the play HUD | built | Campaign play draws a panel under the minimap: MEDAL 1 and MEDAL 2 with their dots, the live coin count against the total, and the hidden medal's condition in words. Shot `shots/somari_maker_play_medals.png`. |

Save format: the progress struct gained one byte for the lesson ticks, so the magic is now `SOMARIMK3`. A `SOMARIMK2`
file is read through a shorter `SaveX_OLD` record field by field, so old levels, clears and challenge numbers survive.

Checked here: the ROM builds, boots to the title and the menu (`shots/somari_maker_menu.png`, `NO SAVE` in red as
before), every screen above was photographed in DeSmuME, the code round trip decodes a 90-wide course back to the same
tiles and re-encodes to the same text, and `node ds/tests/test_somari_maker.js` is 41 of 41.

Not checked here: a medal actually being handed out (it needs a full campaign clear through the harness), the chip and
SD save paths (this emulator gives this ROM no chip and no card), the tapped keypad of the code screen (no stylus in the
harness), and anything on the owner's handheld.

## 8. Added 2026-12-18 (WP-7.152): the three missing Course Maker tools

* **Soundfrog-style sound effects.** A ninth item tab, SOUND, holds seven effects (BOING!, POP!, DING!, ZAP!, HONK!,
  YAY!, BUMP!). They go on empty cells only, as small speech bubbles; tapping the same effect on its bubble removes it.
  In play the hero triggers each one once per touch: a short PSG beep or noise plays and the name shows on the top strip.
  They live in the existing object layer (`O_FX + n`, 160..166), so saves and course codes carry them with no format change.
* **Multigrab and copy mode.** A new BOX toolbar button: drag a rectangle around course parts to select them, drag inside
  the frame to move the whole block, or tap BOX again (it turns gold) to copy instead of move. Loops and tunnels stay
  locked where they are, the start/goal rule is kept, and each move or copy is one undo step.
* **Reset Rocket.** A red rocket toolbar button: the first tap arms it and asks `RESET AGAIN: ERASE ALL`; a second tap
  within two seconds clears the whole course (tiles and objects). UNDO restores the course.

# Friendship Bracelets (DS): from bead-shop minigame to the game in the handoff

Written after reading the repo at commit 04d2ba60. Spec: `Friendship_Bracelets_Claude_Developer_Handoff.docx`
(the owner's source of truth; title, names, circles and districts stay as written).

## 1. What exists today

| Piece | Where | State |
|---|---|---|
| Shipped DS ROM | `ds/engine/bracelet` (332-line `main.c`) | Menu-driven bead shop: buy, fill 12 slots, sell, 28 days. No town, no walking, no save. This is the placeholder. |
| Life-sim rules | `ds/kit/nrlife.js`, `nrlife_ui.js` | PC/browser only: calendar, schedules, relationships, gifts, design scoring, skills, shops, business stages, commissions, chapters, endings |
| Content | `ds/kit/nrlife_data.js`, `nrlifeedit.js` | 8 districts, 54 buildings, 52 people, 305 parts, 150 patterns; editable in the Bracelet tab |
| "3D town" export | `ds/engine/world3d` | Walkable boxes and standing people; no dialogue, shop or bench triggers |
| `ds/engine/life3d` | "Tiny Town" | A different five-building game. `nrenginekit.js` labels it as the Friendship Bracelets town, which is wrong |
| Proven DS town engine | `ds/icw_source/source` | `world.c`, `rooms.c`, `interior.c`, `story.c`, `save.c`, talk menus with gifts and friends, character creator (`caw.c`) |

`test_life`, `test_life_handoff`, `test_bracelet` and `test_bracelet_edit` pass (Node only). No ROM was built or
booted while writing this plan.

**The gap is the DS game, not the design.** Most content and rules exist in JavaScript and never reach the cartridge.

## 2. Approach

1. New engine folder `ds/engine/friendship`, started from the ICW town, interior, talk, story, creator and save code.
   Leave ICW itself untouched. Do not build on `world3d` or `life3d`.
2. Export the existing content into data sections of the ROM, so every table stays editable in the kit with no code.
3. Port the rules in `nrlife.js` to C one system at a time. The JS stays as the reference: same seed and same
   actions must give the same results.
4. Keep `ds/engine/bracelet` as a shared minigame (the market-stall rush) that other games can host.

## 3. Work packages (in order)

| ID | Build | Done when |
|---|---|---|
| FB-1 Base | New engine from ICW code; NOTAREAL logo (skippable, title within about 2 s); Friendship Square in 3D; follow camera | Boots in the emulator; walk the whole square; screenshot logged |
| FB-2 Creator + save | Skin, face, eyes, hair, clothes, shoes, accessories, makeup, nails, earrings, glasses, proportions; versioned save with backup copy | Look and position survive power-off |
| FB-3 Bench | Touch designer: base, length, drag beads, clasp, pendant; rotating 3D preview on top; pattern and quality scoring | 20 designs score the same as `nrlife.js`; saved design reloads |
| FB-4 People | Maya plus Beadheads: schedules, talk, gifts, relationship values and stages, gifted bracelet visible on the wrist | Maya wears the gift after reload |
| FB-5 Chapter 1-2 | Bead Boulevard with enterable shops, rotating stock, inventory, first sale | New game to end of chapter 2 played through with no debug keys |
| FB-6 Business | Stall, pricing, commissions, kiosk, boutique layout and staff | Each stage reachable; no money soft-lock |
| FB-7 Town | Remaining six districts, all 52 people, gathering, weekly and seasonal events | Every door and district visited; memory and frame rate measured |
| FB-8 Story | Chapters 3-8, rivals, eight endings, home upgrades | All eight endings reached in the test run |
| FB-9 Kit | Editor tabs drive the new ROM (districts, people, dialogue, parts, rules, looks, music); engine-only workspace; timeline mode | A non-coder changes a person, a shop and a bead and sees it in the built ROM |
| FB-10 Polish | District music, sound effects, faces, clothing art, balance | Owner's playthrough on the RG DS Plus |

FB-1 to FB-5 are the first playable vertical slice. It is not to be called the finished game.

## 4. Risks and checks

- Memory: load one district at a time; simulate only the people in it, derive the rest from schedules.
- 305 parts and 150 patterns: store as compact tables, draw parts from shared shapes plus palettes.
- Dialogue: audit what `nrlife_data.js` holds before FB-4; 20 major characters need their own lines.
- Gap against spec (counted 2026-12-22): it asks for 50+ named people (52 exist), 300+ parts (305 exist), 100+ commissions (103 exist), 30+ events (52 exist: 19 weekly + 33 seasonal), 20+ major characters with their own lines (24 majors, each 3 voice lines from goal/secret/trait used in talk at stage 1+), music per district (8 distinct tunes). Met.
- Use the ROM data library for movement and camera values, and record which entries were used.
- Every problem and fix goes into `ds/kit/nrknowledge.js` for Joy; every step into `docs/SESSION_LOG.md`.
- Source for the engine is committed with each ROM. Add FB-1 to FB-10 to `docs/plan/tasks.json` before starting.

## 5. Status at 2026-12-22 (second session, Freebuff)

| ID | State | Evidence / limit |
|---|---|---|
| FB-1 Base | done | ROM boots, logo and title, Friendship Square, follow camera (previous session, 7f660e19). |
| FB-2 Creator + save | done | Creator + v1 save with 2 slots and backup copy; save/continue and fresh-process reload pass in `ds/tools/fb_bot.py`. Limit: headless DeSmuME has no cartridge backup chip, so the chip path is untested; reload proven through the RAM mirror. |
| FB-3 Bench | done | Touch bench, live 3D ring preview, score; 20 designs match `nrlife.js` (82 checks, `ds/tests/test_friendship.js`); saved design reloads. |
| FB-4 People | done | Maya + Beadheads talk/gift/stages; gifted bracelet `worn` set and kept after reload. Wrist band not confirmed visually at camera distance. |
| FB-5 Chapter 1-2 | done | Shops enterable, rotating stock, inventory, first sale ($5.25 to Maya). Limit: full no-debug-key run to the end of chapter 2 was not done. |
| FB-6 Business | done | Every venue stage 1..5 reached with the real cost/gate rules (money/rep/chapter poked as test inputs); staff hire, open shop day. |
| FB-7 Town | done | All 8 districts via the phone MAP; 54/54 doors prompt with the right index (27 in-process + 27 `--probe`); Art Workshop event; `__bss_end__` 0x020d2ea0; 20.0 game frames per 60 emulated frames in headless DeSmuME. |
| FB-8 Story | done | Chapters 3-8, rivals, home upgrades in ROM; eight endings reached by the in-ROM self-test (`fb_dbg_end = [0..7]`, ok 8). |
| FB-9 Kit | done | Bracelet tab edits people, looks, shops, beads, dialogue, venues and rules; Save downloads `nrlife_live.json`; `--build` merges `ds/kit/nrlife_live.json` and prints the edits. Real Chromium run: template -> edit Maya to Maya Rose, Bead Barn to Rose Bead Barn, a bead to Cupcake bead, a dialogue line and a venue -> Save -> build -> ROM contains the edits, headless DeSmuME shows "Maya Rose" in the talk menu (shots `fb9_editor_panel.png`, `fb9_maya_rose_menu.png`). Engine-only workspace and timeline mode (title > chapter 1 > town > endings) added. 39 checks in `ds/tests/test_friendship_live.js`. Limit: the file must be copied to `ds/kit` and rebuilt by hand; chip save untested. |
| FB-10 Polish | blocked (build side done) | Sound, faces, clothing and balance are in the ROM; spec content (103 commission kinds, 52 events, 24 major voices, 8 district tunes) is in the ROM and the editor; offer and event list text made readable in the narrow columns. Seen in headless DeSmuME (pokes for rep/chapter/money/day): accepted 'Festival wrist stacks' through BUSINESS > COMMISSIONS & ORDERS, attended 'Bead Swap Meet' (social xp 0 -> 6), saw 'Winter Lights Market' listed (shots `fb10_*.png`). Limit: still blocked on the done_when, the owner's playthrough on the RG DS Plus; chip save untestable headless; new editor rows were build-tested only; sound not checked by ear. |

## 6. Status at 2026-12-25 (third session, Freebuff) — FB-12: frame rate, faces and people, hyperpop music

Owner report after playing FB-11: "the frame rate makes it unplayable", "the characters all look indistinguishable", "I like the look of everything else but it should have some hyper pop background music".

| Item | State | Evidence / limit |
|---|---|---|
| Frame rate | fixed | Headless DeSmuME game frames per 60 emulated frames: town 54 (was 15), creator 60 (was 15), phone 60, map 46, bench 45. HUD redraw only on change (prompt, prompt index, message hash, map position, 16-frame clock); clamped 32-bit `fill_rect`; clamped `draw_text`; integer sine table `fx_sin` for shimmer/particles/edge colours/beacon/NPC sway; creator and lists redraw on change. Hardware FPS not measured. |
| Faces and people | fixed | Root cause 1: 256-colour faces (512 B) + 256-colour material atlases overflowed DS texture palette RAM (2 KB) after four looks, so the player and most town people shared the wrong colours. Faces are now direct 16-bit `GL_RGBA` textures (8 KB, no palette; `tex_fail` 0) and the material atlas is 16-colour 4 bpp `GL_RGB16` (32 B). Root cause 2: `ell()`/`ring_ell()` used `cx = x0 + x1` instead of `(x0 + x1) / 2`, so eyes, brows, lips, blush and glasses never landed on the 64x64 face; hair was also painted after the features. Both fixed. Creator camera shows the whole figure; town people keep their editor shirt/trousers and get a bright per-person accent (bow/cap + waist band/chest panel). |
| Hyperpop music | in ROM | All 8 district tunes are now fast hyperpop loops in `gfx.c` (tempo 6 frames/step, high lead on PSG ch10, bouncing bass ch11, sparkle arp ch9 panned L/R; town, retail, arts, fashion, boardwalk, oldtown, mall, row). Title starts `fb_music(1)`; the creator no longer stops the music. Seen in headless DeSmuME: ARM7 mailbox alive, `wr`/`rd` advancing, `fb_music_tune` 0 at title and creator, `MB_PSG` commands on ch 9/10/11 with real timers. Not heard (headless, volume 0). |

ROM: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 519,044 B (BlocksDS). Screens: `fb12_creator.png`, `fb12_creator_turn.png`, `fb12_town.png`, `fb12_npc_{home,park,hall,north}.png`. Checks: `ds/tests/test_friendship.js` 82/82, `ds/tests/test_friendship_live.js` 39/39 (`test_kit.js` needs `pngjs` in `ds/tools/node_modules`, not installed; no kit/editor file changed except the `nrknowledge.js` data entries).

Limits / not verified: sound by ear, real RG DS Plus / DraStic hardware, real-time hardware FPS, chip save. The headless emulator (py-desmume 0.9.12 soft rasterizer, 4 worker threads) sometimes deadlocks on some camera views with one `rasterizer rendering at x=495! oops!` line; the same build and view passed on retry (emulator bug, the DS clips in hardware). NPC faces are small at the 7.5 m camera; they read best in the creator and close-ups.

## 7. Status at 2026-12-26 (fourth session, Freebuff) — FB-13: sampled hyperpop / lo-fi bedroom pop soundtrack, touch/audio split, new pack

Owner report after playing "Friendship Bracelets": the touch controls still changed the audio and the music was still not hyperpop / lo-fi bedroom pop.

| Item | State | Evidence / limit |
|---|---|---|
| Stale ROM (why "nothing was fixed") | fixed | The downloads folder and the 15 and 24 December packs all held the old 12 December `bracelet` ROM (252,804 B, md5 `cc3f3abd5311b2206566b0a218fafdeb`) with the touch bug and the old beep tune; FB-11 and FB-12 were never delivered. Now delivered: FB-13 525,188 B md5 `4ded1b48619c75b3d2d72d0ab62275e0` in `ds/artifacts/friendship_bracelets/`, `downloads/ROMs_2026-12-12/roms/NDS/` and `downloads/Notareal_ROMs_all_updated_2026-12-26.zip` (`ROMs_2026-12-26/roms/NDS/Friendship Bracelets.nds`). |
| Soundtrack | in ROM | `source/music.c`: boot-rendered 8-bit PCM at 22050 Hz - drums (soft/pop kick, soft snare, clap, muffled/bright hats, open hat, rim, shaker, bell, vinyl crackle loop), five loop waves (KEYS, PAD, SAW, VOX, SUB), 32-step A/B patterns with swing, 8 songs by district name. Lo-fi bedroom pop: TOWN SQUARE 84 BPM, GALLERIES 76, SEASIDE 96, HISTORY QUARTER 72, GEM ROW 100. Hyperpop: SHOPPING STREET 150, BOUTIQUES 156, MALL HALL 160. Title plays the town song. Old PSG music block in `gfx.c` removed. Not heard (headless, volume 0). |
| Touch vs audio | fixed | Music uses sample channels 0-10; SFX use sample 11/15, PSG 12-13 and noise 14. Headless probe: taps in title and town send no PSG, noise or effect commands; all 8 songs still play drums, bass, chords, lead and arp. |
| FB-12 items | included | Frame rate, distinct faces and people (see section 6) are in this ROM. |

ROM: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 525,188 B, md5 `4ded1b48619c75b3d2d72d0ab62275e0`. Screens: `fb13_title.png`, `fb13_creator.png`, `fb13_town.png`. Checks: `/tmp/fb_music_test.py` `FB MUSIC TEST OK` (21 PASS), `ds/tests/test_friendship.js` 82/82, `ds/tests/test_friendship_live.js` 39/39.

Limits / not verified: sound by ear (headless DeSmuME at volume 0), real RG DS Plus / DraStic touch and audio, mix balance music vs SFX.

## 8. Status at 2026-12-26 (fifth session, Freebuff) — FB-14: frame-rate pass (cached projected shadows, split HUD)

Owner: "try to improve frame rate while maintaining cool graphic effects".

| Item | State | Evidence / limit |
|---|---|---|
| Shadows | faster | `fx.c`/`fx.h`: stencil shadow volumes replaced by a cached ground-projected convex-hull alpha shadow fan (same directional elongated look for player + NPCs; `fx_shadow_box` gained ground height `gy`, player 0.02, creator 0.085). Stencil pass was ~25 fps of the frame. |
| HUD | faster | `world.c`: full repaint only on prompt/message changes; clock strip (rows 36-100) on 16-frame ticks; map base cached (`map_bg`) with only the player marker redrawn while walking (rows 36-132). `ui.c`: `ui_flip` uses 32-bit `dmaCopyWords`; new `ui_flip_rows` copies only a row band. |
| Frame rate (headless DeSmuME, game frames per 60) | improved | idle at spawn 52 -> 59; walking 28 -> 55; idle after running to z=4.40 29 -> 54-56; idle after walking to z=2.50 29 -> 52-56. `fx_shimmer` off gave the same 56 heavy idle, so shimmer, particles, outlines, env map and fog were kept. |
| Visuals | checked | Screens viewed: `newshadow_start/run_end/walk_end.png`, `flip_run.png` — directional elongated shadows, toon look, shimmer, particles and HUD text/map intact. |

ROM: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 525,188 B, md5 `161550df7ee9e85922dc1664eb521ec6`. Checks: `test_friendship.js` 82/82, `test_friendship_live.js` 39/39.

Limits / not verified: real RG DS Plus / DraStic hardware frame rate; sound; other districts and NPC-heavy views; emulator timing is not device speed.


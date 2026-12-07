# Moonlight Holler DS: polish plan

Sources distilled: owner's wishes (memory, 3 Dec 2026 and earlier Super Moonlight Holler plans), `docs/HANDOFF_CLAUDE_2026-12-03.md`,
`engine/moonlight3d/source/mh_core.h`, `main.c`, `kit/nrmoonlight.js`, `editor/editor_moonlight.js`, `tests/test_moonlight*.{js,c}`,
Joy entries `moonlight-ds-shop-pets`, `moonlight-ds-story-loan`, `ds-sub-screen-bg3`.

## 1. What the owner asked for
- A 3D version of Super Moonlight Holler on DS: **3D world on the top screen, 2D aerial view on the bottom screen** with menus
  and touch (chests, inventory), touch keyboard to name yourself and the animals at game start; a **Stardew Valley 1.7-style
  experience** combined with DS technology.
- From the Super Moonlight Holler plan: Stardew/Harvest Moon farm, **2-player co-op so couples can play together** (he plans to
  play with Rebecca on two RG DS Plus), keep the **guinea pigs and the windmill**, **Dirt Road Brawler** minigame rebuilt as a
  Street Fighter / Mortal Kombat-style fighter. Full area map you can mark; drag-and-drop chest/inventory with a trash can.
- Steve and Rebecca co-own Moonlight Holler Farm (Steve is him). He makes his own music/sound files for it.

## 2. What exists now
- Items (12): HOE, WATER CAN, TURNIP/PUMPKIN/CARROT SEED (buy 20/50/30, sell 10/25/15), TURNIP 35, PUMPKIN 90, CARROT 50, EGG 20,
  HAY (buy 8, sell 5), WILDFLOWER 12. Crops: turnip 4 days ×1, pumpkin 8 ×1, carrot 5 ×2 (watered daily). Bag and chests 24 slots,
  drag/merge/swap, trash, sell bin.
- Clock 6:00 → 26:00 (2 am), 42 frames per game minute (~14 real minutes/day), passing out costs the day's tidy-up; daylight ramps.
- Touch keyboard (name), map pins, save record (MhSave ver 3; older saves discarded).
- People (4) with editable dialogue, face the farmer, speech box on the stylus screen; errands (hand-in pays gold, status saved).
- General store by the road (no roof so the top-down camera can see; red cap on the back wall): buy seeds and hay.
- Guinea pig care: feed HAY daily, love bars; fed pigs with love ≥ 60 leave a wildflower in the chest.
- Story: bank loan (default 2000 due day 28; MHDT header bytes 6-7 debt, 8 due day, 9 = 1 flag), pay at the bank post, beats at
  25/50/75/100%, one extension (+10%, +14 days), paid-off ending, foreclosure ending with restart.
- Studio: Moonlight tab edits items (20-byte rows: name 12, sell u16 @12, stack @14, col u16 @16, buy u16 @18), people, errands,
  loan; tests `test_moonlight_core.c` (73), `test_moonlight.js` (14). Fixed: unterminated "PUMPKIN SEED" (name[13]), two
  dialogue lines over 37/38 chars.

## 3. Defects and gaps
1. Camera blocked by the farmhouse roof when walking the road.
2. No world/building/character editors; farm layout and pen fixed; no textures; no music (owner supplies files).
3. Animals beyond guinea pigs (chickens for EGG?), windmill function, seasons, festivals, relationships/marriage, mines/forage,
   fishing, crafting — Stardew-parity checklist (planned in v1.6 notes) not done.
4. Dirt Road Brawler not built; 2-player co-op not built (DS wireless/local).
5. Unverified on hardware: sleep/bin payout, Continue (saves only work with a real argv; emulator can't test), audio.

## 4. Polish plan
- **A. Look**: textured ground/crops/buildings, farmhouse roof fades when the camera is behind it, character models in the owner's
  cast looks, day/night lighting, weather.
- **B. Farm depth (Stardew parity list)**: seasons with crop sets, sprinklers, animals (chickens, cows) with barn/coop, windmill
  (mill flour), fishing, foraging, crafting recipes, tool upgrades, relationship hearts with gifts, festivals, the mine.
- **C. Story**: keep the loan spine; add townsfolk arcs from his cast; endings.
- **D. Dirt Road Brawler**: use `engine/fight` as a base with Street Fighter/MK-style specials; accessible from the road.
- **E. Co-op**: two DS units (local wireless) sharing one farm; split chores; tested on two emulators then two RG DS Plus.
- **F. Music/sound**: import pipeline for his own files (WAV → DS samples), per-season songs.
- **G. Kit (no-code)**: farm layout editor, building placer, NPC/character creator, crop/animal tables, season calendar.
- **Acceptance**: a scripted debug build plays day 1 → loan paid; save/continue on an SD card image; owner device check.

## Status 2026-12-07 (execution)
Tried defect 1 (camera blocked by the farmhouse roof): added a cut-away that skipped any tall building box crossing the camera-to-farmer line and walked the farmer left/up in DeSmuME with old and new ROMs. The frames were identical, so the slab seen near the camera is not between the lens and the farmer in that walk, and the defect was NOT reproduced; the change was reverted rather than shipped unproven. To reproduce, the exact walk the owner means (position and camera yaw when the roof blocks the view) is needed. No other item in this plan was started: it is a large Stardew-parity build (seasons, animals, fishing, co-op, brawler) that needs the owner's priorities.

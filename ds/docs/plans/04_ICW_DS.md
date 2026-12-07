# International Champions Wrestling: Indie Promotion (ICW, DS): polish plan

Sources distilled: owner's wishes (memory: ICW is "what everything so far was leading up to"), `artifacts/icw_wrestling/README.md`,
`docs/ICW_FIXES.md`, `docs/TONY_SOPRANO_SKATER_FIXES.md` (ICW cabinets, ICW skate), `areas/game-characters` notes,
`docs/WRESTLING_GAME_ANALYSIS.md`. **The ICW game itself does not belong on the dev kit repo** (owner rule); the kit's
`engine/wrestling` is the match engine the studio exports. Documenting ICW for Joy is fine.

## 1. What the owner asked for
- A DS wrestling game tying all his games into one universe. Wrestlers Rebecca, Steve, Austin, Dr. Vane, Squid, Joe, Michelle;
  managers Cliff and the store thief; Python (original Houston heel, theme his instrumental "a1 mallin"; no real-person
  lookalikes).
- Looks per `game-characters`: Rebecca (fair skin, dark brown wavy shoulder-length hair, brown eyes, thick brows, grey tee +
  mustard apron; common-woman babyface); Steve (him: mohawk with long back; farmer who wrestles; he and Rebecca manage each
  other); Austin (Indo-Fijian, brown skin, long curly black hair often in a top bun, thin mustache, glasses, wrestles in his
  Quick Mart uniform; street style grey acid-wash denim jacket, black tee, black jeans); Squid (curly dirty-blonde, overweight,
  Boston, sweet, Jewish); Joe (pale, skinny, goatee, long black hair, skateboards, plays Hounds, face/heel flipper); Goodwill
  staff Cliff (oblivious manager), Michelle (moody assistant manager), Cody, Heather (blue hair).
- Faces realistic and detailed, not Lego. WWE/TNA reference for movement/size/look; SvR motion data (`kit/nrmotion.js`).
  Skate game inside ICW uses DS Tony Hawk data. Cabinets: Viper Bros (play like Mario), Pillman (Pac-Man), Last Daydream
  (top-down Zelda-like forest maze with Pokemon-style turn-based battles), Hounds, racer.
- Plays on RG DS Plus in DraStic.

## 2. What exists now
- Kit engine `engine/wrestling/nr_wrestling.nds`: real 3D ring, referee, pins, ropes, finishers, five match types (Singles,
  No DQ, 2 out of 3 falls, Steel cage, Last man standing), body-part damage, HEALTH + SPIRIT + four body-part bars, contextual
  move hints (R+DIR+A clothesline, R+DIR+B dropkick), 6 x 2 select (12 slots, Rookie blank until art pack). Controls: A strike,
  B grapple, Y pin, X taunt.
- Art pack import `tools/wrestle_art_pack.js` (portraits 128x160 → PORT 46x46; face skins 64x64 → FACE), loose name matching,
  refusal rules, `--standin` self-test; caveat: FACE applies only through a WRCF record (`main.c load_roster()`); one-line
  engine fix needed for the stock cast (apply `face_ov[]` after the `nroster < 2` fallback).
- ICW source (outside the repo): motion layer (springs per joint, falls with bounce, hit whips, breathing), intro action
  sequence (clothesline flip, tie-up, whip, rebound, flying dropkick sends Python through the ceiling, bottom-screen crash,
  Steve dive cover, 1-2-3, slow-motion holds, dust/plaster), skate house.c with Tony feel, punk bgm pattern 5 (172 BPM),
  quiet SFX, dumpster collision fix; cabinets: Viper Bros 8 levels (SMW-derived layout rules), racer with Get Away Drivers
  handling, Hounds Desert Ops (magazine, reload, cover, waves, Warden boss every 5th wave, crates, squadmate Mercer).
- Unverified: audio by ear, hardware, racer drift/crash/respawn, full Viper playthrough, Hounds boss and crates.

## 3. Defects and gaps
1. Contextual move hints on screen (owner dislikes on-screen hints) → move to a pause menu tab.
2. Faces: generated faces are low detail; art pack path works only with WRCF ROMs (engine fix pending rebuild — BlocksDS is
   now available in this container, so it can be rebuilt).
3. Move set fixed in the kit engine (roster and looks editable only).
4. Story/career of ICW Indie Promotion (shows, promos, belts, managers) not in the kit engine.

## 4. Polish plan
- **A.** Rebuild `engine/wrestling` with the `face_ov[]` fix; remove on-screen hints; readable font.
- **B.** Faces/bodies: higher-detail head mesh + 64x64 face skins from photos via the face wrap maker; body proportions per
  character from his descriptions; outfits as clothing images.
- **C.** Presentation: entrances with each wrestler's theme, managers at ringside (Cliff, the thief), crowd, commentary text
  bar, replays of finishers.
- **D.** Career "Indie Promotion": weekly shows, rivalries tying in the other games (Moonlight Holler, Goodwill, Quick Mart),
  belts, unlocks, saves.
- **E.** Kit: move editor in the Wrestling tab for the DS engine (move table as data), story editor.
- **Acceptance**: headless match per type, art pack applied on template ROM, career week played, owner device check.

## Status 2026-12-07 (execution)
Owner's `Ice_Wrestling_Character_Art_Reference_CORRECTED.docx` (12 portraits 128x160 + 12 face skins 64x64: Steve, Rebecca, Austin, Joe, Squid, Monte, Michelle, Python, Danny, Dr. Vane, The Thief, Rookie) was extracted and packed with `tools/wrestle_art_pack.js` (kept outside the repo in the ICW refs folder; ICW stays off the repo). Identity rules from the doc: Austin Indo-Fijian medium-brown with long dark curly hair; Python is the Black man with a backwards cap, red shirt, salt-and-pepper beard, no sunglasses; Monte heavier-set with short brown hair and light facial hair; Dr. Vane is a woman; never swap faces. Done: plan item A face fix (`cast_set_face`, engine rebuilt), 12 of 12 menu portraits seen on the select screen and HUD in DeSmuME, Rookie slot filled. Not verified: faces on the 3D heads (too small to judge on the ring camera), hardware. The doc says these 2D faces may not match the model UV map; the engine paints them on its own head mesh.

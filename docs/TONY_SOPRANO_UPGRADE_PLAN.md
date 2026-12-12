# Tony Soprano Pro Skater (DS): the owner's upgrade plan, and where it stands

The owner supplied this plan on 12 December 2026 ("ok here's a plan for improvements"). It is kept here so
every session works from the same list. The wording of the sections is his; the status lines are ours and are
updated as each step lands.

Status at 12 December 2026, build `60deee18`:

| Plan step | State |
|---|---|
| 1. Confirm the engine is the ICW 3D engine, not a placeholder | **Done.** `ds/engine/skate3d` is the shared ICW 3D skate engine (`skate3d.c`, `icw.h`, `motion.c`, `caw.c`); ICW and Tony DS build from the same source family, Tony DS with `PICK_STYLE 0`. |
| 2. Three balance meters (rail, lip, manual) + manual + revert | **Balance meters done:** rail and lip now keep separate meters and separate stats, and the manual keeps its own. Manual and revert were already there. |
| 3. Special meter + one touch-screen special method (tap icon first) | Special meter already fills from points and boosts top speed at full. Tap-icon special: **not started.** |
| 4. Create-a-Skater on the existing ICW character tool | The skater builder exists (`caw.c`, `CF` look fields, saved). The seven plan stats are now eight on the stats page; the creator does not tune them yet. |
| 5. Content checklist (title, intro, music, moveset) | Title, boot cutscene, storyboard scenes and MIDI music are in the build. Not re-checked against the checklist this session. |

## 1. Goal

Bring the DS skate engine up to Proving Ground-level depth (the most refined of the three real DS Tony Hawk
games), reusing the ICW 3D skate engine/physics as the base Steve has already asked for, and finish it as a
complete, playable, branded game — not a tech demo.

## 2. Core trick system (currently missing or shallow)

- **Three separate balance meters** — rail (grinding), manual, and lip — each with its own tolerance/decay stat
  so a Create-a-Skater character can be tuned per meter.
- **Manual**: Up+Down (or Down+Up for nose manual) on the d-pad between tricks; shows a balance meter the
  player corrects with Up/Down; this is what lets ground combos chain.
- **Revert**: a quick 180 on landing from vert/lip that pops directly into a manual, letting an air combo flow
  into a ground combo without breaking the combo meter.
- **Grind trick set**: 50-50, boardslide, noseslide, feeble, smith, etc., each exiting into either a manual
  (revert-style) or a jump.
- **Special meter**: fills from scored points (not time), flashes/changes color when full, raises top speed
  while full, and unlocks each character's unique special moves.

## 3. Touch-screen layer (DS-specific)

- **Gesture tricks (Proving Ground style)**: once the special meter is full, the player draws a shape on the
  touch screen mid-air to fire a special trick.
- **Tap-icon tricks (Sk8land/Downhill Jam style)**: a skull/icon appears on the touch screen when the meter is
  full; a single tap fires the special. Simpler to implement and test first.
- **Focus mode** (Proving Ground): tap a touch icon when the special meter is full to slow the action briefly.

## 4. Create-a-Skater

Tie this into the same character-creator tooling used for ICW's create-a-character (face wrap maker, editable
stats) rather than building a separate skater creator. Stats to expose: Rail Balance, Lip Balance, Manual
Balance, Hang Time, Switch, Speed, Ollie height.

## 5. Content checklist (from the owner's own spec)

- [ ] Title screen: Satriale's exterior, Tony eating a sandwich, footer reads **NOTAREAL GAME STUDIO 2026**
      (not a fan-parody label), the owner's own logo art.
- [ ] Intro cinematic / storyboard: pool-rim grind with ducks → Bada Bing door crash → stage kickflip →
      Satriale's title card.
- [ ] Music: Sopranos-theme MIDI on intro, Goldfinger "Superman" MIDI on the menu, plus the two other specified
      MIDIs playing during levels.
- [ ] Full Tony Hawk-style moveset per the system above, not a cut-down version.
- [ ] Solo/personal build: no online/Wi-Fi features, no multiplayer.

## 6. Where to start

1. Pull the current DS skate engine; confirm whether it is the ICW 3D engine or a placeholder.
2. Implement the three balance meters + manual + revert first.
3. Add the special meter and ONE touch-screen special-trick method (tap icon first).
4. Wire in Create-a-Skater using the existing ICW character tool.
5. Build the content checklist last, once the engine plays right.
6. Test every item by actually clicking through it before reporting done.
7. Document every problem hit and its fix.

## 7. Sources the owner's plan used

- Tony Hawk's American Sk8land — GameSpot, IGN, Nintendo World Report reviews (2005)
- Tony Hawk's Downhill Jam DS — Nintendo World Report preview + interview with Vicarious Visions designer
  Kenny Johnson (2006)
- Tony Hawk's Proving Ground DS — GameSpot, Nintendo World Report, Pocket Gamer reviews (2007)
- Series mechanics (manual, revert, balance meters, special meter) — GiantBomb, StrategyWiki, GameSpot

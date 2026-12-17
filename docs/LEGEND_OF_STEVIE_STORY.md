# Legend Of Stevie — the story bible

This is what the game says, and what it must never say. The ROM is the truth; this page is the intent behind it.

## 1. The two children

| | Stevie | Ash |
| --- | --- | --- |
| Who | a tan white woman, red hair, deep red tunic | her brother, same skin tone, dark brown hair, dark green tunic |
| Role | the legend the game is named for | the character the player starts as |
| In the ROM | `hero = 1`, hair `RGB15(31,10,4)`, long hair down the back | `hero = 0`, hair `RGB15(12,8,5)` |
| Missions | four, and they unlock only after Ash's four | four, and they open the game |

They share one skin tone: `RGB15(26, 20, 14)`. Only the hair and the clothes tell them apart, and that is the point —
brother and sister, not two unrelated designs.

## 2. Old Man Steve

Steve is the old man who talks to Ash at the start. He is their father. **The game never says so.** He is never
called father, dad or papa, in any line, anywhere. The hints are habits and coincidences:

- He says Ash holds the sword the way he taught him, before Ash could read.
- He says he was always closer than Ash thought.
- He says he left the fire and the coat, and the game shows them where he sat.
- He says Stevie has his jaw and Ash has his temper.
- He says he never said the thing they wanted, not then.
- He leaves a letter: *for my girl, when she is ready*.

The letter is the loudest hint in the game, and it still does not say the word.

**The mother is never mentioned.** Not once, not by Steve, not by a prop, not by a message, not by the letter. That
absence is a rule, not an oversight: do not add her without the owner's word.

## 3. What happens, in order

1. **Ash plays.** The panel says the next mission: open the chest, clear the shrine, climb the tower, put down one of
   each foe. These four are read from the world's own flags, so they cannot drift from the play state.
2. **All four done.** Steve is back, and you can see through him. Stevie becomes playable: the last row of the tune page
   is `HERO 0 ASH 1 STEVIE`. The message reads `STEVE IS BACK. STEVIE CAN WALK HERE NOW`.
3. **Stevie plays.** Her four missions are finds, and each one is a piece of him: the lantern he sat with, the coat he
   left at the fire, the letter at the tower, and finally the walk back to him to say she found them.
4. **Stevie's four done.** Steve has nothing left to say but love. The hint lines stop and the affirmations start:
   *you were always enough*, *I am proud of who you became*, *nothing you do could lose my love*, *you are my child,
   always*, *I love you. I should have said so.*

## 4. The ghost

- He is drawn in his own polygon batch at `POLY_ALPHA(13)`, so he is partly transparent, and he bobs on
  `sinf(frames * 0.06f)`, so he never stands like a solid thing.
- He stands near the spawn at (8, 16) and is a **level-page marker** (21), so he can be moved and tested live.
- Within 3.5 m his dialogue takes the bottom of the panel. `A` turns the page; walking away gives `A` back to the sword.
- Stage 1 is the hints. Stage 2 is the affirmations. There is no third stage and no line that names him father.

## 5. In the save

`STV4` carries the story in `story[26]`: the hero, both unlock flags, both mission lists, the three kills that make
Ash's fourth mission, the three finds, the ghost and his stage, and the three tokens' places. Playing on the cartridge
keeps the story the same way it keeps the layout. Since the `SLT5` slots (2026-12-15), the slot record adds the
memory mask (byte 17), the guardian bits (byte 80), the Greenwild Grove rune bits (byte 81) and the Sunken Desert
rune bits (byte 84); an old slot reads them as zero.

## 7. The guardian dungeons and the eight memories (2026-12-15)

- **Greenwild Grove** is the first corrupted guardian's dungeon, on the north-east plateau. Restoring the Forest
  Guardian gives a heart and wakes memory 6 (`MEMORY: THE FOUR GUARDIANS FELL`); it is the first guardian of the four
  in the handoff.
- **Sunken Desert** is the second, on the south-west plateau. It reuses the grove's rooms, rune gates and boss
  structure with a sandstone look. Restoring the Desert Guardian gives a heart and heals Ash, and sets guardian
  bit 1; it wakes no memory (the eight memories stay with the grove and the plateau). Both guardians share the
  `GUARDIANS x/4` count on the STORY page; the Desert Guardian waits after the Forest Guardian in the mission line.
- **Eight memories** come from the handoff's Chapter 3 list and keep its order: the children in the fields, Stevie
  calling the light, Ash's promise, the royal family preparing, Stevie waking the light, the guardians falling, the
  capital burning, and Stevie saving Ash and holding the dark. Seven are glowing wisps on the plateau; the sixth is
  the guardian's reward. Each prints its line when collected and the latest line is shown on the STORY page.
- The story rules above still hold: the guardian and memories add no line naming Steve as father and never mention
  the siblings' mother.

## 6. Seen in DeSmuME

| What | Shot |
| --- | --- |
| Stevie on the road: red hair, red tunic, and Steve half there beside her | `shots/stevie3d_stevie.png` |
| Steve's hints to Ash: `I WAS CLOSER THAN YOU THOUGHT` | `shots/stevie3d_steve_hint.png` |
| Steve after Stevie's four: `I AM PROUD OF WHO YOU BECAME` | `shots/stevie3d_steve_love.png` |
| The missions page: Ash's four open, Stevie locked, `STEVE: GONE` | `shots/stevie3d_missions.png` |
| The panel's objective line: `NEXT: OPEN THE CHEST` | `shots/stevie3d_next.png` |
| Opening cutscene page 1 over the plateau | `shots/stevie3d_intro_plateau.png` |
| Opening cutscene page 4 with Old Man Steve's face | `shots/stevie3d_intro_steve.png` |
| Opening cutscene controls page | `shots/stevie3d_intro_controls.png` |
| Midpoint cutscene: `THE HOLLOW KING WAKES` | `shots/stevie3d_cut_midpoint.png` |
| Ending card with gold frame and dimmed title art | `shots/story_ending.png` |
| Gold goal arrow and distance on the inventory page | `shots/stevie3d_goal_arrow.png` |

Not seen: the live unlock (playing Ash's four in one run needs the chest, the shrine, the tower and all three foes),
and the story after a power-off, because the emulator still reports no save chip.

## 7. Cutscenes and guidance (WP-7.147)

The story is now told in scenes, not only in the talk line and the story page. The words and faces stay editable in
`ds/engine/stevie3d/source/story_data.h` (`STORY_INTRO_HEAD`, `STORY_INTRO`, `STORY_INTRO_FACE`, `STORY_MID_HEAD`,
`STORY_MID`).

- **Opening cutscene** (6 pages, on a new game only, when `SF_INTRO` is clear; a loaded slot skips it): THE PLATEAU
  (the world and the Hollow King's shadow), THE HOLLOW KING (who he is and what he wants), ASH AND STEVIE (Ash's
  sister's light and the promise), FIND OLD MAN STEVE (with Old Man Steve's face and where he stands on the path),
  YOUR QUEST (four missions, the slate, the Hollow King) and CONTROLS (move, A sword, B talk/open, X run, Y shield,
  L/R camera, SELECT pages, START pause, A/tap pages in scenes).
- **Midpoint cutscene** (2 pages, when Ash's four missions finish and `SF_MIDPOINT` first sets): THE HOLLOW KING WAKES
  and THE GUARDIANS FELL. It plays once; then the sky darkens and the boss waits at the north ring.
- **Ending**: the five ending pages use the same dimmed title art, gold frame, page counter and THE PLATEAU
  REMEMBERS footer as the cutscenes.
- **Playing a scene**: the world and Ash hold still while the camera slowly orbits the plateau; the bottom screen is
  a full-screen card (dimmed plateau art, gold-framed dark panel, heading, wrapped text, optional pixel face, page
  dots). A, RIGHT or a tap turns the page; B, START or SELECT skips. `draw_cutscene()` draws the card and `step()`
  handles the input before gameplay.
- **Guidance**: before the Anbernic Slate is owned and while Stevie's part has not begun, the bottom NEXT line reads
  `NEXT: TALK TO OLD MAN STEVE`, the gold beacon and map marker point at Old Man Steve `(2, 16)`, and the inventory
  page shows a camera-relative gold arrow with the distance in metres at the right of that line. After the slate the
  goal moves to the first chest `(4, 11)` and then follows the existing mission chain. The hint line under the
  messages reads e.g. `TALK TO OLD MAN STEVE: PRESS A`.

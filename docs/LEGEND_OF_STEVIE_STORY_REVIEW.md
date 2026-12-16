# Legend of Stevie: Zelda storyline structure review and eight story improvements

Added 2026-12-16 (WP-7.136). This is a comparison of the storyline structure of the main Zelda games with what
Legend of Stevie had before this work package, followed by the eight improvements that are now in the ROM.

## 1. How the main Zelda games are built

Most Zelda stories use the same four-beat shape: a **call to adventure**, a **set of rising trials**, a **midpoint
twist that changes the goal**, and a **final confrontation plus a quiet resolution**. The details change, but the
shape repeats.

| Game | Call / opening | Rising trials | Midpoint twist | Finale / resolution |
| --- | --- | --- | --- | --- |
| The Legend of Zelda (1986) | Old man gives a sword; no long intro | Explore, collect Triforce pieces | Ganon's lair is hidden until the pieces are found | Ganon falls; Zelda is rescued; peace |
| Zelda II: The Adventure of Link | Sleeping Zelda; go to the North Palace | Six palaces, crystals, towns | Great Palace appears after the crystals | Dark Link; Zelda wakes |
| A Link to the Past | Rescue Zelda; three pendants | Eastern Palace, Desert Palace, Tower of Hera | Agahnim sends Link to the Dark World; seven maidens | Ganon; the Triforce restores Hyrule |
| Link's Awakening | Shipwrecked on Koholint | Eight Instruments of the Sirens | The island is a dream; the Nightmares wake | The Wind Fish wakes; the island fades |
| Ocarina of Time | Deku Tree; three Spiritual Stones | Three dungeons, then the Master Sword | Seven years pass; Ganondorf rules; six sages | Ganon; Link returns to his childhood |
| Majora's Mask | Skull Kid steals the mask; three days | Four giants, four temples | The moon will fall in three days; Majora is the mask | Majora falls; the giants stop the moon; dawn |
| Oracle of Ages / Seasons | Din/Nayru taken; two linked lands | Eight dungeons in each game | Linked game reveals Twinrova's plan | Ganon; the seasons/ages are restored |
| Four Swords / Four Swords Adventures | Vaati takes Zelda / the maidens | Four Links, stages and seals | Vaati's tower and the dark mirror | Vaati falls; Zelda and the land are freed |
| The Wind Waker | Aryll is taken; three pearls | Forsaken Fortress, Dragon Roost, Forest Haven, Tower of the Gods | Ganondorf is back; Hyrule is under the sea | Ganondorf; the King's wish; a new sea |
| The Minish Cap | Ezlo is a cap; Vaati | Four elements, four dungeons | Vaati takes the castle and the light force | Vaati falls; Ezlo and Zelda are restored |
| Twilight Princess | Ordon children taken; Twilight | Three Fused Shadows; Master Sword | Zant is a pawn; Ganondorf is the real threat | Ganondorf; Midna's true form; peace |
| Phantom Hourglass | Tetra is taken; Bellum | Temple of the Ocean King, three spirits | Bellum is the cause; the Ocean King's power | Bellum falls; the ship sails on |
| Spirit Tracks | Tower of Spirits; Zelda's body is lost | Four realms, rails, temples | Malladus is being revived by Cole | Malladus falls; Zelda returns; the tracks sing |
| Skyward Sword | Zelda falls; Link gets the sailcloth | Three flames, three dungeons | Zelda is sealed in the past; Ghirahim is a pawn | Demise; the Master Sword; the cycle begins |
| A Link Between Worlds | Link becomes a hero; Ravio's items | Three pendants, seven sages | Lorule is a mirror world; Yuga merges with Ganon | Yuga/Ganon falls; Lorule's Triforce is restored |
| Tri Force Heroes | The kingdom needs a hero | Drablands, three Links | Lady Maud is the cause | Maud is defeated; the curse lifts |
| Breath of the Wild | Great Plateau; Old Man; four Divine Beasts | Four regions, memories, Divine Beasts | Calamity Ganon has been waiting under the castle | Calamity Ganon; Dark Beast Ganon; peace |
| Tears of the Kingdom | Great Sky Island; four phenomena | Four regions, sages, secret stones | Ganondorf is the Demon King; Zelda's sacrifice | Demon King Ganondorf; the secret stone; restoration |
| Echoes of Wisdom | Zelda is the hero; rifts open | Three regions, rifts, Tri's power | Null is behind the rifts | Null falls; Hyrule is restored |

Spin-offs (Hyrule Warriors, Cadence of Hyrule, the Tingle games) use the same cast but not this structure, so they
are not counted here.

## 2. What Legend of Stevie had before WP-7.136

Legend of Stevie had a strong **personal** story: Ash and Stevie are siblings, Old Man Steve never says he is their
father, and the ghost of Stevie only says love after her four finds. It also had a lot of **systems**: four shrines,
a tower, three enemy kinds, three guardians, eight memories, three camps, eight region tokens, cooking, chemistry,
the look system and the TUNE page.

The structural gaps against the Zelda pattern were clear:

1. **No main villain or threat.** The Hollow King did not exist. The player had no reason to restore the guardians
   beyond the mission list.
2. **No act structure.** The game had missions, but no visible beginning, middle and end.
3. **No call to adventure.** The game started with Old Man Steve's slate line; there was no opening story card.
4. **No midpoint twist.** Finishing Ash's four missions unlocked Stevie, but nothing changed in the world or the
   goal.
5. **No final boss and no ending.** The last guardian was the end of the content; there was no climax or resolution.
6. **Thin mentor/ghost arc.** Old Man Steve had six lines and the ghost had six hints; neither changed with the
   story's progress.
7. **Systems were not tied to the story.** Camps, shrines, regions, tokens, cooking and chemistry were optional
   side content; the main mission list did not mention most of them.
8. **No post-game or saved story state.** A finished run looked the same as an unfinished one on the slot card, and
   the story flags were not saved.

## 3. The eight story improvements (all implemented)

1. **Main villain and threat: THE HOLLOW KING.** `source/story_data.h` names the villain and places him in the
   north ring at `(0, -60)`. The plateau is drained by him; the sky darkens while he is awake. He has a 3D model
   (dark robe, gold crown, red eyes, blight ring), a health bar on the bottom screen, a chase/wind-up/recover
   attack loop and a sword hit reaction.
2. **Four-act structure and act display.** `STORY_ACT[4]` is `ACT 1: THE CALL`, `ACT 2: THE HOLLOW RISES`,
   `ACT 3: THE HOLLOW KING`, `ACT 4: PEACE`. The STORY page shows the current act, the villain and his state.
3. **Opening call-to-adventure card.** A three-line card (`STORY_INTRO[3]`) appears at the start of a new game,
   auto-fades after seven seconds, sets the intro flag, and never blocks movement or the talk box.
4. **Midpoint twist.** When Ash finishes his four missions, Stevie unlocks, the Hollow King wakes, the sky darkens
   and the message `THE HOLLOW KING WAKES - THE SKY DARKENS` appears. The midpoint flag and the awake flag save.
5. **Final boss and ending sequence.** The Hollow King waits in the north ring, wakes when Ash comes within 14 m,
   fights with a slam attack and falls to the sword. His defeat starts a five-page ending (`STORY_ENDING[5]`) that
   advances with A or a tap, then returns to play in a peaceful post-game.
6. **Deeper Old Man Steve and ghost Stevie arc.** Old Man Steve now has eight lines that name the Hollow King, the
   shrines, the tower, the camps, the horse, the guardians and the north ring. Ghost Stevie has eight hints that
   include the Hollow King and the guardians, then her five love lines. The talk box still shows the pixel faces.
7. **Existing systems tied to the story.** The mission list now continues past the guardians: find the eight region
   tokens, help Stevie remember, then face the Hollow King at the north ring. The gold objective beacon and map
   marker point at the next token, Stevie or the Hollow King. Camps, shrines, tokens, cooking and chemistry keep
   their own pages and rewards, and the story page counts guardians, memories and tokens together.
8. **Post-game, epilogue and saved story flags.** After the ending the STORY page reads `ACT 4: PEACE` and the
   mission line says the plateau is at peace. Story flags (intro, midpoint, awake, defeated, ending) save in the
   upper bits of `maxhp`/`hp` under the new `SLT6` slot magic; old `SLT5` saves still load and get the midpoint
   flags if Stevie was already unlocked. The slot card shows `PEACE` for a finished run. The two boss numbers are
   live TUNE rows 81 and 82 (`HOLLOW KING HP`, `HOLLOW KING DAMAGE`) and save in the slot.

## 4. Checks and limits

- `ds/engine/stevie3d/story_check.py` passes in DeSmuME: intro card timer and auto-fade, movement during the card,
  midpoint unlock and flags, boss defaults, boss damage, defeat, ending pages, `SLT6` save, `PEACE` slot card,
  reload of story flags and boss numbers.
- Shots: `shots/story_intro.png`, `story_midpoint.png`, `story_page.png`, `story_boss.png`, `story_ending.png`,
  `story_slots_peace.png`.
- Not verified: the RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves across power-off, and a full
  hand-played run from new game to ending. The build is still a vertical slice / prototype.

# Breath of the Wild, adapted to Legend Of Stevie

Added 2026-12-14. The owner asked for detailed research on *The Legend of Zelda: Breath of the Wild* and for an
adaptation of it to *Legend Of Stevie*. This file is the research, the mapping from each BoTW system to this game and
its DS engine (`ds/engine/stevie3d`), and what is actually in the ROM now.

**Status note (2026-12-23):** this file is the original Handoff 01 research and system mapping for BoTW in
Legend of Stevie. The **single source of truth** for the Handoff 02 v2 build status, every WP-7.12x..WP-7.16x slice
and the open gaps is `docs/LEGEND_OF_STEVIE_BOTW2.md`. If the two disagree, BOTW2.md is current.

## 1. What BoTW does, in its own terms

Sources: GDC 2017 talks and the design write-ups summarised below (GamesIndustry.biz, gamedeveloper.com, the Theseus
open-world case study, Zelda Wiki and the game-mechanics notes).

| System | The rule in BoTW | Why it matters |
| --- | --- | --- |
| Stamina | One green wheel governs sprint, climb, glide, swim and charged attacks. Climbing drains **only while moving up**, and stops when Link holds still on a wall. A climb-jump costs about a quarter of a wheel. | It is the only thing that limits "climb anything". It turns terrain into a cost, not a wall. |
| Climbing | Almost every surface can be climbed, so the world has no invisible walls. The camera and stamina make it risky. | Removes the gating of older Zeldas; the player picks the route. |
| Gliding | The paraglider is the fastest way down and across; it drains slowly and loses height. It also softens fall damage. | Rewards height, so the towers and peaks are worth reaching. |
| Weather | Rain makes hands slip about once a second while climbing, so a wet wall cannot be climbed high. Cold drains hearts unless Link is warm. Lightning strikes metal. | Makes the same route different from one hour to the next, and makes a fire or warm clothes a real goal. |
| Shrines | About 120 small puzzle dungeons, each roughly **10 minutes** by design (the director sized them against the 60 km² field). Each gives a **Spirit Orb** and becomes a teleport point. | A dense, short reward loop that never pulls the player out of the open world for long. |
| Spirit Orbs | **Four orbs = one upgrade**: a heart container or a fifth of a stamina wheel, chosen at a Goddess Statue. 120 orbs in the base game. | The player chooses what kind of stronger they become. |
| Towers | One per region. Climbing one reveals that region's **map** (terrain only, no points of interest), gives a teleport point and a high vantage. Map markers only appear after the player visits a place. | Turns "where am I going" into the core activity, and makes the tower a landmark visible from far away. |
| Cooking | A pot turns materials into meals: *energizing* refills the stamina wheel, *enduring* adds temporary yellow stamina, plus attack, defence, heat and cold effects. Base effect duration is 30 s per ingredient. | A reason to collect and to return to a fire; the pot is a safe point. |
| Weapon durability | Weapons break after a number of hits. The designers' stated reasons: make the player think about when to use a good weapon, and push them into enemy camps for replacements. | Forces improvisation instead of one best weapon. |
| Emergent systems | Fire, water, wind, metal and electricity interact (fire spreads, rain puts it out, metal attracts lightning). | The same rules answer many situations, which is what makes the world feel alive. |
| Macro loop | Open map → see a shrine, tower or peak → travel (weather and stamina decide the route) → fight or sneak → cook → clear a shrine → trade orbs → climb a tower → more map. | Every system feeds the next, and none of them needs a story beat. |

The loop is the lesson: a small number of rules (stamina, height, weather, fire, a short challenge, a permanent
upgrade, a map) that keep producing goals.

## 2. The mapping to Legend Of Stevie

The plateau is 384 × 384 m, one screen is 256 × 192, the ROM is 129 KB and the vertex budget is 614,400 per second.
So the numbers shrink; the rules do not need to.

| BoTW | Stevie now | Where |
| --- | --- | --- |
| Stamina wheel | One stamina bar (100). Climbing and gliding drain it; it refills on flat ground. | `step()` in `source/main.c` |
| Climb anything | Steep ground is climbed automatically, slower and for stamina. No invisible walls. | `gslope()`, `step()` |
| Paraglider | `Y` in the air: slow fall, stamina drain. | `step()` |
| Shrine + Spirit Orb | **Four shrines** (Plateau, Grove, Ridge, East): stand on a pad, it clears and gives **+25 maximum stamina**; the Anbernic Slate lists all four. | `shrine[4]`, `landmarks_update()` |
| Tower reveal | **One tower**: standing at its base spends 40 stamina and reveals the map on the panel. | `tower`, `landmarks_update()`, `hud()` |
| Cooking pot | **One campfire**: within 3.2 m it cooks a meal that heals 25 and refills stamina, once every 20 s. | `fire`, `landmarks_update()` |
| Cold region | Above **30 m** the cold bites for 4 health every 3 s, unless Ash is at the fire. | `landmarks_update()` |
| Weapon durability | The sword carries 30 points of wear and breaks; the chest replaces it. | already in the ROM |
| Short challenge, permanent reward | The shrine and the tower are the first two; the chest (+25 health) was the first. | — |
| Map with known places | The panel map shows streamed sectors, and the whole grid once the tower is up. | `hud()` |

### What each one teaches, as in BoTW

- The **stamina reward** makes the shrine worth the walk, and it is the only permanent upgrade in the ROM so far.
- The **tower's 40-stamina price** is the "climb" without climbable geometry: it spends the same resource that the
  high ground needs, so a player who arrives tired must rest first.
- The **fire** gives the high ground a cost and a remedy, exactly as a cooking pot does in a cold region.
- The **cold band** is placed on the northern ridge and the eastern rise, which are the two places the heightfield
  climbs, so the rule follows the terrain and not a scripted border.
- All three are **markers on the level page**, so a player can move the shrine, the fire and the tower and test the
  loop without a rebuild. That is the studio's no-code rule applied to level design.

## 3. What is in the ROM, and what a next slice would add

In the ROM now (2026-12-14): the shrine, the tower, the campfire, the cold band, the map reveal, the three landmarks
on the level page and in the save record.

Next, in BoTW's order of value:

1. **More shrines, one rule each.** The next three could be a glide gap (must glide to a pad), a timed pad (reach it
   before a counter ends) and a fight pad (clear the enemies near it). Each is one trigger and one reward.
2. **A choice at the reward.** BoTW lets the player take a heart or a stamina vessel. Stevie could ask at the shrine:
   +25 stamina or +25 maximum health, with the pad choosing. The save already carries both numbers.
3. **Rain.** A weather cycle that makes steep ground slippery for a few minutes (climb speed down, stamina drain up).
   The sky colour already follows the clock, so the sky and the rain can share one state.
4. **Cooking with materials.** One ingredient pickup (a herb) and a meal that gives a temporary stamina buffer, which
   is BoTW's *enduring* meal. The page can hold the recipe and the buff length.
5. **Map markers found by visiting.** A place is drawn on the map only after Ash comes within 15 m of it, which is
   BoTW's rule and makes the tower reveal meaningful rather than total.
6. **A second weapon that breaks.** BoTW's durability exists so the player improvises; a spear (longer reach, fewer
   points) beside the sword would show the same tension.

What not to copy: a 60 km² field, 120 shrines, a physics sandbox with fire propagation, or a 30-hour story. The DS has
4 MB of RAM and no physics engine; the value here is the rule set, not the scale.


**Update 2026-12-15:** four shrines now exist and each gives +25 stamina; the Anbernic Slate shrine page lists them
from the start (CLEARED/OPEN with distance and direction) and the explored-sector map is a separate tab. The old
single-shrine `SV` record migrates to slot 1. Map markers are drawn from explored sectors rather than the tower alone;
finishing the tower still reveals the whole map.

**Update 2026-12-15 (2) — the first guardian dungeon and the memories:** Greenwild Grove is a walk-in dungeon on the
north-east plateau: two gated rooms with three rune stones struck by the sword, then the Forest Guardian boss in its
room. Restoring it sets a guardian flag, gives a +25 maximum-health heart (the first health upgrade outside the chest),
and wakes one of eight collectible Stevie memories; the other seven are glowing wisps found by walking to them. That
is the handoff's Chapter 2 guardian beat and Chapter 3 memory beat in miniature: the dungeon is entered from the open
world (no level-select), the puzzle is environmental (rune switches open gates), the boss is tunable on the TUNE page
(`FOREST GUARDIAN HP`, `FOREST GUARDIAN DAMAGE`), and the flags live in the save slot and the STORY page. Seen in
DeSmuME: gates block until their runes are lit, the guardian wakes and hurts Ash, 15 sword hits restore it, a memory
is collected and the slot reload keeps both.

**Update 2026-12-15 (3) — the second guardian dungeon:** the Sunken Desert sits on the south-west plateau
(x -140..-100, z 88..132, entrance about (-120, 134)) and reuses the Greenwild Grove structure through a shared
two-dungeon table: sandstone walls and floor, sand ridges, flanking step pyramids, three sword-lit runes and two
gates, then the Desert Guardian boss (320 HP, 20 damage default, tunable on rows 63-64 of the TUNE page). Restoring
it sets guardian bit 1, gives +25 maximum HP and a full heal, and wakes no memory. Progress splits the guardian reward
into 5 + 5 so the total stays 100. The map adds a DESERT marker, the shrine page lists both guardians, saved slots
keep byte 84 for the desert runes and settings keep the new numbers at bytes 218/220. Two more guardians and regions
from the handoff are not built yet.


## Handoff 02 v2 follow-up (2026-12-16)

See `docs/LEGEND_OF_STEVIE_BOTW2.md` for the Handoff 02 v2 status audit, the WP-7.128 look foundation (time/weather
presets, sky/sun/moon/clouds, manual distance haze, rain/pollen/lightning, wet climbing, TUNE rows 67-69, save bytes
86-91), WP-7.129 cooking (six named wild ingredients, six recipes in `cook_data.h`, campfire cooking with named
dishes, heal/stamina/heart/cold guard effects, regrow, the COOK cookbook tab and save bytes 92-95) and WP-7.130
elemental chemistry (five charge stones, fire/water/ice/lightning/wind sword statuses, the 6x6 reaction table in
`chem_data.h`, rain + lightning chain shock, wildfire and frozen solid, sword element saved in slot byte 15 bits
3-5), WP-7.131 shrine puzzles (three glyph stones around each pad in `shrine_data.h`, element-locked glyphs,
sealed pads, stamina vessels, glyph progress saved in spare slot bits, TUNE rows `SHRINE STAMINA +` and `SHRINE
GLYPHS NEEDED`), WP-7.132 enemy camps (three camps in `camp_data.h`, two linked guards each, tent, camp fire,
locked/cleared reward chest for +20 max HP, camp flags saved in spare slot bits) and WP-7.133 regions/tokens/spin
(eight named regions and one token each in `region_data.h`, discovery banners, map readout, 360-degree spin attack
unlocked by all eight tokens, regions/tokens saved in slot bytes 19 and 25), and WP-7.134 TUNE rows for the new
content (cook time, regrow time, dish cap, five chemistry status timers, burn rate, shrine reward/glyph count and
camp reward, live on the TUNE page and saved in spare slot bits), and WP-7.135 pixel face art for Ash, Stevie and
Old Man Steve (16 x 16 editable faces in `face_data.h` on the title screen, slot cards and talk line, plus a hand-built
pixel reference sheet). That document also lists what is still open; the build remains a vertical slice, not a complete
game.

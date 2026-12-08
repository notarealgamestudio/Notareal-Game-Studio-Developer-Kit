# Moonlight Holler DS: parity with the original (7 Dec 2026)

Steve's direction: Moonlight Holler DS must have every attribute of the original Super Moonlight Holler, as a 3D one-for-one.

## What the original is (from the Game Boy build's own chat, 10 Nov 2026; the SNES source is NOT in this repo: snes/games/super_moonlight_holler is empty)
Rural Kentucky farm, top-down RPG view, chunky farmers, guinea pigs and chickens, 1-2 players sharing one farm.
- **Farm:** tools (hand, can, hoe, scythe, pickaxe; B cycles, A uses), crops (cucumbers, timothy hay, peppers, lettuce, corn for the chickens, moon peppers), watering, overnight growth, rain waters for free, energy bar, gold, clock, passing out at 2am.
- **Animals:** guinea pigs (varieties, wheek bubbles, happiness from cucumbers/lettuce/peppers/hay) and chickens fed corn; hutch with crossbreeding, rare windmill pigs, 24 random names (renameable), hutch pigs shown on the farm.
- **World:** farm, village (Hobbs' store buys/sells), lake (fishing), caves (stone, quartz, amber, glow caps, fossils, moon seeds, regrow daily), mine, windmill, barn that is a bunkhouse, living room with arcade machine (Dirt Road Brawler 2, 4 fighters) and air hockey.
- **Systems:** seasons and weather, skills, hearts and gifts, story choices, foraging, kitchen and jar, moods and aspirations, bulletin board / quest board, festivals (county fair, pig show), tool upgrades, hired crew (Daisy, Wendell) with moods and daily pay, START menu (Bag, Farm report, Crew, Bunkhouse, Breeding Book, Save, Sound), saves with Continue / New Game, Mamaw Pearl greets Rebecca by name.
- Design carry-over: the original's own known gaps (placeholder variety names, only 4 story questions, 6 fixed furniture pieces).

## What the DS build has now (ds/engine/moonlight3d, mh_core.h + main.c)
3D farm on the top screen, map/menus/inventory on the touch screen, touch keyboard naming, chests with drag-and-drop and trash, clock and daylight, 3 crops (turnip, pumpkin, carrot) with till/plant/water/harvest, shop (seeds, hay), selling bin, pets with feeding and daily gifts, NPCs and quests, the loan/bank story with deadline and extensions, saves (Continue / New Game), follow camera (added 7 Dec).

## Gap (nothing below exists on the DS yet)
Tools beyond hoe/can, the original's crops (cucumber, timothy hay, pepper, lettuce, corn, moon pepper), chickens, hutch and crossbreeding, pig names, seasons and weather, energy and passing out, lake and fishing, caves and mining, windmill, village store as its own area, crew and bunkhouse, hearts and gifts, story choices, kitchen, foraging, festivals, skills, tool upgrades, living room arcade (Dirt Road Brawler 2) and air hockey, 2-player co-op.

## Needs from Steve
The SNES Super Moonlight Holler ROM or source (or the chat it came from) so the port matches the SNES game rather than the GB one. Until then the list above (taken from the GB game) is the parity checklist. This is many sessions of work; build it in the order: crops/tools/energy -> animals and hutch -> village, lake, caves -> crew/hearts/seasons -> arcade, air hockey, 2P.

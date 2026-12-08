# Beginner script: blank to exported DS game (WP-3.4)

Goal: a person who has never used the studio makes a Somari Maker level, adds one rule, exports a Nintendo DS ROM and sees it run. Only **Maker mode** (the default) is used; the Advanced studio switch is never touched.

How this is checked: `ds/tests/beginner_script_e2e.py` follows steps 1 to 9 by clicking the real page (no scripting shortcuts) and then boots the exported ROM in DeSmuME. A person following the same steps (owner run, WP-3.5 follows on hardware) is still needed to judge whether the wording makes sense; write the result in `docs/SESSION_LOG.md`.

1. Open the studio. Press **New**.
2. In "What do you want to make?" type `a level maker like mario maker`. Pick **Somari Maker (2D level maker)**. Press **Next**.
3. Choose **Nintendo DS** (or **Help me choose**, which picks it). Press **Next**.
4. Read what the game can do; press **Looks good**, **Next**.
5. Type a name for the game and press **Create my game**, then **OK** on the "Your game is ready" message. You land on **Maker levels** with a flat level that already has a start (S) and a goal (G).
6. Pick **COIN** in Tiles, drag across the level to place a row of coins. Right-click erases.
7. Press **Check level**. It says the level looks playable.
8. Open the **Timeline** group, then **Logic**. Press **+ New rule** and in DO choose **Add to the score**, type 5. (Rule: level start → add score 5; blocks only, no code.) Old line: add a rule "level start → add score 5" (blocks only, no code).
9. Open **Game types → Maker levels** and press **Export Nintendo DS ROM**. The studio checks the file, saves the `.nds` and a build record (`.buildrecord.json`) and says it was not tested on hardware.
10. Press **Run + test it** (desktop program) or open the `.nds` in DeSmuME or melonDS: the menu shows your level in the first build slot; press Play.

Known limits (written down, not hidden): the in-game logic runs sounds, score and spawns only; the exported ROM has not been run on an RG DS Plus (WP-3.5); touch input in the built-in player needs the desktop program.

# Convenience Store: expansion notes (milestones 1-16)

The original game is still the core: the store sim, customers, the shoplifter, hunger and energy, Maya/Leo/Ray,
the gym, Steve's phone and Last Daydream V all work as before. This milestone adds the following on top of it.

## New in this milestone
- **Boot splash:** the Hindu Defense League recruitment poster (Shiva, saffron sunburst) shows before the start
  screen. It is a made-up in-game faction and runs on Game Boy Color only. Code: `src/lw/lw_splash.c`, art:
  `tools/hdl_splash_art.py`.
- **Moonlight Holler Farms in the store:** the right-hand shelves now hold Moonlight Holler produce. It sells for
  +$3, customers never haggle over it ("MH FRESH" / "MH SOLD") and it earns double rep.
- **Phone "TOWN" opens Lakewood:** a scrolling 80x64-metatile open world (1280x1024 px). It has American,
  Gravelly and Steilacoom lakes, I-5, the International District on South Tacoma Way, Towne Center, the clinic,
  the police station, the hospital, the mandir, the base fence, the park with the Moonlight Holler stand, and
  wandering pedestrians.
  - Walk out of the store's door and you're on the street. Walk into Lakewood Mart and you're back in the store
    sim. The Iron Lake Gym door leads into the existing gym.
  - Interiors: Sharma Spice, the clinic, the mandir and Mom's house.
  - In the world, START opens the phone (Steve, Last Daydream V, go to the store, stats). Phone apps opened from
    the world return you to the world.
- **Chapter 1 story** (`src/lw/lw_story.c`):
  1. Steve: Sharma Spice got robbed.
  2. Mr. Sharma: catch 3 shoplifters at your own store (uses the existing thief mechanic).
  3. Sharma pays $50 and sends Austin to the mandir.
  4. Pandit-ji: the Hindu Defense League is founded.

  Steve's phone hints follow the chapter. The Mirror Institute and Dr. Anand are set up for Chapter 2.

## New in milestone 2 (design doc v2, section 3: boot flow, menus, saving)
- **Boot order (Game Boy Color):** retroable credit, then the HDL poster, then the blue production card. The card
  has the neon QUICK MART sign building letter by letter, security cameras blinking in the corners, a red LIVE
  dot, and "NOBODY KNOWS WHO'S WATCHING PRODUCTIONS". It ends on the title screen. Any button skips.
- **Title screen:** the Quick Mart at night in the rain (from the cover panel), with a passing car. The title flips
  between CONVENIENCE STORE and a glitched THE SHOW NEVER ENDS every 8 seconds, and PRESS START blinks.
- **Main menu:** Continue / New session / Load session / Options.
- **Sessions:** three save slots in battery RAM. Each slot keeps A/B copies with a sequence number and checksum,
  so losing power mid-save can't wipe the last good Session.
  - Slots show chapter and play time.
  - Autosave runs at story steps; the HUD shows SAVED.
  - Sleeping in Austin's bed saves.
  - Code: `src/lw/lw_save.c`.
- **Pause menu (START):** works both in the store and in the world. It has Resume, Phone (Text Steve, Last
  Daydream V, Explore Town or Go to Quick Mart), Journal (current objective), Stats, Save session, Options and
  Quit to title. Saving only works at Session points: the store's back-office cot, or Austin's home.
- **Options:** text speed (typewriter: slow, normal, fast or instant), music on/off, sound on/off, erase a
  session.
- **Renames to match the doc:** Lakewood Mart is now QUICK MART. Saves are Sessions. The analyst is
  **Dr. Odile Vane**, an invented name and look for the character the story image calls Fernanda, because that's
  a real person.
- **Fixes found by the PC harness:** save checksums no longer depend on struct padding, and the music melody is
  copied to RAM because it lives in a switched bank.

## New in milestone 3: Chapter 1, "Going Into Analysis"
- **Chapter title cards** in the style of the story image's panel headers: "CHAPTER 1 / GOING INTO ANALYSIS /
  'I don't know what I'm doing anymore.'" All 13 titles and quotes are in `src/lw/lw_chapter.c`. Chapter 1
  opens the first time Austin steps outside.
- **Dr. Odile Vane's practice:** a new building on Bridgeport Way, on the south shore of Gravelly Lake, with a
  DR VANE sign. Inside are a couch, her armchair, bookshelves, and an eye painting captioned "CECI N'EST PAS MOI".
- **The first Session (panel 1):** "I don't know what I'm doing anymore." / "Good. Then we can begin."
  - Two branching choices: talk about the store, the dreams or nothing; then "Who are you when nobody is
    watching?" with three answers.
  - Answers move Reality and set flags (told her about the dreams, said someone's always watching).
  - She ends on "The gaze creates reality. You are already on television. Let's play."
  - The $200 fee: pay her, or owe her ("I always collect."). Debt is flagged for later chapters.
  - The couch is a Session point: the first Session saves, and you can also save there from the pause menu.
- **Reality meter** on the HUD (R bar, 0-99, starts at 70). Below 40, pedestrians' lines show up as script
  lines labelled "(LINE 4)". Messages now overlay the bars, so they can be up to 15 characters.
- Steve, the Journal and Mr. Sharma all follow the chapter. The Sharma/HDL arc unlocks after the first Session.
  It moves to Chapters 4-5 once Chapters 2-3 exist.

## New in milestone 4: Chapter 2, "It Gets Worse"
- **Nightmare (panel 2):** after the first Session, sleeping in Austin's bed plays three flickering red cards
  ("NIGHTMARES." / "PARANOIA." / "SCRIPTS I DON'T REMEMBER AGREEING TO."). Then the Chapter 2 card shows and
  Reality drops by 8.
- **The first hallucination:** the next time Austin walks into Quick Mart, the Last Daydream forest boss is
  standing behind the register.
  - It's a real Last Daydream battle in hallucination mode: "THIS IS NOT A GAME", RUN gives "THERE IS NO EXIT",
    and B can't leave.
  - Austin wakes on the store floor to a card: customers filming, a camera blinking red.
  - Winning or falling changes Reality and is remembered.
- **Reality effects:**
  - Below 50, the HUD flashes garbage ("$#?% &RE@L1TY") and people sometimes repeat the exact same line twice
    ("manufactured coincidences").
  - Below 40, their lines show as "(LINE 4)" scripts.
  - Below 35, the street palette flickers like a cheap TV set.
- **What restores Reality** (when it's under 70): sleep, Mom's food, the mandir, and Moonlight Holler produce
  (best produce, best for your head). Dr. Anand at the clinic is the honest helper: "Your brain is exhausted and
  scared, and that is treatable." That visit gives +8.
- **Session 2:** "Reality starts to feel like a low-budget TV show directed by someone who hates me."
  - Tell her about the store boss, lie, or ask who watches the cameras.
  - She gives homework: write down every coincidence. That's the setup for the Journal case board in Chapter 3.
  - The debt doubles to $400 if Austin didn't pay last time.
  - The Session ends Chapter 2 and moves the game to Chapter 3.
- **Chapter cards** now appear automatically whenever the chapter advances.
- Steve, the Journal and Dr. Anand all have Chapter 2 lines.
- Save format version 2. Sessions from older test builds are reset.

## New in milestone 5: Chapter 3, "The Conspiracy Revealed"
- **Clues around Lakewood** (Dr. Vane's homework: "write down every coincidence"):
  - SAME LINE TWICE: the first stranger Austin talks to repeats a line word for word.
  - WINDOWLESS VAN: parked on Steilacoom Blvd, engine running. It's a new parked-car actor.
  - CAMERA ON A POLE: across the street from Quick Mart, aimed at the door. It's a new metatile.
  - MELTDOWN VIDEO: found through Tinychat.
  - VANE'S LEDGER and THE STORE BOSS are pinned automatically from Chapters 1-2.
- **Tinychat** (Phone > Tinychat): the chat room from the story image ("room: schizo crew").
  - Names are coloured and messages arrive one by one.
  - watcher posts QUICKMART_MELTDOWN.mp4. ponyboy, grave, sickfuck22 and guest-666 argue about whether it was
    staged. triplord, Steve's handle, says "delete that. thats my boy".
  - Austin picks what to type, including [stopped broadcasting].
  - triplord's "for real tho. you good?": answering "no" brings Steve over and gives +5 Reality.
- **Case board** (Journal > Case board): pinned clues plus pull-string linking. The right pairs open leads:
  - camera + video: "Someone is filming me. On purpose."
  - same line + van: "It's casting."
  - ledger + video or boss: "Vane knew first."

  Wrong pairs cost Reality ("Everything connects if you stare long enough").
- **Cliffhanger:** two leads trigger "PAID ACTORS. MANUFACTURED COINCIDENCES." / "MY LIFE IS A LIVE BROADCAST." /
  "BUT WHY?" / "AND WHO'S WATCHING?". Then the choice:
  - Go it alone: Reality -5.
  - Tell Steve and the neighbors: Reality +4, and Steve remembers it.

  Either way, Chapter 4, "Factions Form", opens. The Sharma / HDL arc from milestone 1 is now Chapter 4's
  first storyline.

## New in milestone 6: Chapters 4-5, "Factions Form" and "The Factions"
- **Chapter 4:** the Sharma / HDL arc (catch 3 thieves for Mr. Sharma, then the mandir). Founding the Hindu
  Defense League gives HDL +20 rep. Then the TV-room cards from panel 4 play ("PEOPLE START CHOOSING SIDES." /
  "THEY DON'T KNOW THE WHOLE STORY." / "THEY JUST KNOW THEIR ROLE.") and Chapter 5 opens.
- **Chapter 5: faction contacts wait outside Quick Mart,** the neutral ground ("Nobody throws hands at the store").
  - **Teo (the Hierarchy):** the robbers hitting desi shops are "freelancers, bad for business". He offers to
    make them go away for a cut.
    - Deal: Hierarchy +, HDL -.
    - No deal: the reverse.
    - "Who sent you?": "Everybody sends me. That's how rank works."
  - **Harlan Price (Ledger Alliance):** "Information is the only inventory that never spoils."
    - Take his $100 (flagged as a loan: "the fine print is in the cameras").
    - Refuse.
    - Ask who owns the cameras: "Ask your analyst. She's a client."
    - Either way he leaves the **Island Club** black card ("You are on the list"). It shows up on Austin's desk
      afterward.
  - **Tinychat crew:** "we can make you trend, or make you disappear". Choices: I'm in / No thanks / Who runs
    this? triplord: "dont let them in ur head".
- **Faction reputation:** four tracks from -100 to +100 (HDL, Hierarchy, Ledger Alliance, Tinychat crew).
  Helping one faction costs half as much with its rival.
- **THE FACTIONS screen** (Journal > Factions, and the end of Chapter 5): each faction with its rep under
  "Everyone has an agenda. Nobody has the whole picture." Meeting all three contacts opens Chapter 6,
  "Deconstructing the Game" ("MISSION PASSED: SYSTEM REINFORCED.").
- Tinychat now scrolls with history. Long chapter titles wrap onto two lines.

## New in milestone 7: Chapter 6, "Deconstructing the Game" (the GTA layer)
Code: `src/lw/lw_gta.c`.
- **Traffic:** cars spawn just off-screen on lane metatiles, follow lane direction (right-hand traffic) and
  sometimes take right turns at intersections. They wait instead of driving into Austin on foot. Up to 4 at a
  time.
- **Driving:** press B next to a car to get in; B again gets out. The D-pad steers, and holding A floors it.
  - Cars are 32x16 sprites facing left/right and 16x32 facing up/down.
  - Austin's **blue pickup** waits on South Tacoma Way and stays where you leave it.
  - Taking a parked car = 1 star. Carjacking moving traffic = 2 stars. Running people over = hit and run.
  - Story vehicles like the van are locked.
- **Fights:** hold B and press A facing a pedestrian to punch them (1 star, 2 for a cop).
- **Watched stars (doc 7.1):** they show as "*N" on the HUD.
  - Crimes raise them. They fade every 10 seconds outdoors, faster indoors.
  - Entering Quick Mart (neutral ground) clears them.
  - At 1+ stars, pedestrians film you instead of answering.
  - At 2+ stars, cops come after you on foot (up to 3, faster at 4+ stars).
  - Caught on foot = **BUSTED. POLICING AS A GAME MECHANIC.** You lose a quarter of your cash and wake up
    outside Lakewood PD.
- **Missions:** a bobbing marker shows the target, and a Mission Passed card plays at the end.
  - Steve's **Moonlight Holler crate run:** take the pickup to Sharma Spice's lot. "MISSION PASSED / SYSTEM
    REINFORCED." +$50, HDL +5, and it unlocks the Script Layer.
  - Harlan Price's **envelope for Dr. Vane:** you start with 2 stars ("the police seem to have your
    description"). "MISSION PASSED / FOR WHOM?" +$80, Ledger +10. Getting busted fails it ("talk to Price
    again to retry").
- **Script Layer** (Phone > Script Layer ON/OFF): pedestrians' role cards show as their name in dialogue
  (STRANGER L4, BARISTA L2, LOVER, ENEMY, EXTRA). Each read costs 1 Reality.
- The actor table grew to 14 so traffic, cops, story characters and pedestrians fit together.

## New in milestone 8: Dani Holt, Austin's ex (Chapter 6 side story)
A fictional character with an invented name, look and backstory. She's waiting in the Towne Center lot in a
green jacket, using her own palette (the pandit's saffron palette is swapped back in inside the mandir). The
story beats: she lied to Austin for a whole year and had a boyfriend (Marcus) the entire time.
- **Talk to her:** Grab dinner? / Tell her off / Walk away. Telling her off gives "You weren't crazy. I need you
  to know that part." (+5 Reality, once).
- **Dinner date ($30):**
  - "TOWNE CENTER GRILL. Two plates. One candle. A lot of history." Ask why she lied, whether she's still with
    him, or let it go.
  - "Do you want to come back to mine?" If he goes with her: fade to "..." then "MORNING. Her side of the bed is
    cold." and her note ("I'm moving to Portland Friday. Don't call.").
  - If he calls it a night: a good goodbye.
  - Either way **she leaves the game**. No relationship.
- **Run her over** (she survives):
  - "You hit Dani." / LAKEWOOD MUNICIPAL COURT, vehicular assault, GUILTY / "She'll walk again. She won't look at
    you." / 40 HOURS COMMUNITY SERVICE, 6 MONTHS PROBATION / trash pickup on Steilacoom Blvd while everyone
    films.
  - Court fees take 20% of his cash. Hunger and energy drop and Reality takes -8. He wakes outside Lakewood PD.
  - **Probation** (45 minutes of play time, "P" on the HUD): every crime adds an extra Watched star, and stars
    fade at half speed.
  - **Women are 25% less friendly:** every fourth talk with Maya at the store earns no friendship ("COLD").
    This is permanent.
- Steve reacts to either outcome. Mid-scene cards now leave a dark backdrop behind the dialogue instead of a
  blank screen.
- Save format version 3.

## New in milestone 9: Chapter 7, "Atlanta"
- **Flights:** the Lakewood bus stop is the Link light rail to SeaTac (after Price's job). Cards: "SEATAC. GATE B9.
  A man across the aisle films the runway. Or you." / "WELCOME TO ATLANTA". Then the Chapter 7 card
  ("NEW STATE. SAME SCRIPT."). The first ticket is covered by Price's money; later ones cost $100 each way.
  The return flight leaves from the kiosk outside Hartsfield-Jackson.
- **Atlanta map** (80x64, its own outdoor map, same tileset):
  - the Downtown Connector down the middle
  - North Ave, Marietta, MLK and Peachtree
  - Midtown towers with the Ledger Alliance tower
  - the Annex, the movement compound, guarded
  - Westside houses (Hierarchy turf)
  - a downtown park with a Moonlight Holler stand ("Moonlight Holler ships to Atlanta too")
  - the airport along the south edge
  - Traffic, cops and Watched stars all work here too.
- **Interiors:**
  - **Quick Mart #2:** "Same layout. One shelf is wrong. The cameras came with me." Clerk Kemi. Still neutral
    ground.
  - **Hotel:** a Session point.
  - **The Lofts:** Rhett's place.
  - **The Basement:** the Tinychat crew's room behind a net cafe; grave is there in person.
- **Rhett Calloway** (fictionalised; no real name, school or religion attached): a classmate from Austin's
  college days back East who uses Austin's breakdown.
  - At Quick Mart #2: "I've been where you are." He offers his couch.
  - In the loft he takes Austin's phone (Phone menu: "Rhett has your phone"), isolates him ("Steve doesn't get
    you like I do"), and tells him who he is ("You're confused. I know what you really want.").
    Austin: "I can't tell anymore which thoughts are mine and which ones are his."
  - The TV shows the room from above. The desk holds a hard drive of footage of vulnerable people, one folder
    labelled AUSTIN, and an Island Club payment envelope.
  - The couch shows the single acknowledgment card, "Some things happened there I still don't have words for."
    Nothing is shown or described.
  - Getting the phone back opens triplord's DMs: "you been dark 3 days / where are you / send me your
    location".
  - Walking out: "I walked out. I didn't look back." / "You don't get to tell me who I am. Nobody gets to write
    that for me." Then the Last Daydream fight against **THE HOST**.
  - **Justice choice:**
    - Take the footage to APD: "RHETT CALLOWAY ARRESTED", Island Club account number found, +10 Reality.
    - Post it on Tinychat: he's exposed but disappears.
    - Give it to Teo's people: "You don't ask how."

  Then Chapter 8, "Interventions".

## New in milestone 16: open buildings, items, the card store, D&D and three arcade cabinets

- **Every building opens** except the police station. Houses share one interior (`MAP_HOUSE`), businesses one
  (`MAP_BIZ`), plus a gas station (`MAP_GAS`) and the card store (`MAP_CARDS`); `gs.place_tag` says which door
  you used, and the exit mat puts you back outside that door.
- **Residents** (lw_places.c) each have one unique item: given, sold, or traded for a Moonlight Holler cucumber.
  Items (lw_items.c): snacks, meals, MH cucumber seeds, fertilizer, cucumbers, body armour, pistol + ammo, C4,
  energy drinks, lotto tickets, card packs, the lucky d20, medkits, lockpicks, arcade tokens. Pause > Items & stats.
  Seeds go in Mom's planter at home (fertilizer doubles the crop and halves the wait); Sharma buys cucumbers.
  Armour soaks a hit from the cops, the pistol fires with B outdoors (stars go up), C4 opens the Ledger vault.
- **Cars:** walking up to one shows `B: DRIVE`.
- **Card store:** arcade cabinets any time; on Saturdays and Sundays Marcus runs D&D at the back table
  ("The Drowned Crown of Lake Steilacoom", 3 sessions, d20 rolls, Reality up). A game day is 6 real minutes.
- **Arcade cabinets** (one in every business, all three at the card store, $1 or a token; high scores saved):
  - *Space Force III* (lw_arcade_space.c): side-scrolling shooter with a capsule power meter
    (SPEED / DOUBLE / SHIELD) and the Belt Core boss each loop.
  - *Pillman* (lw_arcade_pill.c): maze chase with blue pills; four Narcs with their own chase styles.
  - *Viper Bros* (lw_arcade_viper.c): run-and-jump platformer, three stages, $ blocks, goons, the hot-link
    power-up (throw gold records). The goal is Viper's silver chainpiece: get to the money.
    Music: the supplied "Y'all Cowards Don't Even Smoke Crack" MIDI (music/viper.mid).
  - Art in tools/arcade_art.py, generated to gen_arc_*.h. Cabinets run in CGB double speed.
- **Gas stations** have a crane claw ($2) that wins snacks, sodas, tokens and plush.
- **Saves** are now version 5; version 4 saves are migrated in place on first boot (nothing is lost).
- **Compiler notes (SDCC 4.4):** a single constant-address SRAM store compiled to a write at 0x0000, and
  `set_sprite_prop()` with a variable sprite number computed a wrong address. Both are worked around
  (memcpy for the header byte; `arc_spr()` for cabinet sprites).

## New in milestone 15: real music, the ringing fix, and a way out of the store
- **Music from your MIDI files** (`music/*.mid`, converted by `tools/midi2gb.py` as part of `make_assets.py`):

  | Where | Song |
  |---|---|
  | HDL poster, production card, title screen (and Last Daydream fights) | `music/title.mid` (Niggaman_1) |
  | The store scene and the Quick Mart interiors (Lakewood and Atlanta) | `music/accepted.mid` |
  | The gym scene and the Iron Lake Gym interior | `music/file.mid` |
  | Everywhere else in the city | `music/coochie_getter.mid` |

  - **Voices:** three. The lead (highest note) is on pulse 2, a middle voice on pulse 1, and the bass (lowest
    note) on the wave channel.
  - **Cleanup:** notes shorter than 70 ms are dropped, since audio-to-MIDI conversions are full of ghost notes, and
    each voice is fitted to a range the channel plays cleanly.
  - **Size:** all four songs together are about 17 KB, one banked array per voice.
  - **Playback:** the player (`src/shared/sound.c`) runs from the VBlank interrupt, so music keeps time in menus,
    cards and dialogue. It only restarts a song when the place changes, and the Options music switch silences it.
  - **Changing a song:** replace a file in `music/` and run `make release` again.
- **The ringing:** `sound_effect()` set pulse 1 to full volume with no fade and no length limit, so the tone never
  stopped, and it played on every A press in the store. Both effects now fade out and have a length limit.
  Effects borrow pulse 1 from the music for a moment.
- **Leaving the store/gym scene:** before, the only way out was SELECT to TOWN on the phone, then B. Now walking
  off either end of the street (or down at the curb) takes you into Lakewood, and the HUD says TO CITY when the
  scene opens. The phone shortcut still works.
- **Two more SDCC 4.4 code-generation problems** were found on the real ROM and worked around:
  - The generated song table returned the bank through a pointer parameter, and the compiled return path jumped
    into the stack (invalid opcode at boot). It now uses a global (`music_voice_bank`).
  - The SRAM header fix from milestone 14 still stands.

## New in milestone 13: Chapters 11-12 and Region 3 (the game now plays start to finish)
- **Chapter 11, "Bitcoin Millionaires"** (`lw_ch11.c`). After "CECI N'EST PAS MOI", Harlan Price texts: "Everyone has
  Bitcoin money now... Old money is dead. This is new feudalism." He puts a **Wallet** on the phone (Apps) with one
  coin "on us".
  - **The coin price:** moves every 5 seconds of play, and drifts up if the Island Club likes you.
  - **Trading:** buy 1 or 5, or sell all. Cash still caps at $999 (the v1 store's limit), so wealth past that
    stays as coins.
  - **Pump on Tinychat:** +price, +1 star, -2 Reality. Needs Tinychat standing.
  - **Bitcoin millionaire:** reach $1000 net worth and the HUD flashes "MILLIONAIRE?".
  - **Session Four, "On Money"** (after your first trade): "Money is the purest jouissance... Enjoyment with the
    body taken out." / Marrow: a coin is "pure belief. A number everyone agrees to watch." Lacan made patients pay
    "so they'd know the cure costs something." Choose Cash out (+Reality), Hold, or Buy more (-Reality).
  - **Rewrite** unlocks and the chapter ends on "WEALTH IS THE POWER TO WRITE REALITY." Rewrite options: clear
    probation $300, erase the clips $200, buy a faction's loyalty $500. Every use adds 2 stars and costs 5 Reality.
- **Chapter 12, "Flows of Capital":** Wallet > Market war.
  - **Four faction stocks:** COOP (the HDL corner-store co-op), HIER (Teo's garages), LEDGR (Price), TINY (grave's
    coin).
  - **Three market days:** each day you pump one and dump one, with Tinychat reacting. Backed factions gain rep and
    dumped ones lose it.
  - **The winner holds the districts:** "CONTROL THE FLOW. CONTROL THE STORY."
  - **"THE BETS COME DUE"** for every tool you took at the map table:
    - Price's $300: pay, or default (-20 Ledger, +2 stars)
    - Teo's job: drive a package to the JBLM gate (the blacksite contractor thanks you later)
    - Ben's bet: whether you signed the studio contract (-10 or +5 Reality)
    - Samurai's: whether you stayed out of Ledger business
    - Tinychat's: they post you
  - **The van:** "A WHITE VAN. A HOOD. A LONG DRIVE SOUTH TO THE BASE." / "THE GATE AT JBLM OPENS LIKE IT KNOWS ME."
    Then Chapter 13.
- **Region 3, the blacksite:** a 24x18 map behind the JBLM fence (no name on any sign). A hangar with The Set
  inside, two bunkers, camera poles, and three contractors ("We don't have a name. We have a budget."). The base
  gate on Bridgeport in Lakewood now opens onto it from Chapter 12 on.
- **Changes elsewhere:**
  - The save version is now 4, adding the coin and market fields; older test saves reset.
  - Abraxas now says only "YOU WILL NEVER ESCAPE SAMSARA."

## New in milestone 12: the endgame (Chapter 10, the side stories, Chapter 13 and every ending)
The final chapters turn on the analysts' conversation about **jouissance**. All six endings from design doc v2 are
kept, and the three jouissance endings and the secret ending are folded into one choice-based finale.

- **Chapter 10, "The Gaze and the Scene"** (`lw_ch10.c`). Fly home. Dr. Vane's office wall slides away to reveal
  her studio and her partner, **Dr. Silas Marrow** (fictional): "I keep the cameras honest. Mostly I keep them on."
  - **The five Registers**, each a short paid-actor scene with a choice:
    - the Gaze: stare back or look away
    - the Other: an empty envelope
    - the Real: the tone that won't go into words, which calls back to the Atlanta card
    - the Symbolic: a contract with your name already typed on it
    - the Imaginary: a mirror with a crowned reflection
  - **Austin directs a scene:** camera, line, CUT. "It felt good. That's what scares me."
  - **Session Three, "On Jouissance":**
    - "Pleasure has a limit... jouissance is what happens when you keep going past it."
    - The symptom is enjoyed.
    - The superego's only command is "Enjoy!"
    - Marrow on surplus enjoyment ("Marx found surplus value in the factory. We find it in you.").
    - "Every faction is selling a way to do it... Which jouissance will you pay for?"
  - Then "CECI N'EST PAS MOI." and Chapter 11.
- **The Basquiat (hidden quest, `lw_side.c`).** From Chapter 10, Mr. Sharma mentions **Mrs. Okafor**, a widow in
  the last house on the north row. Her late husband Emeka swore a painting was a Basquiat ("No papers. Just a
  story."). A man with an island tie pin has offered $40,000. Emeka's wish was to burn it before it ends up in a
  rich man's vault.
  - The close-up is an **original** abstract canvas made for the game (`tools/end_art.py`), not a copy of any real
    work.
  - **Buy it** ($400, or have Price pay): the Island Club invitation, Ledger rep, and the throne ending opens.
  - **Burn it:** +10 Reality, Tinychat rep, the Ledger remembers, and Tear Down the Set opens.
  - Dr. Vane comments on whichever you chose.
- **Anjali Rao (fictional):** a public-health PhD candidate at UW Tacoma who runs a free clinic at the mandir.
  - Meeting 1, the temple: help with the clinic or ask about her research (stress and surveillance in shop owners).
  - Meeting 2, the Moonlight Holler stand: tell her the truth or keep it light.
  - Meeting 3, dinner at Mom's with her parents. Mr. Rao asks: "Do you take yours?"
  - If Austin ran Dani over, she has read about the court case and the first meeting goes cold.
- **Chapter 13, "The [PLACEHOLDER]"** (`lw_end.c`), on **the Set**, a new soundstage room with stage lights and a
  throne. The last Session, on jouissance: "Their goal was always to make you the [PLACEHOLDER]... Every road out
  of this room is a kind of jouissance. You don't get to choose whether you pay. Only what for." The menu only shows
  the roads this playthrough earned:

  | Choice | Ending | Opens if |
  |---|---|---|
  | Take the throne | **The [PLACEHOLDER] / System Reinforced**: figurehead of the Island Club. "I don't want to be the king. I want to be the whole game." | Basquiat bought, Price's credit, or Ledger rep 30+ |
  | Pass the bar | **The Law**: Austin becomes a lawyer and takes the HDL into politics (legal aid, a PAC, a council seat) | HDL rep 25+ or the actors recruited |
  | Marry Anjali | **The Family**: wedding at the mandir, two kids. "Love: giving what you don't have." | all three Anjali scenes |
  | Tear down set | **Tear Down the Set**: cameras dark, the Journal published, the store closes | Basquiat burned or actors exposed |
  | Walk out | **Disappearance**: Samurai's path | Vanish bet or the actors left alone |
  | Lie back down | **Analysis Complete**: Dr. Vane's path; recovery or surrender? | always |
  | Text Steve | **The Chat**: "already outside bro. been outside the whole time." | always |

  Every ending runs the doc's epilogue:
  - "TWO SHOVELS. ONE SHALLOW GRAVE OFF HIGHWAY 410. STEVE NEVER TALKS ABOUT IT." (off screen), then Steve on the
    doctors
  - the Tinychat room: "you good?" / "lol" / "no" / "but who is?"
  - "THE CITY IS MAD...", "THIS IS MY ANALYSIS. A GRAPHIC NOVEL. A CONFESSION. A WEAPON.", "TO BE CONTINUED..."
  - back to the title

  Endings seen are stored in the SRAM header (byte 9) for the Archive.
- **The secret ending:** with Reality under 20, the Set goes dark first: "THE LIGHTS GO OUT. ONE SPOTLIGHT."
  Then "GIVE UP?" ("Keep going" gives +10 Reality).
  - Giving up shows nothing of an act. There's a white flash, then **Abraxas** (the old gem-amulet figure: rooster
    head, serpent legs, whip and shield, original pixel art): "YOU WILL NEVER ESCAPE SAMSARA."
  - The Session is erased, "THE WHEEL TURNS. IT STARTS AGAIN.", a one-card real-world note (call or text 988 in
    the US), and the game boots back through the HDL poster to the title.
  - The 988 card is one line in `give_up()` if you'd rather cut it.
- **Engine:**
  - new maps ESTATE and SET, appended after Atlanta so older map ids keep their numbers (`IN_ATLANTA()` replaces
    `>= MAP_ATLANTA`)
  - `far_picture_load()` for full-screen pictures
  - `world_exit_to` and `SECTION_REBOOT`, so a scene can leave the world for the title or the boot sequence
  - "[" and "]" added to the font

## New in milestone 11: Chapter 9, "Paid Television Actors"
- **The Actor Detector:** at the end of Chapter 8, grave DMs Austin: "new app on your phone... it tells you who's
  acting. mostly."
  - The Phone now has an **Apps** submenu, since the tools no longer fit one menu: Script Layer, Detector,
    Vanish, Post a rumor.
  - With the Detector on, every stranger is scanned before they speak: "SUSPICION 64% / ROLE: BARISTA? /
    Repeated lines. Looping route. / THE DETECTOR CANNOT CONFIRM." The score comes from the stranger, the chapter,
    low Reality and Watched stars. Each scan costs 1 Reality.
- **Breaking the script:** after the line, choose Speak off-script, Ask who they are, or Let it go. The actor
  either glitches ("Rain again. Rain again. Must be a day ending in... ending in...") or falls out of role ("My
  kid's sick and I've been on my feet since five." / "Somebody pays me forty bucks to stand on this corner... Venmo.").
  The game never confirms who is acting, and both kinds of reaction come from a real person.
- **Atlanta strangers** now have their own lines (the Connector, Hartsfield, "Don't call it Hotlanta", the
  Westside lofts, the masked figure in the park).
- **The Extra** (a white mask and a grey hoodie):
  1. **The park:** "Do you know where we're supposed to stand? Nobody gave me any pages." / "Am I? I thought
     everyone was." Then "THE EXTRA WALKS OFF THE EDGE OF THE FRAME."
  2. **Quick Mart #2, at the wrong shelf:** "Are you the lead? You look like a lead." / "I run a store." /
     "That's what a lead would say." Kemi: never on any schedule.
  3. **The Basement**, watching the feeds.
- **grave's decision** (needs 3 scans, 1 broken script and both sightings). Cards: "THEY'RE EVERYWHERE.
  BARISTAS. STRANGERS. LOVERS. ENEMIES." / "...OR MAYBE THEY DO. DOES IT MATTER?"
  - **Expose them:** Tinychat +15, Ledger -10, +2 Watched, -6 Reality. The Extra: "...You put me on it too."
  - **Recruit them:** the actors become lookouts for every corner store (Sharma, the temple, "every uncle with a
    register"). HDL +10, Tinychat +5, costs $50. This grows Austin's protection network.
  - **Leave them be:** +8 Reality. The Extra takes off the mask: just a tired face, nobody you know.

  Then "SHE HIRES ACTORS TO PLAY THE THEMES. SOMEBODY IS DIRECTING THIS." and Chapter 10, "The Gaze and the
  Scene". Steve reacts to each choice later.

## New in milestone 10: Chapter 8, "Interventions"
- **Bank fix first:** `lw_story.c` had grown to about 19.6 KB of dialogue strings, more than one 16 KB ROM bank,
  so a real build would have failed. The story is now split into banked files:
  - `lw_story.c`: spawns, talk dispatch, objects and doors (4.3 KB of strings)
  - `lw_story_ch1.c`: Dr. Vane, Sharma, the pandit, Dr. Anand (5.0 KB)
  - `lw_story_ch6.c`: Teo, Price, Dani, the flights, Rhett (6.1 KB)
  - `lw_story_steve.c`: Steve's texts and the Journal for every chapter (5.2 KB)
  - `lw_ch8.c`: this chapter (6.1 KB)

  The files share talk ids and functions through `src/lw/story_int.h`. New chapters should each get their own file.
- **Getting there:** after the justice choice, Steve: "I called Ben. And Samurai's driving down from Nashville. They're
  in your hotel room on Peachtree." The Journal points to the hotel.
- **Ben:** Austin's old reading partner, the one who taught him Deleuze and Foucault. "There are no facts, only
  interpretations." "Power is production."
- **Samurai:** a big red-headed white guy from Nashville. The name is a nickname ("Involves a sword, a pawn shop,
  and a man in Murfreesboro I owe an apology."). He has an FBI contact and an Old Families contact who "eat at the
  same Cracker Barrel." His sprite is new: a heavyset 16x16 frame set (`BIG_*` in `lw_art.py`), with auburn
  hair and beard and a navy Titans shirt.
- **The map table** (the table in the hotel room, or talk to Ben): the card "THE MAP TABLE. THEY INTERVENE. NOT TO
  SAVE ME. TO PLACE THEIR BET."
- **The red string:** during the Rhett weeks Austin pinned a red string from Rhett's photo "to... everyone".
  - Austin: "It's all of them. They all knew."
  - Ben: "All of who, Austin? Say it out loud. Then listen to how it sounds." / "By some people's count, I'm
    'people like him.'" / "One man hurt you. A government is killing people. Both are real. Neither one is a whole
    people."
  - **Tear it down:** +8 Reality.
  - **Leave it up:** -6 Reality. Ben won't put his tool on the table, the board shows "RED STRING: EVERYONE", and
    the string can be cut later from the board menu ("Cut red string") or by asking Ben for the scissors.
- **Tools and bets:** five tools, at most three carried at once. Each bet's price tag shows in a new Journal page,
  "Bets". Handing a tool back breaks the bet: -10 rep with that faction, or -2 Reality for Ben's.

  | Tool | From | What it does | The bet / price |
  |---|---|---|---|
  | Interpretation | Ben | Script Layer role cards no longer cost Reality | You write your own lines; signing a faction script later costs 10 Reality |
  | Vanish | Samurai | Phone: Watched to 0 for $20 ("attachment") | Old Families: stay out of Ledger business; Ledger -8 |
  | Garage pass | Teo | Cars go faster | Hierarchy: you owe Teo a job in Chapter 12 |
  | Wallet credit | Harlan Price | +$150 now | Ledger: you become their face; $300 due in Chapter 12 |
  | Rumor app | grave (Tinychat) | Phone: -1 Watched star, -2 Reality | Tinychat: they can post you any time |
- **Samurai's lesson:** a gray Ledger sedan is outside. Walking out of the hotel gives 3 Watched stars ("LOSE THE
  SEDAN"). Lose them by waiting, ducking into Quick Mart #2, Vanish or a rumor. Busted means starting from the hotel
  again, and APD now drops you downtown instead of in Lakewood. Then: "MISSION PASSED / TAIL LOST. / FOR WHOM?",
  texts from both of them, "THEY GIVE ME TOOLS SO I CAN FIGHT IN THEIR GAME. OR MAYBE MY GAME.", +$40, an autosave,
  and the Chapter 9 card.

## Story plan decisions (from the design doc v2 review)
- Map: Washington (Lakewood, Tacoma, Seattle), then Atlanta, then the CIA blacksite, with The Set (the throne
  room) hidden inside the blacksite.
- Factions:
  - The Hindu Defense League keeps its name and the Shiva poster, as asked.
  - The Hierarchy is the street crew.
  - The Ledger Alliance is the finance/information syndicate (Wall Street to Treasury, media consolidation).
    It's a fictional syndicate with no ethnic or religious identity.
  - The Tinychat crew.
  - The Island Club is a fictional billionaire blackmail ring (hidden-camera tapes, flight logs). Its crimes are
    implied, never shown, and its vault links to the blacksite.
- Austin's spiral (Chapters 2-3): as Reality drops, his Journal draws red-string "connections" by itself, fed
  by Tinychat posts. The Script Layer shows where each one came from. It is never a faction you can visit and
  never confirmed by any NPC. No real people are attached to it, and no blood-libel imagery is used.
- The Sharma / HDL arc from milestone 1 moves to Chapters 4-5 once Chapters 1-3 are built.

## Capacity notes
- City tiles: 348 of 384 used (Lakewood + Atlanta share one tileset). Tacoma, Seattle and the blacksite should
  bring their own tilesets, loaded per city.
- Maps: 11.2 KB in one bank (`gen_maps.c`). The next city should go in its own bank file.

## Building (verified with GBDK-2020 4.3.0)
The original ROM had already filled bank 0, so the expansion uses MBC5 banking. Build with:

    make release TITLE=CONVENIENCE CART=0x1B EXTRA="-autobank -Wb-ext=.rel -Wm-yoA -Wm-ya1"

(0x1B = MBC5 + RAM + battery, 8 KB of battery RAM for the Sessions.) Files with `#pragma bank 255` are placed by
the linker. The Makefile itself is unchanged. The result is `build/game.gb`, a 256 KB Game Boy Color cartridge
(CGB-compatible header; on an original DMG it falls back to the v1 store game). Bank usage from `romusage`:
13 ROM banks, bank 0 at 88%, everything else packed by autobank.

**Fixes the first real build needed (milestone 14):**
- GBDK already defines `AT()`, so the map-position macro is now `MPOS()`.
- `sizeof(shadow_OAM)` is an incomplete type in GBDK; it's now 160.
- **SDCC 4.4 miscompiled the SRAM header write.** In the run of `SRAM[n] = ...` stores, the peephole pass dropped
  the address load for `SRAM[4]`, so the version byte overwrote the `R` of "CSTR". The header check then failed on
  every boot and wiped the Sessions. The header is now written from a table in a loop. A scan of the generated asm
  for the same pattern found no other case.
- **Cross-bank text in `st_choose()`.** It was a banked function in `lw_story.c`, but other banks passed it their
  menu strings, so on hardware it read garbage (seen on the "GIVE UP?" menu). It's now a macro that copies the
  strings into WRAM in the caller's bank. The PC harness can't catch this class of bug because it has no banks.
  A scan of the link map found no other cross-bank constant reads outside the bank-switching helpers.

**Testing the real ROM:** `tools/rom_test/gbrun.c` drives the binjgb emulator (github.com/binji/binjgb) with the
same scripts as the PC harness (`N btn`, `tap X`, `shot name`), and `tools/rom_test/savedit.py` edits a `.sav` to
jump to any chapter. Verified on the ROM:
- boot (HDL poster, production card, title)
- new Session, the store, Lakewood and Chapter 1
- saves surviving a power cycle (Continue)
- the Chapter 8 map table, the Basquiat close-up and burn
- the Set finale with an ending, the epilogue and the return to the title
- the secret ending: Abraxas, the erased Session and the reboot

## Tools
- `tools/make_assets.py` builds the store art as before, then runs `tools/lw_assets.py`.
- `tools/lw_assets.py` (with `lw_art.py`, `lw_map.py`) writes `src/lw/gen_*.c/.h` and previews in `build/`.
- `tools/bank_lint.py` flags code reading const data that lives in another ROM bank.
- `host/` is a PC test harness: a software GBC screen, scripted buttons and screenshots.
  - Build it with `host/build.sh out_binary`.
  - Run it with `./out_binary script.txt outdir`.
  - `LW_WARP="map x y [stage]"` jumps straight into the world for testing.
  - `LW_TEXT=3` sets instant text, and `LW_SRAM=file` keeps cartridge RAM between runs.
  - `LW_WARP` also takes `chapter flags0 flags1 reality flags2`, and `LW_F3` sets flags byte 3.

## Next milestones (planned)
1. Tacoma and Seattle (their own tilesets and a separate map bank), the Archive menu (endings gallery from SRAM
   byte 9), Watcher mode (New Game+), the full Last Daydream V RPG rebuild, music, and balance.
2. More GTA layer: cars you can steal and drive, fights, Watched stars, police, and hospital respawn.
3. Last Daydream V rebuilt as the full FF-style RPG from the handoff (`src/ldv/`), with four orbs that line up
   with the four city chapters.
4. Tacoma, Seattle, Atlanta and the CIA blacksite, each its own map bank. The finale is at the blacksite.
5. Balance pass, music, and polish.

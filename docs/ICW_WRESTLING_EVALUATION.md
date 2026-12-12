# ICW: an evaluation, and the features wrestling fans have never had

Written 12 December 2026. This is a design evaluation, not a promise list. It says what the game has
now, what it is missing against the games fans already own, and which new systems would make a
wrestling fan choose this over WWE 2K, Fire Pro or a MDickie game.

---

## 1. What ICW is right now

Grounded in the code, not in memory.

**The show** (`match.c`, `arena.c`)
- 16 cast members (`C_COUNT` in `icw.h`), 12 in the quick-match roster.
- Five match types: Singles, No Disqualification, Rumble Royale, Steel Cage, Last Man Standing.
- A referee who walks the ring, kneels for the count, can be distracted (`ref_distracted`,
  `ref_timer`), and whose count the cover has to beat. Rope breaks work. Heels cheat only when the
  ref looks away.
- Strikes, grapples, running, blocking, taunts, a spirit meter that opens power moves, submissions,
  pins raced against the count, corner top-rope dives, a cage climb-out, a last-man ten count.
- Weapons in No DQ only: steel chair, kendo stick, three hits and it breaks.
- Ring entry: up the steps, along the apron, through the ropes. Themes and entrances.

**The story** (`story.c`, `story_gen.h`)
- 9 playable characters, chapter scripts with dialogue, narration, choices (`OP_BRANCH`), goals,
  and an alignment meter shown as `FACE n` / `HEEL n` / `NEUTRAL n`. Endings change with alignment.
- Chapters save progress and alignment per character.
- The writing is the strongest thing in the game. It is specific, funny, and it knows small-town
  wrestling. That is rare and it is the seed of everything below.

**The town** (`world.c`, `house.c`, `interior.c`)
- 8 districts joined in four road pairs, NPCs with dialogue, shops, money, a phone map, a drivable
  pickup, a skate mode, and 8 arcade cabinets including Dirt Road Brawler.
- Doors lead into rooms; rooms have usable objects.

**The shell** (`main.c`): four entries — a quick match, the story, create a wrestler, and explore the
town as any of the roster.

---

## 2. The fan wish list: what exists, what does not

Fans do not miss graphics. They miss systems. This table is the honest position, with the games that
already deliver each wish.

| Wish | Already in wrestling games | ICW today |
|---|---|---|
| Booking a show (GM mode) | SvR 2006-08 GM Mode, 2K MyGM, MDickie booker career, AYWPM | No |
| Free roam backstage / arena brawl | MDickie Wrestling Empire, BrainDead Wrestling "Arena Brawl" | Partly: a town, but not linked to the show |
| Play as the referee | Please Don't Die (referee role), Grunt (ref personalities) | A ref exists, but you cannot be him |
| Persistent injuries | Fire Pro body parts, Wrestling Spirit, MDickie | No |
| Politics, refusing to job, going into business for yourself | Wrestling Spirit (text), MDickie (office invites) | No |
| Match quality judged, not just won | Fire Pro crowd meter, AYWPM live crowd momentum | No |
| Deep move / finisher editor | Grunt, Fire Pro | No (create a wrestler is looks only) |
| Build-a-belt, custom arena | 2K, Grunt | No |
| Referee/manager as a live player | **Nobody** | Would be new |

So the well is not dry, but it is narrow. Almost every wish has been served *somewhere*, usually in a
text sim or an indie. What no wrestling game has done is put those systems **in one place you can
physically walk around**, on hardware with **two screens and a touch panel**, in a world that keeps
going between matches.

That is the opening. ICW does not need to out-feature WWE 2K. It needs to do the three or four things
2K structurally cannot.

---

## 3. Where ICW is weak for a fan today

Say this plainly, because it decides whether any new feature matters.

1. **Feel.** The wrestling does not hit yet. Impact needs a frame of freeze, a camera shake, a
   different sound per move weight, and a crowd that answers. Fans forgive a small roster. They do
   not forgive a suplex that feels like a handshake.
2. **Presentation.** The HUD is console text over 3D. The brawler cabinet's select screen still draws
   wrong. Those are visible, and a fan decides in ten seconds.
3. **Volume.** 12 wrestlers, 5 match types, 1 arena. No tag team, no ladder, no royal rumble at 30,
   no title defence loop in quick play.
4. **The town and the show are two games.** You can explore the town, or you can wrestle. Nothing
   joins them. This is both the biggest flaw and the biggest chance.
5. **No reason to come back tomorrow.** No calendar, no card, no title history, no rival who
   remembers you.

Items 4 and 5 are not polish. They are the product.

---

## 4. Five things no wrestling game has done

Each one is chosen because ICW already owns the hard part, and because the DS makes it natural.

### 4.1 One town, one show: the match is part of a day

**The pitch.** You are not teleported to a ring. You are in Lakewood. You drive to the ICW Arena,
work the match, walk back through the curtain with the belt, and the town knows. The diner gives you
a free coffee. The kid outside the Quick Mart asks for the belt. The next show is in another town and
you drive there.

**Why it is new.** Wrestling games cut from menu to ring to menu. MDickie lets you roam a backstage
area. BrainDead lets you brawl to the lot. **No wrestling game lets you leave the building, get in a
car, and drive to the next show in the same continuous world** — and this game already has the
building, the car and eight towns.

**How it works here.** The world and the arena already exist in one ROM. The missing part is a door
that leads to the ring and a match result that comes back out: `interior.c` already runs rooms and a
fight; `world.c` already drives and travels. A "show night" state carries your card, your belt and
your money from the world into `match_run` and back.

**Cost.** Medium. It needs a match-result hand-off and a schedule, not a new engine.

### 4.2 Two players, one match: the wrestler and the booker

**The pitch.** Player 1 wrestles. Player 2, on the touch screen, is the booker or the referee. He
calls the finish ("go home in two minutes"), sends the run-in, tells the ref to look away, or, as the
referee, decides how fast to count.

**Why it is new.** Booking modes are single-player spreadsheets. Referee roles exist in RPG-style
games. **Nobody has put one player in the ring and one player holding the pencil, live, in the same
match.** The DS is the only mainstream console where the second screen is made for exactly this, and
local wireless is free.

**How it works here.** The bottom screen already draws a phone and a menu. A second pad on one
cartridge (or one DS passed between turns, which needs no wireless at all) is enough. The match
engine already exposes the ref (`ref_timer`, `ref_distracted`) and the finish (`win_idx`,
`match_over`). The hook is small.

**Cost.** Small for hot-seat. Medium for wireless.

### 4.3 The critic: a match is judged, not only won

**The pitch.** After the bell, the game grades the *story* of the match: did you build heat, did you
sell, was the comeback earned, was the near fall at the right second, did the finish land? The crowd
number is the grade. The grade sets your pay, your spot on the card, and what the booker says to you
next week.

**Why it is new.** Fire Pro has a crowd meter. AYWPM shows crowd momentum to the booker. **No game
grades the structure of the match you just worked and then pays you for it.** This is the thing real
wrestlers care about, and it turns every match into a performance instead of a health bar.

**How it works here.** The engine already knows everything needed: move types, damage, spirit, down
states, near falls, taunt timing, the pin count. Score heat, pacing, selling and finish, then show
four letters and one line of critique. The alignment meter proves the game can carry a running
number between chapters.

**Cost.** Small to medium. High value per line of code.

### 4.4 Damage that follows you home

**The pitch.** Work a man's leg and he cannot run next week. Take three chair shots and your ribs
show on the entrance graphic. A bad landing costs you a move from your set until it heals.

**Why it is new.** Fire Pro and MDickie track body parts inside a match. **No game carries the damage
into the next match as a changed moveset** — no wrestling game makes you wrestle around an injury
that you caused or suffered, in a career you can see.

**How it works here.** Add four body parts to the wrestler struct, feed them from the existing
`hurt()` paths, and gate moves that need the part. The story engine already reads state between
chapters.

**Cost.** Medium. It touches `match.c` and `story.c` together.

### 4.5 Go into business for yourself

**The pitch.** You can refuse to lose. No-sell the finish. Sandbag a suplex. Break kayfabe in front
of the crowd. The booker reacts, the locker room reacts, and the crowd decides whether you are a
genius or a mark.

**Why it is new.** Wrestling Spirit lets you negotiate in text. MDickie lets you take steroids. **No
game makes "refusing to do the job" a live, in-ring choice with a real cost.**

**How it works here.** The alignment meter and the chapter branches already model consequence. Add a
"shoot" input on a downed state: refuse the cover, kick out at one, no-sell. The match grade drops or
soars. The booker's next message changes.

**Cost.** Small, if 4.3 exists.

---

## 5. What I would build, in order

1. **The critic (4.3).** Smallest change with the largest identity. It makes every match mean
   something and it feeds everything else.
2. **One town, one show (4.1).** This is the reason a fan tells a friend about this game. It is also
   the reason the town exists.
3. **Two players, one match (4.2).** Hot-seat first. It is the demo you can show in thirty seconds.
4. **Damage that follows you home (4.4).** Then the career has memory.
5. **Go into business for yourself (4.5).** The endgame for the story engine.

Before 1: fix the feel and the HUD. The best system in the world reads as broken under a suplex that
does not land and a fighter select that draws garbage.

---

## 6. The one-line pitch

WWE 2K is a show you watch from the inside. Fire Pro is a sport. MDickie is a life sim with a ring in
it. **ICW can be the wrestling game where the town, the drive, the match and the pay are one story** —
and where a second player can hold the pencil while you work.

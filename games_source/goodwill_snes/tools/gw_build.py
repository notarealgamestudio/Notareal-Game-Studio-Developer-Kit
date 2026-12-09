#!/usr/bin/env python3
"""Builds every asset for Goodwill into build/ and writes data.asm and src/gen.h (reuses make_all's helpers)."""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import make_all as MA  # noqa: E402
import gw_items as IT  # noqa: E402
import gw_maps as GM  # noqa: E402
import gw_people as GP  # noqa: E402
import gw_sets as GS  # noqa: E402
import palettes as PL  # noqa: E402
import sprites as SP  # noqa: E402
from snesgfx import bgr15, pal_bytes, tile4  # noqa: E402

blob, table, btable, define, cname, text = MA.blob, MA.table, MA.btable, MA.define, MA.cname, MA.text
BUILD = ROOT / "build"

# text the C code uses by id
MSG = {
    "POOR": "You can't afford that.",
    "NOBAG": "Your bag is full.",
    "SHOP_BUY": "Buy what?",
    "GIVE": "Give them the &?",
    "GIFT_DONE": "You already gave them something today.",
    "BDAY": "It's my birthday! You remembered!",
    "SLEEP": "Go to bed and save the day?",
    "SAVED": "Saved. Sleep tight.",
    "ALARM": "BEEP BEEP BEEP. 6:00 AM. Another day at Goodwill.",
    "DAYOFF": "No work today. It's your day off!",
    "CLOCK_IN": "You clock in. Your shift starts now.",
    "CLOCK_IN_EARLY": "Too early to clock in. Shift starts at 8:00.",
    "CLOCK_IN_LATE": "You clocked in late. Michelle will notice. Cliff won't.",
    "CLOCK_OUT": "You clock out. Good work today!",
    "CLOCK_OUT_EARLY": "Your shift isn't over yet. It ends at 4:30.",
    "LUNCH_START": "Lunch break! 30 minutes. You can leave the store.",
    "LUNCH_ASK": "Clock out for lunch?",
    "LUNCH_BACK": "Back from lunch. Clocked back in.",
    "LUNCH_LATE": "Your lunch break ran long...",
    "NOT_ON_SHIFT": "You need to clock in first.",
    "WRONG_STATION": "That's not your station.",
    "ROLE_0": "Your job: donation sorter. Work the drive-thru door by the processing area and sort donations.",
    "ROLE_1": "Your job: clothing sorter. Sort clothes at the back room table onto the Z racks.",
    "ROLE_2": "Your job: clothing pricer. Price the Z racks in processing.",
    "ROLE_3": "Your job: wares pricer. Sort and sticker wares at the back room table, then cart them.",
    "ROLE_4": "Your job: cashier. Run a register up front, and put up fitting room returns.",
    "WORK_DONE": "Nice work! You finished % items.",
    "PAYDAY": "You earned $% today. Nice!",
    "TOO_TIRED": "You're too hungry to keep working. Eat something!",
    "EAT_ASK": "Eat the &?",
    "ATE": "Mmm. That hit the spot.",
    "FRIDGE": "The break room fridge. Somebody's leftovers.",
    "FRIDGE_HOME": "Your fridge. You make a quick bite.",
    "TV": "A TV show about people who flip thrift store finds.",
    "BELL": "The drive-thru bell. DING! Cody comes jogging out of the side doors.",
    "RENT_LOCKED": "FOR RENT. Run your Goodwill job well for 30 days and it could be yours.",
    "RENT_ASK": "Rent this storefront for $% a week and open your own shop?",
    "RENT_DONE": "The space is yours! Time to make it a shop.",
    "INTERVIEW_HI": "Hey hey! I'm Cliff, the store manager. Best store in the district. Have a seat, champ.",
    "INTERVIEW_Q1": "First question. Why do you want to work at Goodwill?",
    "INTERVIEW_Q2": "What would you do if a customer got upset at the register?",
    "INTERVIEW_Q3": "We sort a LOT of donations. How do you feel about heavy lifting?",
    "INTERVIEW_Q4": "Last one. What kind of work sounds best to you?",
    "INTERVIEW_HIRED": "You're hired! Shift is 8:00 to 4:30, Monday to Friday. Be here by 7:30.",
    "INTERVIEW_BADGE": "Here's your name tag and your blue shirt. Welcome to Goodwill!",
    "INTRO_DONE": "Your first day starts tomorrow. Go home and rest up.",
    "REVIEW_GOOD": "Cliff: Great week! I think. The numbers are on my desk somewhere. Under the plaque. Keep it up!",
    "REVIEW_OK": "Cliff: Michelle says you could be a little faster. I say you're doing great. Let's split the difference!",
    "REVIEW_BAD": "Cliff: So Michelle made me a list about your week. It's... long. Let's turn it around, buddy.",
    "PROMOTE_ASK": "Cliff: Want to try a different position? I'm a big believer in cross-training. Read about it once.",
    "ARCADE_COST": "One play is $1. Play?",
    "ARCADE_WIN": "You win! Prize: &.",
    "ARCADE_LOSE": "So close! Try again?",
    "SOON": "Coming soon!",
    "BOOTH": "A flea market booth full of odds and ends.",
    "BIN_DIG": "You dig through the bin and find a &!",
    "NAILS": "A manicure is $15. Your hands feel brand new!",
    "DAYCARE": "Ms. Rhonda waves. The kids are napping.",
    "LATE_HOME": "It's getting late. You head home.",
    "PASS_OUT": "You can barely keep your eyes open... You head home and fall asleep.",
    "RARE_FIND": "A rare find! Set aside for shopgoodwill.com.",
    "NO_QUARTERS": "You need a dollar in quarters to play.",
    "INSERT_COIN": "Play for $1?",
    "RACE_DONE": "Cruisin the Planet: you finished in place %!",
    "RACE_TIME": "Your time: % seconds.",
    "NEW_RECORD": "A new record! Your initials go up on the board.",
    "HOCKEY_WIN": "You won air hockey with % goals! The machine spits out a prize ticket.",
    "HOCKEY_LOSE": "The CPU wins this one. You scored %.",
    "OLD_LOCKED": "An old cabinet with a sheet over it. A sign says: COLLECT ALL 6 BRAINROT TOYS FROM THE BOOTHS.",
    "TOYS_COUNT": "Brainrot toy collection: % of 6.",
    "TOYS_ALL": "That's all 6 brainrot toys! Shawn pulls the sheet off the old cabinet. CANNOLINO: CASTELLO MINESTRONE!",
    "CLAW_WIN": "Got it! A plush tumbles down the chute. Shawn rings a little bell for you.",
    "CLAW_LOSE": "So close! The claw just tickled it. That's how they get you.",
    "PHONE_RING": "RING RING! The phone at the back office is ringing. Nobody else is picking it up...",
    "GF_CALL": "Girl on the phone: Is this Goodwill?! Is CODY there? Is he CHEATING on me with somebody at that store?!",
    "GF_NOT": "You: He's not cheating. He spends his whole shift in the back with the compactor. Girl: ...Okay. Fine. Tell him to text me back.",
    "GF_GET": "You go get Cody. He talks for ten minutes. You hear him say: Babe, I named the compactor Tank. TANK is not a girl.",
    "GF_HANGUP": "You hang up. It rings again right away. You let it ring.",
    "GF_CODY": "Cody: Was that Brittany again? Dude. I swear I just work here. Thanks for having my back.",
    "CUST_0": "Customer: Ugh, finally. Do you know how long I've been standing here? Like, two minutes!",
    "CUST_1": "Customer: Four dollars for THIS? I donated a nicer one last week. Probably this one, actually.",
    "CUST_2": "Customer: You missed a sticker. Just kidding. Or am I? Count it again.",
    "CUST_3": "Customer: I want to speak to your manager. ...Cliff? Never mind. Forget it.",
    "CUST_4": "Customer: Did you hear Mrs. Lin is putting crab rangoon back on the buffet? Big news. Huge.",
    "CUST_5": "Customer: Don't look now, but that guy in housewares has been holding the same lamp for an hour.",
    "CUST_6": "Customer: My neighbor donated her ex's whole wardrobe here. Tell me if you see a lime green suit.",
    "CUST_7": "Customer: I heard the build team is building a spaceship back there. My cousin's friend saw it.",
    "CUST_8": "Customer: This sweater has a cat on it wearing a sweater with a cat on it. I have to have it.",
    "CUST_9": "Customer: I'm buying this bread maker for the fourth time. I keep donating it back. It's a cycle.",
    "CUST_10": "Customer: Is this fondue pot haunted? Doesn't matter. Ring it up.",
    "CUST_11": "Customer: I came in for a fork. I'm leaving with a canoe paddle and a waffle iron. Again.",
    "PL_INTRO": "Barone Brodo has kidnapped Pirouetta, the music-box princess, and locked her up in Castello Minestrone! Cannolino, load your ricotta cannon!",
    "PL_KEYS": "LEFT RIGHT: run. B: jump. Y: shoot, hold to charge. UP DOWN: ladders. START: quit.",
    "PL_OVER": "GAME OVER. The soup wins this time.",
    "PL_CLEAR1": "Polpettone crumbles! On to the Kitchen Factory.",
    "PL_CLEAR2": "The Grattugia Cavaliere is grated! Castello Minestrone is next.",
    "PL_SAVED": "PIROUETTA: Cannolino! You came for me! She spins a perfect pirouette.",
    "PL_END": "Barone Brodo's soup has gone cold. Pirouetta's music box plays again. THE END.",
    "PLAT_WON": "You beat Cannolino! Pirouetta is saved and Barone Brodo's soup has gone cold.",
}
WORDS = ["Yes", "No", "Buy", "Sell", "Back", "Bag", "Done", "Name", "Skin", "Hair", "Hair color", "Shirt", "Bottom",
         "Pants", "Skirt", "Short", "Boy", "Girl", "Type a name", "Make your character", "Player 2, make yours",
         ("SHOPKEYS", "L R: buy/sell  A: ok  B: back"), "New Game", "Continue", "1 Player", "2 Players", "Goodwill", "a job sim",
         # interview answers
         "To help people", "I need a job", "I love thrifting", "Stay calm, help", "Call a manager", "Give a discount",
         "Love it", "I'm okay with it", "Not my thing", "Sorting", "Pricing", "Cashier", "Anything",
         # jobs
         "donation sorter", "clothing sorter", "clothing pricer", "wares pricer", "cashier",
         # station choices
         "Keep", "Compactor", "Rare", "Clothing", "Wares", "Trash", "Price", "Next", "Quit",
         "Air hockey", "Cruisin the Planet", "Claw machine", "Old arcade", "Eat here", "Take out", "Nothing",
         "Like new", "Good shape", "A bit worn", "Stained", "Torn", "Chipped", "Broken", "Won't turn on", "Works great",
         "Hang it", "Tag it", "Cart it", "Set aside", "Clothing box", "Wares box", "Women's", "Men's", "Kids",
         "Items", "Mistakes", "Total", "Paid", "Change", "Customer", "Ring it up", "Brand name", "Scan",
         "Drive-thru donations", "Sort clothes", "Price clothes", "Wares", "Register", "Fitting room returns",
         "LEFT", "RIGHT", "DOWN", "UP", "A", "B Quit", "Score", "You", "CPU", "Time", "Lap", "Grab!",
         "Pos", ("GO", "GO!"), "He's not cheating", "I'll get Cody", "Hang up", ("BLANK3", "      "), ("FINISH", "FINISH!"), "Bluegrass", "Desert", "Neon City",
         "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun", "Day", "Week", "Pay", "Energy", "Shift", "Lunch", "Off"]


def main():
    # ------------------------------------------------------------------ tile sets
    built = {}
    for i, fn in enumerate(GS.ALL):
        s = fn()
        built[s.name] = s
        blob(f"set{i}_tiles", s.tiles.bytes())
        blob(f"set{i}_pal", b"".join(pal_bytes(p) for p in s.pals))
        blob(f"set{i}_mt", s.mt.words_bytes())
        blob(f"set{i}_prop", s.mt.props_bytes())
    n = len(GS.ALL)
    table("set_tiles", sum([[f"lo:set{i}_tiles", f"bank:set{i}_tiles"] for i in range(n)], []))
    table("set_tiles_len", [len(built[fn().name].tiles.bytes()) for fn in GS.ALL])
    table("set_pal", sum([[f"lo:set{i}_pal", f"bank:set{i}_pal"] for i in range(n)], []))
    table("set_mt", sum([[f"lo:set{i}_mt", f"bank:set{i}_mt"] for i in range(n)], []))
    table("set_prop", sum([[f"lo:set{i}_prop", f"bank:set{i}_prop"] for i in range(n)], []))

    # ------------------------------------------------------------------ areas
    areas = GM.build(built)
    for a in areas:
        a.pad()
    by_name = {a.name: a for a in areas}
    for i, a in enumerate(areas):
        blob(f"area{i}", a.blob(by_name))
        define(f"AREA_{cname(a.name)}", i)
        define(f"OX_{cname(a.name)}", a.ox)      # small rooms are centred: add these to map coordinates
        define(f"OY_{cname(a.name)}", a.oy)
    define("AREA_COUNT", len(areas))
    table("area_tab", sum([[f"lo:area{i}", f"bank:area{i}"] for i in range(len(areas))], []))
    # the Mode 7 screens (opening flyover, Cruisin the Planet)
    import gw_m7
    gw_m7.emit(MA, by_name["plaza"])
    import gw_hockey
    gw_hockey.emit(MA)
    import gw_claw
    gw_claw.emit(MA)
    import gw_plat
    gw_plat.emit(MA, GM.PLAT_INFO, {a.name: i for i, a in enumerate(areas)})
    for k in GM.SPOTS:
        define(k, getattr(GM, k))
    for k in ("ST_DONATIONS", "ST_CLOTHES_SORT", "ST_CLOTHES_PRICE", "ST_WARES", "ST_REGISTER", "ST_FITTING",
              "SHOP_BUFFET", "SHOP_PAPA", "SHOP_BINMART", "SHOP_FLEA", "SHOP_NAILS", "SHOP_DAYCARE", "SHOP_VENDING",
              "GAME_HOCKEY", "GAME_RACER", "GAME_CLAW", "GAME_OLD", "F_INDOOR", "F_WORK",
              "MU_PLAZA", "MU_STORE", "MU_HOME", "MU_BUFFET", "MU_PAPA", "MU_FLEA", "MU_SHOP"):
        define(k, getattr(GM, k))
    # an area's music byte, for the C side
    btable("area_music", [a.music for a in areas])

    # ------------------------------------------------------------------ items
    for i, (name, kind, price, energy, weight, icon) in enumerate(IT.ITEMS):
        define(f"IT_{cname(name)}", i)
    define("ITEM_COUNT", len(IT.ITEMS))
    table("item_name", [text(nm.title() if nm != "nothing" else "", f"item:{nm}") for nm, *_r in IT.ITEMS])
    btable("item_kind", [k for _n, k, *_r in IT.ITEMS])
    table("item_price", [p for _n, _k, p, *_r in IT.ITEMS])
    btable("item_energy", [min(255, e) for _n, _k, _p, e, *_r in IT.ITEMS])
    for i, k in enumerate(IT.KINDS):
        define("IK" + k[1:], i)
    ids = IT.ids()
    btable("item_rare", [1 if nm in IT.RARE else 0 for nm, *_r in IT.ITEMS])
    W_, M_, K_ = {"sundress", "party dress", "skirt", "purse", "leather purse", "tote bag"}, \
        {"necktie", "work boots", "button down", "flannel", "khakis", "polo shirt"}, {"kids tee", "baby onesie"}
    btable("item_section", [0 if nm in W_ else (1 if nm in M_ else (2 if nm in K_ else 3)) for nm, *_r in IT.ITEMS])
    icons = bytearray()
    for (*_r, icon) in IT.ITEMS:
        for ty in range(2):
            for tx in range(2):
                icons += tile4(icon.tile(tx, ty))
    half = (len(IT.ITEMS) // 2) * 128
    blob("icons_a", bytes(icons[:half]))
    blob("icons_b", bytes(icons[half:]))
    define("ICONS_SPLIT", len(IT.ITEMS) // 2)
    blob("icon_pal", pal_bytes(IT.ICON_PAL))
    table("icons_ptr", ["lo:icons_a", "bank:icons_a", "lo:icons_b", "bank:icons_b", "lo:icon_pal", "bank:icon_pal"])
    # donation tables (item, weight) with weights summing to 256
    for nm, kinds in (("don_clothes", [IT.K_CLOTHES, IT.K_BAG, IT.K_LINEN]),
                      ("don_wares", [IT.K_WARES, IT.K_ELEC, IT.K_MEDIA, IT.K_TOY, IT.K_DECOR, IT.K_COLLECT]),
                      ("don_all", [IT.K_CLOTHES, IT.K_BAG, IT.K_LINEN, IT.K_WARES, IT.K_ELEC, IT.K_MEDIA, IT.K_TOY,
                                   IT.K_DECOR, IT.K_COLLECT])):
        t = IT.donation_table(kinds)
        btable(nm, sum([[i, w] for i, w in t], []))
        define(cname(nm) + "_N", len(t))
    for shop, lst in IT.SHOPS.items():
        btable(f"shop_{shop}", [ids[x] for x in lst] + [0])
    table("shop_tab", sum([[f"lo:shop_{s}", f"bank:shop_{s}"] for s in IT.SHOPS], []))
    for k, s in enumerate(IT.SHOPS):
        define(f"SHOPLIST_{cname(s)}", k)

    # ------------------------------------------------------------------ characters
    SP.CAST[:] = GP.LOOKS
    chars = SP.all_characters()
    names = [L.name for L in SP.CAST]
    for i, nm in enumerate(names):
        pal, frames, *_r = chars[nm]
        blob(f"chr{i}", frames)
        blob(f"chr{i}_pal", pal)
        define(f"CH_{cname(nm)}", i)
    define("CHAR_COUNT", len(names))
    table("chr_tab", sum([[f"lo:chr{i}", f"bank:chr{i}"] for i in range(len(names))], []))
    table("chr_pal_tab", sum([[f"lo:chr{i}_pal", f"bank:chr{i}_pal"] for i in range(len(names))], []))
    for i, sheet in enumerate(SP.farmer_sheets()):
        blob(f"farmer{i}", sheet)
    table("farmer_tab", sum([[f"lo:farmer{i}", f"bank:farmer{i}"] for i in range(len(SP.FARMER_STYLES) * 2)], []))
    define("FARMER_STYLES", len(SP.FARMER_STYLES))

    def cols(lst):
        return [bgr15(*c) for pair in lst for c in pair]
    table("look_skin", cols(SP.SKIN_OPTS))
    table("look_hair", cols(SP.HAIR_OPTS))
    table("look_shirt", cols(SP.SHIRT_OPTS))
    table("look_fixed", [bgr15(*c) for c in (SP.OUTL, (70, 90, 150), (52, 66, 116), (110, 72, 56), SP.WHITE,
                                             (236, 204, 120), (200, 164, 88), SP.BLUSH, (76, 56, 84))])
    define("N_SKIN", len(SP.SKIN_OPTS))
    define("N_HAIR", len(SP.HAIR_OPTS))
    define("N_SHIRT", len(SP.SHIRT_OPTS))

    # ------------------------------------------------------------------ people
    GP.check_crowds()
    define("NPC_COUNT", len(GP.PEOPLE))
    npc_chr, npc_name, npc_bday, sched, loves, likes, hates = [], [], [], [], [], [], []
    ltab = {k: [] for k in ("intro", "chat", "season", "hearts", "love", "like", "meh", "hate", "alt")}
    moody = []
    for i, (key, disp, bday, week, lv, lk, dl) in enumerate(GP.PEOPLE):
        define(f"NPC_{cname(key)}", i)
        npc_chr.append(names.index(key))
        npc_name.append(text(disp, f"npc:{key}"))
        npc_bday += [bday[0], bday[1]]
        for place in GP.routine(key, week):
            if place is None:
                sched += [255, 0, 0]
            else:
                area, x, y = place
                a = by_name[area]
                sched += [GM.M.NAMES[area], x + a.ox, y + a.oy]
        for lst, src in ((loves, lv), (likes, lk), (hates, dl)):
            got = [ids[x] for x in src][:3]
            lst += got + [0] * (3 - len(got))
        L = GP.LINES[key]
        moody.append(GP.MOODY.get(key, 0))
        for k in ltab:
            v = L.get(k, L["chat"])
            if isinstance(v, list):
                need = {"chat": 5, "season": 4, "hearts": 4, "alt": 5}[k]
                v = (v + [v[-1]] * need)[:need]
                for s in v:
                    ltab[k].append(text(s))
            else:
                ltab[k].append(text(v))
    btable("npc_moody", moody)
    btable("npc_chr", npc_chr)
    table("npc_name", npc_name)
    btable("npc_bday", npc_bday)
    btable("npc_sched", sched)
    btable("npc_love", loves)
    btable("npc_like", likes)
    btable("npc_hate", hates)
    for k, v in ltab.items():
        table(f"ln_{k}", v)
    table("sign_text", [text(s) for s in GP.SIGNS])

    # ------------------------------------------------------------------ messages and words
    for k, s in MSG.items():
        define(f"MSG_{k}", text(s))
    for w in WORDS:
        if isinstance(w, tuple):
            define(f"W_{w[0]}", text(w[1], f"w:{w[0]}"))
        else:
            define(f"W_{cname(w)}", text(w, f"w:{w}"))

    # ------------------------------------------------------------------ text blob + font
    data = [bytearray(), bytearray()]
    offs = []
    for t in MA.texts:
        k = 0 if len(data[0]) + len(t) < 32000 else 1
        offs.append(len(data[k]) | (0x8000 if k else 0))
        data[k] += t
    blob("text_blob", bytes(data[0]))
    blob("text_blob1", bytes(data[1]) + bytes(400))
    table("text_off", offs)
    define("TEXT_COUNT", len(MA.texts))
    fb = MA.font_bytes()
    ub, unames = MA.ui_tiles()
    blob("font", bytes(16) + fb + ub)
    table("font_ptr", ["lo:font", "bank:font"])
    define("FONT_BYTES", 16 + len(fb) + len(ub))
    define("FONT_GLYPHS", len(MA.CHARS))
    define("GLYPH0", 1)
    for i, nm in enumerate(unames):
        define(f"UI_{cname(nm)}", 1 + len(MA.CHARS) + i)
    blob("text_pal", b"".join(pal_bytes(p) for p in PL.TEXT))
    table("text_pal_ptr", ["lo:text_pal", "bank:text_pal"])
    table("text_blob_ptr", ["lo:text_blob", "bank:text_blob", "lo:text_blob1", "bank:text_blob1"])
    for k in ("TEXT_BASE", "TXT_END", "TXT_NL", "TXT_PAGE", "TXT_NAME", "TXT_NUM", "TXT_NAME2", "TXT_ITEM"):
        define(k, getattr(MA, k))

    # ------------------------------------------------------------------ sound
    subprocess.run([sys.executable, str(ROOT / "tools" / "make_audio.py")], check=True)
    subprocess.run([sys.executable, str(ROOT / "tools" / "spcasm.py"), str(ROOT / "audio" / "driver.s"),
                    str(BUILD / "spc_driver.bin"), "--cpu", "spc", "--base", "0x200", "--sym", str(BUILD / "spc.sym")],
                   check=True)
    blocks = [(0x0200, "snd_driver", (BUILD / "spc_driver.bin").read_bytes())]
    ad = (BUILD / "audio_data.bin").read_bytes()
    base = int(re.search(r"AUDIO_DATA_BASE = \$([0-9A-F]+)", (BUILD / "audio.inc").read_text()).group(1), 16)
    for i in range(0, len(ad), 32000):
        blocks.append((base + i, f"snd_data{i // 32000}", ad[i:i + 32000]))
    words = []
    for aram, label, bdata in blocks:
        blob(label, bdata)
        words += [aram, f"lo:{label}", f"bank:{label}", len(bdata)]
    table("snd_blocks", words + [0, 0, 0, 0])

    MA.h.append("#endif\n")
    (ROOT / "data.asm").write_text("".join(MA.asm))
    (ROOT / "src" / "gen.h").write_text("".join(MA.h))
    print(f"areas {len(areas)}, items {len(IT.ITEMS)}, texts {len(MA.texts)} ({len(data[0])}+{len(data[1])} bytes), chars {len(names)}")


if __name__ == "__main__":
    main()

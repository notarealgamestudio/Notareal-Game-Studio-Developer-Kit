"""All spoken text.  A dialog is a list of pages; a page is up to 3 lines of at most 18 characters."""

LINE = 18
DIALOGS = {
    # signs and objects
    "SIGN_FARM": [["EAST - Village", "SOUTH - Owsley", "Fork Lake"]],
    "BOOKS": [["Farmer's Almanac:", "Water the crops,", "shoo the crows."]],
    "WELCOME": [["Welcome to", "Moonlight Holler,", "Rebecca!"], ["Hoe, water and", "plant. Pet the", "piggies. Have fun!"], ["Stuck? Visit the", "Library in the", "village. East road"], ["Or press START and", "pick Guide any", "time. Tips grow!"]],
    "LIB_HELLO": [["Welcome to the", "Holler Library!", "Ask me anything."]],
    "LOCKED": [["The door's locked.", "Daisy's mama is", "out visiting."]],
    "BOARD": [["NOTICE BOARD", "Lost hen: answers", "to Peep. Ask him."]],
    "WELL": [["A deep old well.", "The water is cold", "and sweet."]],
    "CLOSED": [["ROAD CLOSED", "The bridge washed", "out. Back soon!"]],
    "CABIN": [["Gus's cabin.", "Nobody home. He's", "fishing out back."]],
    "SIGN_LAKE": [["OWSLEY FORK LAKE", "Fishing allowed.", "Be kind to ducks."]],
    "POND": [["NO SWIMMING", "Gus's fishing pond", "Mind the dock!"]],
    "SIGN_CAVE": [["WHISPER MINE", "Bring a pickaxe!", "5th floors save."]],
    "CAVE_DEEP": [["Crack rocks to", "find the ladder.", "Beware of slimes!"]],
    "CAVE_HOME": [["The exit is at the", "bottom of each", "floor. Rocks grow."]],
    "SIGN_MILL": [["WEST - Old Mill", "Wild piggies roam", "the meadow."]],
    "MILL_SIGN": [["OLD HOLLER MILL", "Grinds corn+hay", "into pig pellets."]],
    "MILL_NEED": [["Needs 3 corn or", "4 hay to grind", "a batch."]],
    "MILL_OK": [["Whirr, clunk!", "The stones ground", "fresh pellets."]],
    "PIG_SHY": [["Wheek! A wild", "guinea pig! It", "bolts away..."]],
    "PIG_NOFOOD": [["It sniffs the air.", "Bring a treat!", "Veggies or pellets"]],
    "PIG_FED": [["It forgets you're", "there and munches", "happily."]],
    "PIG_TRUST": [["It trusts you now.", "It nuzzles your", "hand. Wheek!"]],
    "PIG_HOME": [["You carry it home", "in a hay-lined", "basket. Welcome!"]],
    "PIG_WILD": [["It wheeks softly", "and scampers off", "to the meadow."]],
    "PIG_FERAL": [["A feral colony", "now lives here.", "They leave gifts!"]],
    "PIG_FULL": [["Your pig book has", "all of these.", "Leave it wild?"]],
    "GIFT_LOVE": [["Oh my stars! I", "love this! You", "are too sweet."]],
    "GIFT_LIKE": [["Well, how nice!", "Thank you kindly,", "Rebecca."]],
    "GIFT_OK": [["Oh. Thanks, hon.", "That's... useful.", "I think."]],
    "GIFT_DONE": [["You already gave", "me something", "today, silly."]],
    "EV_PEARL": [["Rebecca, hon... I", "never had kin to", "help on the farm."], ["Take this for the", "piggies. You're", "family now. +60g"]],
    "EV_DAISY": [["Y'know, you're my", "best friend in", "the whole Holler."], ["Here, I found it", "in the old mine.", "Glow caps! x3"]],
    "EV_WENDELL": [["Never thought I'd", "like a city gal,", "but you're ok."], ["Here's my lucky", "moon seed. Plant", "it with care."]],
    "EV_GUS": [["The lake's been", "kind to me. And", "so have you."], ["Take this old", "fossil from my", "tackle box."]],
    "NO_ROOM": [["No room at home!", "The hutch is full.", "Come back soon."]],
    "CH_GOOD": [["Bless your heart,", "Rebecca. It means", "the world to me."]],
    "CH_MEH": [["Well... alright.", "I'll think on it.", "Thanks for chat."]],
    "CH_BAD": [["Hmph. I see.", "Guess I'll manage", "on my own."]],
    "CH_POOR": [["You pat your empty", "pockets. Maybe", "next time, hon."]],
    "COT": [["A cozy cot.", "Hired hands sleep", "here at night."]],
    "DAISY_HIRE": [
        ["Folks say your", "farm is the best", "in the Holler!"],
        ["Need a hand? I'd", "work the bunkhouse", "for pay. Deal?"],
    ],
    "WENDELL_HIRE": [
        ["Nice crops there.", "I've got strong", "arms, free time."],
        ["I'll bunk in your", "barn for a fair", "wage. Shake on it?"],
    ],
    "DAISY_C_HAPPY": [["Best job ever!", "The bunkhouse is", "so cozy."]],
    "DAISY_C_OK": [["Doing alright.", "A radio would be", "nice, though."]],
    "DAISY_C_SAD": [["I'm worn out...", "Could we get some", "comforts in here?"]],
    "WENDELL_C_HAPPY": [["Ha! Life is good.", "Best crew in the", "county."]],
    "WENDELL_C_OK": [["Can't complain.", "Could use a bite", "and a sit-down."]],
    "WENDELL_C_SAD": [["Plumb tuckered.", "A lamp and a sofa", "would help."]],
    "SLEEP": [["Zzz...", "A new day begins", "in the Holler."]],
    # Mamaw Pearl (farmhouse)
    "PEARL_INTRO": [
        ["Well hey there,", "Rebecca! Welcome", "to the Holler."],
        ["Keep them piggies", "and hens happy,", "ya hear?"],
        ["B changes tools, A", "uses them. Hoe,", "plant and water."],
    ],
    "PEARL_T1": [["The arcade is all", "yours, hon. Try", "Dirt Road Brawler."]],
    "PEARL_T2": [["Air hockey is fun", "after chores. Go", "on, have a game."]],
    "PEARL_T3": [["Tuckered out? The", "bed is yonder.", "Sleep til sunup."]],
    "PEARL_T4": [["Sell extra crops", "at Hobbs' store.", "East trail, hon."]],
    "PEARL_T5": [["Mind the crows,", "hon. They love", "ripe cucumbers."]],
    "PEARL_T6": [["Pickaxe time! The", "cave by the lake", "grows finds daily."]],
    "PEARL_T7": [["START opens your", "menu: bag, crew,", "book and saving."]],
    # Hobbs (store)
    "HOBBS_HELLO": [["Howdy! Hobbs'", "General Store.", "What'll it be?"]],
    # Daisy (village) wants cucumbers
    "DAISY_ASK": [
        ["Hi! I'm Daisy.", "Mama wants to make", "cucumber salad."],
        ["Could you bring me", "3 cucumbers? I'll", "pay 12 gold!"],
    ],
    "DAISY_WAIT": [["3 cucumbers for", "Mama's salad,", "please!"]],
    "DAISY_DONE": [["Oh thank you!", "Here's 12 gold", "for your trouble."]],
    "DAISY_AFTER": [["Mama says you grow", "the best cucumbers", "around!"]],
    # Wendell (village) wants corn
    "WENDELL_ASK": [
        ["Name's Wendell.", "My hens are plumb", "out of corn."],
        ["Bring me 4 ears of", "corn and I'll pay", "you 15 gold."],
    ],
    "WENDELL_WAIT": [["Four ears of corn,", "that's all I ask.", "Hens are hungry!"]],
    "WENDELL_DONE": [["Bless you, friend!", "Here's 15 gold.", "Hens say thanks."]],
    "WENDELL_AFTER": [["Them hens are lay-", "in' like crazy.", "Much obliged!"]],
    # Old Gus (creek)
    "GUS_T1": [["Fish ain't biting.", "Never do, come to", "think of it."]],
    "GUS_T2": [["Crows after your", "crops? Spray 'em", "with water. Shoo!"]],
    "GUS_T3": [["Hold A to spray.", "It wets the crops", "and scares crows."]],
    "GUS_T4": [["Guinea pigs love", "cucumber, lettuce,", "peppers and hay."]],
    "GUS_T5": [["Chickens want corn", "Feed 'em when ya", "see the bubble."]],
}


def check(font_chars):
    for name, pages in DIALOGS.items():
        for page in pages:
            assert 1 <= len(page) <= 3, name
            for line in page:
                assert len(line) <= LINE, f"{name}: '{line}' is {len(line)} chars"
                for ch in line:
                    assert ch in font_chars, f"{name}: character {ch!r} not in font"


def build():
    """-> (names in index order, blob). Index: n * (u16 first page, u8 page count); pages are 3 x 18 bytes."""
    names = list(DIALOGS)
    index, pages = bytearray(), bytearray()
    page_no = 0
    for n in names:
        index += page_no.to_bytes(2, "little") + bytes([len(DIALOGS[n])])
        for page in DIALOGS[n]:
            for i in range(3):
                line = page[i] if i < len(page) else ""
                pages += line.ljust(LINE).encode("ascii")
            page_no += 1
    return names, bytes(index) + bytes(pages)


import lore as _lore  # noqa: E402

_lore.add_to(DIALOGS)

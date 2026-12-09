"""The people of the Prince Royal Dr plaza: Goodwill's crew and the folks at the other stores.

Lines are original writing: up to 3 rows of 28 characters, "|" new row, "^" new page.
Schedules: 7 days x 5 blocks — 0 before 8am, 1 8am-noon, 2 lunch 12-12:30, 3 12:30-4:30pm, 4 after 4:30.
(area, x, y) or None = gone home / off today."""
from sprites import Look

# Goodwill blue work shirts with the name tag (accent) for the crew
BLUE = ((60, 110, 190), (40, 80, 150))
NAVY = ((52, 60, 96), (36, 42, 70))
JEANS = ((70, 90, 150), (52, 66, 116))
KHAKI = ((196, 172, 128), (164, 140, 100))
BLACK = ((56, 56, 64), (40, 40, 48))

LOOKS = [
    Look("cliff", "light", ((120, 84, 56), (92, 64, 44)), "short", BLUE, KHAKI, accent=((248, 248, 240), (200, 200, 200))),
    Look("michelle", "tan", ((60, 40, 32), (40, 28, 24)), "ponytail", BLUE, BLACK, accent=((248, 248, 240), (200, 200, 200))),
    Look("krystal", "tan", ((44, 36, 40), (24, 20, 24)), "ponytail", BLUE, JEANS, accent=((248, 248, 240), (200, 200, 200))),
    Look("cody", "light", ((232, 196, 112), (196, 156, 80)), "short", BLUE, JEANS, accent=((240, 200, 96), (208, 164, 64)), hat="cap"),
    Look("heather", "light", ((72, 136, 240), (44, 96, 200)), "long", BLUE, BLACK, accent=((240, 160, 196), (208, 120, 168))),
    Look("bev", "light", ((224, 224, 232), (184, 184, 196)), "short", BLUE, KHAKI, accent=((240, 160, 196), (208, 120, 168))),
    Look("luis", "tan", ((44, 36, 32), (32, 26, 24)), "short", BLUE, JEANS, accent=((120, 196, 80), (52, 128, 60))),
    Look("destiny", "deep", ((44, 36, 40), (24, 20, 24)), "longcurly", BLUE, BLACK, accent=((248, 216, 72), (220, 180, 48))),
    Look("ron", "light", ((150, 100, 60), (116, 76, 44)), "short", ((240, 148, 48), (200, 112, 32)), JEANS,
         accent=((248, 216, 72), (220, 180, 48)), hat="cap", beard=True),
    Look("shawn", "light", ((90, 64, 44), (66, 48, 34)), "short", ((216, 56, 52), (176, 40, 44)), JEANS, hat="cap"),
    Look("lin", "light", ((40, 36, 40), (28, 24, 28)), "bun", ((248, 248, 240), (208, 208, 204)), BLACK,
         accent=((216, 56, 52), (176, 40, 44))),
    Look("marcus", "brown", ((32, 28, 28), (24, 20, 20)), "short", ((60, 156, 88), (36, 116, 64)), BLACK, hat="cap"),
    Look("kim", "light", ((60, 40, 44), (44, 28, 32)), "long", ((232, 120, 168), (200, 88, 136)), BLACK),
    Look("gail", "light", ((200, 80, 40), (160, 60, 32)), "curly", ((72, 128, 220), (52, 100, 180)), JEANS),
    Look("rhonda", "brown", ((60, 32, 28), (44, 24, 22)), "bun", ((248, 216, 72), (220, 180, 48)), JEANS),
]

GW = "goodwill"


def staff(desk, lunch, floor, days):
    """A crew member: before 8 at the time clock area, morning at their station, lunch spot, afternoon station,
       home after; days = weekdays worked (0 Mon .. 6 Sun)."""
    out = {}
    for wd in range(7):
        if wd in days:
            out[wd] = [(GW, 15, 5), desk, lunch, floor, None]
        else:
            out[wd] = [None] * 5
    return out


def every(day_blocks):
    return {wd: list(day_blocks) for wd in range(7)}


# key, display name, birthday (season, day), weekly schedule, loves, likes, dislikes
PEOPLE = [
    ("cliff", "Cliff", (1, 8), staff((GW, 14, 4), (GW, 13, 7), (GW, 10, 18), (0, 1, 2, 3, 4)),
     ["coffee", "quilt", "fiesta bowl"], ["toaster pastry", "wall clock", "picture frame"], ["soda", "vhs tape"]),
    ("michelle", "Michelle", (0, 19), staff((GW, 18, 4), ("papa", 5, 8), (GW, 18, 25), (0, 1, 4, 5, 6)),
     ["video game", "pizza slice", "game console"], ["garlic knots", "comic book", "soda"], ["quilt", "cookbook"]),
    ("krystal", "Krystal", (2, 3), staff((GW, 6, 25), ("buffet", 5, 10), (GW, 14, 25), (2, 3, 4, 5, 6)),
     ["sushi roll", "sunglasses", "party dress"], ["purse", "music cd", "coffee"], ["work boots", "candy bar"]),
    ("cody", "Cody", (3, 11), staff((GW, 37, 8), (GW, 16, 7), (GW, 37, 9), (0, 1, 2, 3, 5)),
     ["record player", "vinyl record", "coffee"], ["radio", "fleece throw", "egg roll"], ["video game", "sushi roll"]),
    ("heather", "Heather", (0, 27), staff((GW, 5, 5), (GW, 13, 8), (GW, 6, 5), (1, 2, 3, 5, 6)),
     ["jean jacket", "lo mein", "troll doll"], ["sneakers", "teddy bear", "chips"], ["coffee", "necktie"]),
    ("bev", "Bev", (3, 25), staff((GW, 31, 16), (GW, 16, 8), (GW, 33, 16), (0, 1, 2, 4, 5)),
     ["quilt", "wool scarf", "cookbook"], ["coffee", "fortune cookie", "candle holder"], ["soda", "video game"]),
    ("luis", "Luis", (1, 15), staff((GW, 10, 5), ("papa", 10, 8), (GW, 30, 20), (0, 2, 3, 4, 6)),
     ["acoustic guitar", "garlic knots", "stereo"], ["speaker", "pizza slice", "baseball cards"], ["teddy bear", "skirt"]),
    ("destiny", "Destiny", (2, 21), staff((GW, 12, 25), ("flea", 24, 15), (GW, 4, 25), (1, 3, 4, 5, 6)),
     ["candy bar", "silver ring", "sundress"], ["sweet and sour chicken", "purse", "music cd"], ["vhs tape", "work boots"]),
    ("ron", "Big Ron", (2, 9), {wd: [None, None, (GW, 22, 6) if wd in (1, 3) else None, None, None] for wd in range(7)},
     ["work boots", "slow cooker", "buffet plate"], ["coffee", "ball cap", "radio"], ["sundress", "throw pillow"]),
    ("shawn", "Shawn", (0, 4), every([None, ("flea", 18, 5), ("flea", 22, 9), ("flea", 18, 5), ("flea", 19, 5)]),
     ["comic book", "bobblehead", "baseball cards"], ["coffee", "pizza slice", "action figure"], ["quilt", "fiesta bowl"]),
    ("lin", "Mrs. Lin", (1, 28), every([None, ("buffet", 16, 5), ("buffet", 16, 5), ("buffet", 16, 5), ("buffet", 16, 5)]),
     ["plate set", "glass vase", "candle holder"], ["coffee", "picture frame", "wall clock"], ["candy bar", "soda"]),
    ("marcus", "Marcus", (3, 2), every([None, ("papa", 8, 7), ("papa", 7, 7), ("papa", 8, 7), ("papa", 9, 7)]),
     ["video game", "sneakers", "speaker"], ["soda", "ball cap", "comic book"], ["cookbook", "quilt"]),
    ("kim", "Kim", (1, 3), every([None, ("nails", 6, 6), ("nails", 6, 6), ("nails", 6, 6), None]),
     ["silver ring", "sunglasses", "leather purse"], ["purse", "throw pillow", "sushi roll"], ["work boots", "frying pan"]),
    ("gail", "Gail", (2, 14), every([None, ("binmart", 19, 14), ("plaza", 12, 8), ("binmart", 19, 14), None]),
     ["teddy bear", "wicker basket", "paperback"], ["coffee", "fleece throw", "egg roll"], ["video game", "speaker"]),
    ("rhonda", "Ms. Rhonda", (0, 12), every([("daycare", 11, 4), ("daycare", 8, 6), ("daycare", 9, 5), ("daycare", 8, 7), None]),
     ["baby doll", "building bricks", "jigsaw puzzle"], ["teddy bear", "toy truck", "pb and j"], ["soda", "candy bar"]),
]

# chance in 256 that a chat is drawn from the "alt" lines instead: Michelle is moody (25%), Heather tips a lot
MOODY = {"michelle": 64, "heather": 110}

LINES = {
    "cliff": {
        "intro": "Cliff! Store manager. Best-run store in the district, if I do say so myself. Which I do. Often.",
        "chat": ["Things are running like a well-oiled machine around here. I can feel it.",
                 "Is that... is the compactor supposed to make that noise? Eh, probably.",
                 "I had a great meeting with corporate today. Well, I listened to it. On speaker. In my car.",
                 "Michelle seems a little tense lately. Must be all the good energy I'm putting out.",
                 "Cody tells me the back room is organized. I believe him. I haven't been back there since March."],
        "season": ["Spring! Fresh start. I've got a feeling about this quarter. A good one. Probably.",
                   "Summer's slow, so I made a motivational poster. It's a cat. Hang in there.",
                   "Fall already? Huh. Where did the build team put my office chair?",
                   "Holidays. Peak season. Peak me. Let's crush it, team!"],
        "hearts": ["Between you and me, I don't know what the build team does either. I just sign their timesheets.",
                   "My dad managed a hardware store for thirty years. I'm trying to make him proud.",
                   "You're doing amazing. I can tell because I haven't noticed you at all. That's the dream.",
                   "When I retire, this store's in good hands. Maybe yours. Don't tell Michelle."],
        "love": "Wow! Going right on my desk, next to my Manager of the Month plaque. From 2009.",
        "like": "Well, look at that! You're a team player.", "meh": "Ah, thanks, buddy.",
        "hate": "Oh! It's... great. Love it. Really. I'll put it in my car.",
    },
    "michelle": {
        "intro": "Michelle. Assistant manager. If you need something, ask Cliff first. Then come to me when he can't help.",
        "chat": ["Clock in on time. I check. Cliff doesn't, but I do.",
                 "Price checks go to me or Krystal. Do not guess on the electronics.",
                 "If a customer asks for a manager, I'm the manager. Cliff is... also here.",
                 "Somebody keeps leaving carts in aisle 6. When I find out who, they're done.",
                 "Good work today. Don't make it weird."],
        "season": ["Spring break shoppers. Pray for me.", "Back-to-school rush. Hide the bins.",
                   "Halloween costumes sell out in two days. Every year Cliff acts surprised.",
                   "Holiday decor goes out by the cartload. So does my patience."],
        "hearts": ["I'm not mad all the time. I'm just running this store while Cliff 'manages.'",
                   "My kids go to the daycare next door. Ms. Rhonda is the only person who gets me.",
                   "Okay. You're good at this. I'll say it once.",
                   "If I ever get my own store, you're coming with me. Not up for discussion."],
        "alt": ["What. What do you need. Make it fast.",
                "Oh, you want to chat? On the clock? Cute.",
                "Do I look like I have time for this? Go sort something.",
                "No. Whatever it is, no.",
                "Sweetie, if you have time to lean, you have time to clean. Move."],
        "love": "...Fine. That's actually really nice. Thank you.", "like": "Huh. Thanks.", "meh": "Okay. Thanks.",
        "hate": "Did you get this out of the compactor?",
    },
    "krystal": {
        "intro": "Hey! Krystal. I run the registers and the afternoon. Smile at every customer, even the grumpy ones.",
        "chat": ["Returns from the fitting room go back to their rack. Same size, same color, please.",
                 "Somebody tried to haggle a 99 cent mug down to 50 cents. Bold.",
                 "Mrs. Lin gives you extra egg rolls if you say hi to her first. Trust me.",
                 "Half price tag color changes every week. Check the board.",
                 "I found a real designer purse on the floor once. Somebody priced it at four bucks."],
        "season": ["Spring dresses! My favorite rack.", "Summer means flip-flops at the register all day.",
                   "Fall coats are my weakness.", "Ugly sweater season. I live for it."],
        "hearts": ["I'm taking night classes. Business. Don't tell Michelle, she'll want to quiz me.",
                   "My grandma shopped Goodwill her whole life. Raised five kids that way.",
                   "If you ever open that shop next door, I'm your first customer.",
                   "You're my favorite coworker. Officially."],
        "love": "Stop it, I love this!", "like": "Aw, thanks!", "meh": "Thank you!", "hate": "Oh... okay. Thanks."},
    "cody": {
        "intro": "Sup. I'm Cody. I work the back. Drive-thru door, bins, the big compactor. The compactor's my buddy.",
        "chat": ["People donate the weirdest stuff. Yesterday a canoe paddle AND a waffle iron. Same bag. Wild.",
                 "Lift with your legs. Or your back. One of those. I forget which.",
                 "I named the compactor Tank. Don't tell Michelle.",
                 "That build team? I asked them what they build once. They just stared at me. Cool guys.",
                 "Is it lunch yet? It feels like lunch. My stomach says lunch."],
        "season": ["Spring cleaning. So many bags, bro.", "Summer yard sale leftovers every Monday. Ugh.",
                   "Fall. Everybody's cleaning out the garage. I found a whole drum set.",
                   "Winter. Coats on coats on coats."],
        "hearts": ["My girlfriend thinks I'm cheating on her. I'm not! I'm literally in the back with Tank all day.",
                   "I wanna be a mechanic. I watch videos on my lunch break.",
                   "You're like, the only one who doesn't call me dumb. Thanks, dude.",
                   "You're my best work friend. Tank is second. Don't tell Tank."],
        "love": "Dude! No way! This is sick!", "like": "Oh nice, thanks bro.", "meh": "Cool, thanks.",
        "hate": "Uhh... Tank might want this more than me.",
    },
    "heather": {
        "intro": "Hi! I'm Heather! Love your vibe already. I sort clothes onto the Z racks. Ask me anything, okay?",
        "chat": ["Tip: a good day is 20 items or more, a few mistakes at most, and clocking in on time. Those add up!",
                 "Tip: string 30 good days together and you can rent the empty storefront next door. Your own shop!",
                 "Tip: Shawn's booths sell little brainrot toys. Collect all six. Trust me. Something happens.",
                 "Tip: low on energy? Eat at the buffet or Papa John's on lunch. Or get your nails done, it's relaxing.",
                 "Tip: rare finds go to shopgoodwill.com. Keep your eyes open on the donation line!"],
        "season": ["Spring! Windbreakers everywhere.", "So many shorts. So, so many.", "Hoodie season!!",
                   "Coats on every hanger. Bundle up!"],
        "hearts": ["I dyed my hair blue in the break room sink. Michelle still hasn't forgiven me.",
                   "I'm saving for cosmetology school. I practice on my sister.",
                   "You have such a good eye. Seriously, you're a natural.", "Best friends? Best friends."],
        "alt": ["Tip: Cliff does your review on Fridays. Keep your rating up and you can switch jobs or get a raise!",
                "Tip: be early! Clock in by 8 and you're never marked late.",
                "Tip: gifts make friends. Everybody has favorite things. Pay attention to what they talk about.",
                "Tip: Cruisin the Planet pays a prize ticket if you win first place. Stay on the road in the corners!",
                "Tip: if a customer's being rude, just smile. Michelle's worse, and we survive her!"],
        "love": "Oh my gosh, I LOVE it!", "like": "Cute, thank you!", "meh": "Aw, thanks!", "hate": "Oh! Um... it's so unique!"},
    "bev": {
        "intro": "I'm Bev. I price the clothes. Every tag that goes out on that floor passes through my hands, dear.",
        "chat": ["Shirts are three, jeans seven, coats twenty. Brands get a little more. Simple.",
                 "Don't overprice. A shirt sitting on the rack all month helps nobody.",
                 "I've been pricing clothes since before you were born, sweetie.",
                 "The tag gun jams if you squeeze it sideways. Straight down.",
                 "Wool and leather get a bump. Polyester does not."],
        "season": ["Spring florals, my favorite to price.", "Summer whites. Check for stains twice.",
                   "Fall flannels sell themselves.", "Winter wool. Price it proud."],
        "hearts": ["I quilt on the weekends. Sixty years now.", "My late husband built half the tables in the back.",
                   "You price like a natural.", "You've made an old woman very happy, dear."],
        "love": "Oh my stars! Thank you, dear.", "like": "How thoughtful.", "meh": "Thank you, sweetie.",
        "hate": "Well. Bless your heart."},
    "luis": {
        "intro": "Luis. Wares. Mugs, lamps, electronics. I sticker 'em and cart 'em out to the floor.",
        "chat": ["Test the electronics before you price them. Plug it in, see if it lights up.",
                 "Chipped glass goes in the bin. Nobody wants to cut their lip on a mug.",
                 "A full cart is twenty items. Roll it out, grab an empty one.",
                 "Mugs are a dollar. Always a dollar. The law of the universe.",
                 "I play guitar at the open mic on Thursdays. You should come."],
        "season": ["Spring means picture frames, a hundred of them.", "Summer coolers and lawn stuff.",
                   "Fall crock pots. Every single one.", "Holiday wares. Ornaments everywhere."],
        "hearts": ["My dad fixed radios. I learned on his bench.", "I want to open a little repair shop someday.",
                   "You ever want to learn to fix a stereo, I'll show you.", "You're good people. For real."],
        "love": "Man, this is great. Thank you.", "like": "Nice one.", "meh": "Thanks.", "hate": "Eh, okay."},
    "destiny": {
        "intro": "Hey hey, I'm Destiny! Register two is mine. The fitting room returns are everybody's, though.",
        "chat": ["Count the change back out loud. Nobody can argue with you that way.",
                 "Color tag sales are on the sign by the door. Yellow's half off this week.",
                 "Somebody's been leaving a whole outfit in fitting room two every day.",
                 "Candy bars from the flea market vending machine are the real lunch.",
                 "Smile, say thank you, and ask if they want to round up. Every time."],
        "season": ["Spring! Sunshine and sundresses.", "Summer, it's hot in here, the AC is dying.",
                   "Fall, pumpkin spice everything.", "Winter, register by the door is FREEZING."],
        "hearts": ["I sing in the church choir Sundays.", "My little girl goes to Ms. Rhonda's.",
                   "We should get the buffet after shift sometime.", "You're my work bestie. No take-backs."],
        "love": "Ahh! Love you for this!", "like": "Ooh, thanks!", "meh": "Thanks, babe.", "hate": "Oh... thanks."},
    "ron": {
        "intro": "...Big Ron. Build team. ...We're building something. Can't say more.",
        "chat": ["...", "We need more two by fours. Don't ask what for.", "It's almost done. Probably.",
                 "You didn't see me here.", "Michelle knows. Michelle always knows."],
        "season": ["...", "...", "...", "..."],
        "hearts": ["Fine. It's shelving. Mostly.", "The build team builds the displays for every store in the region.",
                   "We built that fitting room. And the cash wrap. You're welcome.",
                   "You're alright. Don't tell anybody I said so."],
        "love": "...Huh. Thanks.", "like": "...Alright.", "meh": "...", "hate": "...No."},
    "shawn": {
        "intro": "Welcome to Shawn's Flea Market! Over a hundred booths, plus the arcade. Take a look around!",
        "chat": ["The air hockey table's been here since '98. Still the best in town.",
                 "Booth 12 has a guy who only sells spoons. Just spoons. He does great.",
                 "Grab tokens at the counter. The claw machine is NOT rigged. Much.",
                 "All sales final, no large bags, no soliciting. My three commandments.",
                 "Goodwill sends me the stuff that's too nice for the floor sometimes."],
        "season": ["Spring yard sale season. Good finds.", "Summer, the arcade's packed with kids.",
                   "Fall, the collectors come out.", "Winter, folks come in just to stay warm. That's fine."],
        "hearts": ["I opened this place with one booth and a coffee pot.", "My dad ran a flea market in Ohio.",
                   "You should get a booth here. I'd give you a deal.", "You're always welcome here, buddy."],
        "love": "Oh, now THAT is a find! Thank you!", "like": "Nice, I can sell that.", "meh": "Thanks, pal.",
        "hate": "Gonna be honest, nobody's buying that."},
    "lin": {
        "intro": "Welcome to Hong Kong Buffet. Seafood, steak, sushi. Sit anywhere. You work at Goodwill, yes?",
        "chat": ["Egg rolls just came out. Very fresh.", "You look tired. Eat more. Get a second plate.",
                 "My son wants me to retire. Who would make the sweet and sour sauce? Nobody.",
                 "Sushi is fresh on Tuesday and Friday.", "Goodwill people always clean their plates. I like that."],
        "season": ["Spring rolls in spring. Very funny, yes?", "Summer, too hot for soup. People still order soup.",
                   "Fall, the hot pot comes back.", "Winter, extra wonton soup for you."],
        "hearts": ["I came to Kentucky thirty years ago. Started washing dishes.", "This buffet put three kids through college.",
                   "You come anytime. Family discount.", "You are like my own grandchild now."],
        "love": "So beautiful! Thank you, thank you.", "like": "Very nice. Thank you.", "meh": "Thank you.",
        "hate": "Hmm. Okay."},
    "marcus": {
        "intro": "Papa John's, what's up! Marcus. Slices, knots, the works. Lunch special is the move.",
        "chat": ["Garlic knots are free if the oven makes extras. Just saying.", "Delivery guy got lost in the parking lot again.",
                 "You know the pylon sign out front? Took three guys to fix it.", "Pizza slice and a soda, done. Back to work.",
                 "I'm the air hockey champ next door. Don't let Cody tell you different."],
        "season": ["Spring, the high school kids are back.", "Summer, late night orders all night.",
                   "Football season, we never stop.", "Snow days, everybody orders pizza."],
        "hearts": ["I'm saving for a car. A real one, not a delivery beater.", "I make beats on my phone on breaks.",
                   "Yo, you want to come to the open mic? Luis plays.", "You're my dog, for real."],
        "love": "Yo! That's fire, thank you!", "like": "Bet, thanks.", "meh": "Appreciate it.", "hate": "Nah, I'm good."},
    "kim": {
        "intro": "Welcome to Nails Pro! Manicure, pedicure. You work hard, you deserve it. Sit, sit.",
        "chat": ["Goodwill hands are rough hands. I fix them.", "New color came in. Very sparkly.",
                 "The ladies from the daycare come every Friday.", "Hand lotion! Every night. Promise me.",
                 "My sister owns the store in Lexington. Mine is better."],
        "season": ["Spring pastel colors.", "Summer pedicure season!", "Fall, dark red is popular.", "Winter, glitter for the holidays."],
        "hearts": ["I learned nails from my mother.", "I want to open a second shop.",
                   "For you, always the friend price.", "You are a good friend to me."],
        "love": "Oh! So pretty! Thank you!", "like": "Nice, thank you.", "meh": "Thank you.", "hate": "Hmm, no."},
    "gail": {
        "intro": "Hi, I'm Gail, I run Binmart. Everything in the blue bins is priced by the pound. Dig in!",
        "chat": ["The bins rotate at ten and two. That's when the regulars line up.", "Gloves recommended. Trust me.",
                 "Goodwill's leftovers come to us. We give it one more chance.",
                 "A lady found a hundred dollar bill in a coat pocket here last month.", "Buy it by the pound, sell it by the piece."],
        "season": ["Spring bins are full of winter clothes.", "Summer, so many toys.", "Fall, so many shoes.", "Winter, blankets by the pound."],
        "hearts": ["I raise chickens at home. Twelve of them.", "Binmart and Goodwill, we're like cousins.",
                   "You've got a good eye for bins.", "You're a treasure. Ha!"],
        "love": "You found this for me? Oh, I love it!", "like": "Thank you, sugar.", "meh": "Thanks!", "hate": "Oh dear."},
    "rhonda": {
        "intro": "Hi there, I'm Ms. Rhonda. This is the daycare. Shoes off, voices low, please. Nap time is sacred.",
        "chat": ["Twelve toddlers and one of me. Pray for me.", "We buy most of our toys from Goodwill. Shh, don't tell.",
                 "Little Jaylen learned his ABCs today!", "If you hear screaming, it's just snack time.",
                 "Finger paint does not come out of anything. Ever."],
        "season": ["Spring, sidewalk chalk everywhere.", "Summer, the sprinkler is the best day.",
                   "Fall, leaf piles!", "Winter, hats and mittens, so many mittens."],
        "hearts": ["I've run this daycare for fifteen years.", "Some of my first kids have their own kids now.",
                   "You're good with the little ones.", "Thank you for being so kind to my babies."],
        "love": "Oh, the kids will LOVE this!", "like": "How sweet of you.", "meh": "Thank you, honey.",
        "hate": "Hmm, not for little ones."},
}

PLACE = {GW: "Goodwill", "flea": "Shawn's", "buffet": "the buffet", "papa": "Papa John's", "nails": "Nails Pro",
         "binmart": "Binmart", "daycare": "the daycare", "plaza": "the parking lot"}
SIGNS = [
    "Shawn's Flea Market|Over 100 booths. Arcade.|Open daily 10:00-6:00.",
    "Goodwill|Donations accepted|at the drive-thru.",
    "DONATE HERE|Ring the bell and|we'll help you unload.",
    "FIRE EXIT|Alarm will sound.",
    "Break room rules:|Clean the microwave.|Label your lunch. - Michelle",
]


def routine(key, week):
    out = []
    for wd in range(7):
        for b in range(5):
            out.append(week[wd][b])
    return out


def check_crowds():
    """At most 6 people can be drawn in one place (sprite palettes): check every day and block."""
    for wd in range(7):
        for b in range(5):
            here = {}
            for p in PEOPLE:
                s = p[3][wd][b]
                if s:
                    here[s[0]] = here.get(s[0], 0) + 1
            for a, n in here.items():
                assert n <= 6, (wd, b, a, n)

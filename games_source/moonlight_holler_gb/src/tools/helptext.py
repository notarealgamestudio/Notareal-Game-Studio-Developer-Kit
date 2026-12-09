"""The Library guide.  Each topic is (title, unlock id text).  Text is wrapped to 18 columns and cut into 13-line pages.
Topic index = unlock bit (0..31).  Topics 0-9 are open from the first day; the rest unlock as the player discovers things."""
import textwrap

WIDTH = 18
LINES = 13

TOPICS = [
    ("Welcome", """Hi Rebecca! This is the Library guide.
Pick a topic and press A to read it. A turns the page, B goes back.
New topics appear here as you find new things. Look for Library tip! on the screen.
You can read the guide any time: START menu, then Guide."""),
    ("The top bar", """The bar along the top shows:
TOOLS: six boxes. The lit one is in your hand.
ENERGY: the green bar. Work spends it.
SKY: sun, cloud, rain or snow today.
CLOCK: the time of day.
FACE: your mood. Happy, ok or sad.
COINS: what you own.
Little messages pop up under the bar. They tell you what just happened."""),
    ("Your tools", """Press B to swap tools. Press A to use the one in your hand.
HAND: plants seeds, picks ripe crops, feeds pigs on the left pen and hens on the right pen.
CAN: waters tilled soil.
HOE: tills dirt into a plot.
SCYTHE: cuts ripe crops, 2 at a time. Also a better sword.
PICKAXE: breaks rocks in the mine and hits slimes hard.
ROD: fishing. Face water and press A."""),
    ("Farming basics", """1. Hoe the dirt.
2. Water it with the can.
3. With the hand, press A on it to plant a seed.
4. Water every day. Sleeping grows watered plants.
5. When a crop looks ripe, harvest with hand or scythe.
Rain waters the plots for you.
A dry plot does not grow. A plot of the wrong season will not grow either.
Crops go in your bag. Sell them at the store."""),
    ("Seeds + seasons", """Each pair of columns grows one kind. From the left: cucumber, pepper, lettuce, corn.
Hay grows in the lower patch.
Cucumber: spring, summer.
Pepper: summer, fall.
Lettuce: spring, fall.
Corn: summer, fall.
Hay: all year.
Winter grows only hay, so it is a good time to mine, fish and cook.
Seasons last 14 days. Seed packs are sold at Hobbs' store."""),
    ("Energy + sleep", """Tools and mining use energy. At zero you cannot work. Eat from your bag: START, Bag, then A.
Sleep in the bed in the trailer, your little home on the farm. Sleeping fills your energy and starts a new day.
If you stay up past 2 in the morning you pass out and wake up tired. Go to bed on time!
Food, happy moods and good sleep all help."""),
    ("Coins + shop", """Hobbs' General Store is in the village, east of the farm. Talk to Hobbs behind the counter.
SELL crops and finds. BUY seed packs, pig treats and hen feed.
The shop also has Upgrade tool, once you have coins and ore.
Selling crops sells all you carry, so keep some back to feed the pigs!"""),
    ("Pigs + hens", """Your pigs live in the west pen and your hens in the east pen.
Stand in the pen with the hand and press A to feed.
Pigs eat cucumber, lettuce, pepper, hay or glow caps. Hens eat corn.
Happy pigs and hens are worth it. Happy hens lay eggs while you sleep.
The more you care, the better the Animal skill grows.
Treats from the store make them extra happy."""),
    ("Getting around", """FARM: your home. Exits lead east and south.
EAST road: the village. Store, Library, notice board, well, Daisy and Wendell.
SOUTH road: the lake. Gus lives there.
From the lake: the mine door is north in the rocks. The old windmill is down the trail to the west.
North of the farm: the bunkhouse.
The trailer is your little home on the farm: stove, bed, arcade and air hockey."""),
    ("Saving + menu", """Press START for the menu: Bag, Farm report, Crew, Bunkhouse, Breeding book, Save game, Sound and Guide.
SAVE GAME writes your progress. Do it before you turn the console off. The game does not save on its own.
Farm report: press A to flip through skills, pigs, friends, mood and the hutch.
Sound: left and right change the volume."""),
    ("The mine", """The Whisper Mine is north of the lake. Bring the pickaxe!
Each floor has rocks to smash. Hit one with the pickaxe to get stone, copper, iron, gold and gems.
One rock hides a ladder. Break it, then step to the ladder and press A to go down.
Walk back through the bottom door to go up. Rocks grow back each day.
Slimes bump you and take energy. Hit them with the pickaxe or scythe."""),
    ("Mine floors", """There are 50 floors, and the deeper you go the harder it gets.
MONSTERS: slimes from the start. Bats from floor 10 are fast and flutter. Crabs from 20 are slow and tough. Ghosts from 35 drift through rocks.
Deep monsters hit harder and carry ore.
GEMS: rubies from floor 12, emeralds from 22, sapphires from 32 and rare moonstones from 42. They sell for a lot!
Mining skill adds luck.
Each floor keeps track of which rocks you broke today.
Bring a snack: glow caps and food refill energy. A full bar lets you dig deeper.
Slimes drop coins, stone or glow caps.
Copper, iron and gold ore pay for tool upgrades at Hobbs' store."""),
    ("Fishing", """Equip the rod with B. Face the water and press A to cast. Stand still!
Wait for the message BITE! and press A quickly.
Then a bar of dashes shows an x sliding across. Press A when the x is over the O marks to catch the fish.
Fish: bluegill, carp, catfish, trout, and a rare golden carp.
Sell fish at the store, or cook them. Fishing skill makes it easier."""),
    ("Foraging", """Sparkles on the ground mean something is growing wild: leeks, berries, mushrooms, snowdrops.
Face the sparkle and press A. Any tool will work.
What you find depends on the season and the place. Lake, windmill and village all have spots.
They return the next day.
Wild food gives energy and is great in the kitchen. It trains Foraging."""),
    ("The windmill", """The old mill is on the west trail from the lake. Guests wander in and out.
A wild guinea pig turns up there every few days. Rare ones are in the mix!
The mill grinds corn and hay into pellets. Step up to the mill and press A to grind.
Pellets are a favorite treat for wild pigs."""),
    ("Wild pigs", """Walk up slowly to a wild guinea pig. It will bolt if you rush.
Hold a treat in your bag: veggies or pellets. Press A beside it to give one.
Feed it a few times and it will trust you. Then pick:
TAKE IT HOME to add it to your hutch.
LET IT BE WILD and a colony grows in the meadow that leaves gifts.
Each pig has two varieties of the eleven. See Hutch + babies."""),
    ("Hutch + babies", """START, Farm report, A until you reach the hutch. It holds six pigs.
Press A on one pig, then A on a second to breed them. A baby arrives after a few days.
A baby takes one variety from each parent. Pigs always carry exactly two varieties, so there are 66 looks to collect.
LEFT and RIGHT rename a pig. SELECT sets one free into the meadow.
Keep the hutch tidy to make room."""),
    ("Friends + gifts", """Talk to people with A. Six friends live here: Pearl, Daisy, Wendell, Gus, Hobbs at the store and Ivy at the Library. Each visit builds hearts. Hearts grow faster with gifts.
Once a day you can give a gift. After you talk, a gift menu opens. Pick something from your bag and press A.
Everyone has loves, likes and okays. Loved gifts earn the most hearts.
As hearts grow, each friend tells you a new chapter of their life. There are five each, and the last one comes with a gift. Look for New story! Their lore count is in the Farm report. Hobbs and Ivy take a gift if you carry something they like and talk to them a second time in a day.
The Farm report shows your hearts."""),
    ("Story choices", """Sometimes a friend asks for advice. Pick an answer with up and down, then press A.
There is no wrong answer, but each one changes how they feel.
Your answer is remembered. It can change what they say later, and how much they give back.
Keep talking to friends and watch for new stories."""),
    ("Kitchen + jar", """The stove is in the trailer, just inside the door. Face it and press A.
COOK a meal from what is in your bag. Meals give far more energy than raw food, and lift your mood.
Salad, stew, cornbread and fish fry.
The JAR turns crops into pickles, hot sauce, slaw or relish. Left and right choose what to make.
Come back the next day to collect it. Preserves sell for more."""),
    ("Mood + whims", """You get hungry and bored as the day goes by. The lower of the two decides your mood.
Happy: bigger energy bar. Sad: a smaller one.
Eat to fix hunger. Fish, gift, play arcade or air hockey for fun.
A WHIM is a small daily wish, like Catch a fish. Do it for a coin reward and a fun boost.
Check the mood page in the Farm report to see your whim."""),
    ("Skills", """Using things trains five skills: farming, mining, foraging, animals and fishing.
Each one levels up as you work.
Higher levels cost less energy. At level 5 farming and mining sometimes give double.
Fishing makes the bar easier. Animals makes pigs happier.
See the skill page in the Farm report."""),
    ("Tool upgrades", """At Hobbs' store pick Upgrade tool.
Each tool has three levels. The cost is coins plus ore: copper, iron, then gold ore from the mine.
Better tools use less energy. A better rod gets bites faster.
It costs 150, 400, then 900 coins.
Hold the tool you want to upgrade first. B cycles tools. Then pick the shop line."""),
    ("Notice board", """The board in the village square lists three requests from neighbors.
Bring what they want and press A on that line to fill it.
You are paid coins, and sometimes a surprise.
New requests are posted every few days."""),
    ("Festivals", """The 14th day of every season is a festival. The game opens it when you wake up.
SPRING: pig show. Pick your best pig.
SUMMER: fish derby. Enter your best fish.
FALL: harvest fair. Show off your crops.
WINTER: moon feast. Bring something you cooked.
Win a ribbon and a coin prize. Keep a good entry safe for the day!"""),
    ("Hiring crew", """Daisy and Wendell will work on your farm once you help them. Do their favors and talk to them again.
When they offer to work for coins, say yes. They then live in the bunkhouse.
Then START, Crew, and press A to pick each helper's job: water, harvest, plant, feed, forage or rest.
They work while you play."""),
    ("Aspirations", """Three long goals reward you with coins as you pass milestones.
FARMER: harvest crops.
RANCHER: collect pigs.
EXPLORER: smash rocks and slimes in the mine.
Each has three tiers. The reward grows with every tier.
See them on the mood page of the Farm report."""),
    ("Weather", """Sun, clouds, rain and snow change from day to day.
Rain waters your plots. You save time and energy!
Snow means winter. Nothing grows but hay.
Weather is shown by the sky icon in the top bar."""),
]


def pages_for(text):
    lines = []
    for para in text.split("\n"):
        wrapped = textwrap.wrap(para, WIDTH, break_long_words=False) or [""]
        lines.extend(wrapped)
        lines.append("")
    while lines and lines[-1] == "":
        lines.pop()
    out = []
    i = 0
    while i < len(lines):
        chunk = lines[i:i + LINES]
        # do not start a page with a blank line
        while chunk and chunk[0] == "" and i < len(lines):
            i += 1
            chunk = lines[i:i + LINES]
        out.append(chunk)
        i += LINES
        if not chunk:
            break
    return [c for c in out if c]


def build(font_chars):
    """-> (blobs per topic, titles, page_count). Each page is LINES*WIDTH bytes, space padded."""
    blobs, count, titles = [], [], []
    for title, text in TOPICS:
        assert len(title) <= 16, title
        titles.append(title)
        pages = pages_for(text)
        assert 1 <= len(pages) <= 4, (title, len(pages))
        count.append(len(pages))
        blob = bytearray()
        for page in pages:
            page = page + [""] * (LINES - len(page))
            for line in page:
                assert len(line) <= WIDTH, line
                for ch in line:
                    assert ch in font_chars, f"{title}: bad char {ch!r} in {line!r}"
                blob += line.ljust(WIDTH).encode("ascii")
        blobs.append(bytes(blob))
    assert len(TOPICS) <= 32
    return blobs, titles, count

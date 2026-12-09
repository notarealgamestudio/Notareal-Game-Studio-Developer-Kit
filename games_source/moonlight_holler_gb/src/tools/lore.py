"""Villager lore chapters (unlocked by friendship), seasonal chatter and extra events.  Person order: Pearl, Daisy, Wendell, Gus, Hobbs, Ivy."""

LORE = {
    "P": [
        [["Rebecca, I came to", "the Holler in this", "trailer, years back."], ["Just me and my late", "Clyde's old truck.", "Quiet, but home."]],
        [["Clyde named this", "place Moonlight", "Holler. Said the"], ["moon hangs lowest", "right here. On clear", "nights, you could pet it."]],
        [["Clyde kept pigs.", "Said a happy piggy", "is a lucky piggy."], ["The wild ones out at", "the windmill? Kin to", "his herd, I'd bet."]],
        [["Every fair day we", "danced. Clyde stepped", "on my toes. Every time."], ["I'd give a year of", "my life to be stepped", "on once more, hon."]],
        [["I never told a soul.", "Clyde buried a tin", "under the old windmill."], ["I can't dig no more.", "Spend it on the farm,", "hon. It's yours. +150g"]],
    ],
    "D": [
        [["Mama runs the soup", "kitchen. I'm saving", "up to see the ocean."], ["Never seen one! Just", "lakes and our creek.", "Is it really big?"]],
        [["I sneak into the", "old mine sometimes.", "It whispers. Odd, huh?"], ["It sounds like it's", "counting. Seven...", "eight... nine..."]],
        [["Mama says the whispers", "are just wind in the", "shafts."], ["But it says my name.", "Only mine. Please", "don't tell Mama."]],
        [["I counted all the way", "to fifty. That's how", "deep the mine goes!"], ["At fifty it said, come", "see the moon. I got", "scared and ran home."]],
        [["Will you go with me", "someday? I want to", "hear what it says."], ["Take this ruby. It's", "my luck charm. Be", "brave for both of us."]],
    ],
    "W": [
        [["I farmed alone for", "thirty years. Hens", "are decent company."], ["They don't talk back", "much. You, though,", "talk right at me."]],
        [["I used to run a bank", "in the city. Hated", "every minute of it."], ["Came here with one", "suitcase and one hen.", "Her name was Dot."]],
        [["Dot lived eleven", "years. Longest living", "hen in the county."], ["Buried her under the", "oak by my coop. Don't", "tell Hobbs I cried."]],
        [["That loan I took?", "Bought this land. Hobbs", "vouched for me."], ["Never forgot it. He", "says he didn't do it", "for money. Hm."]],
        [["I left the city 'cause", "I forgot how to rest.", "Here I remember."], ["You helped, Rebecca.", "Buy yourself some fun.", "+120g. No arguing."]],
    ],
    "G": [
        [["Owsley Fork Lake.", "My granddad named it", "after himself. Vain."], ["The fish don't care.", "They bite when they", "please. Like cats."]],
        [["I collect fossils.", "Dug them from the lake", "bed when it ran low."], ["Shells big as dinner", "plates. Way up here,", "no sea. Odd."]],
        [["Daisy wants an ocean.", "Long ago this was all", "sea. That's my theory."], ["I never told her. A", "kid should find out", "on her own."]],
        [["On still nights the", "lake glows. Not the", "fish. The water."], ["Moon in the sky, moon", "in the lake. Both look", "back at you. Eerie."]],
        [["I found a stone at", "the lake bottom. Blue.", "Warm as bread."], ["Take it, Rebecca. It", "hums near you. A", "sapphire, I think."]],
    ],
    "H": [
        [["Hobbs' General Store.", "Third generation. My", "gran stocked it first."], ["She sold nails, jam,", "and lanterns. Mostly", "lanterns. Dark nights."]],
        [["Everybody owes me a", "little. I like that.", "It brings them back."], ["Folks need a reason", "to say hi. Even the", "grumpy ones."]],
        [["The sign used to say", "Moon Mart. Gran got", "teased. Changed it."], ["She never said why", "she picked it. She'd", "just wink and sell a lamp."]],
        [["Gran kept a ledger.", "Odd entries. Moon", "seeds, paid in full."], ["Who paid? No name.", "Just a drawing of", "a little round hat."]],
        [["Take this ledger page.", "Ivy can read the old", "script. Ask her."], ["And a thank you. You", "made the Holler busier.", "+200g. Ha!"]],
    ],
    "I": [
        [["I'm Ivy. I keep the", "Library. Every book", "was donated."], ["Nobody remembers who", "wrote half of them.", "That's the fun part."]],
        [["The oldest book is a", "diary. The Founders", "came by wagon."], ["First entry: the sky", "opened and dropped", "seeds. Moon seeds."]],
        [["The diary mentions a", "lady who walked down", "from the moon."], ["She asked for one", "thing. A garden that", "never goes to sleep."]],
        [["Hobbs' ledger names", "her too. The same", "round hat, drawn."], ["I think she comes", "back when someone", "tends the moon seeds."]],
        [["Rebecca. You tend", "them. Seeds, pigs, all", "of it. She sees you."], ["Take this. It was in", "the mill, wrapped in", "a round hat. Moonstone."]],
    ],
}

SEASON = {
    "P": [["Spring! Cucumbers", "and lettuce. Plant", "before the crows."], ["Hot as a skillet.", "Water at dawn, hon.", "Hens like shade."], ["Fall harvest, hon.", "Corn and peppers.", "Pie weather."], ["Cold nights. Mind", "your piggies. Extra", "hay and a blanket."]],
    "D": [["Spring! The creek", "is loud. I picked", "my first leeks."], ["Mama's pickling all", "day. The house", "smells like dill."], ["Leaves everywhere!", "I made a pile. Jump", "in with me sometime."], ["Snow! I built a pig", "out of snow. It's", "kinda lumpy."]],
    "W": [["Spring chicks. Peep", "peep peep. All day.", "I'm not complaining."], ["Hens go off lay in", "this heat. Shade and", "water. Mind them."], ["Corn's in. Best", "crop I ever grew.", "Dot would approve."], ["Cold. My bones talk.", "The hens huddle up.", "Wise girls."]],
    "G": [["Ice is gone. The", "trout are hungry", "and a little dumb."], ["Lake's warm. Carp", "sulk deep. Fish the", "morning, kid."], ["Leaves float on the", "water like little", "boats. I like it."], ["Ice on the edge.", "Fish are sleepy.", "So am I. Zzz."]],
    "H": [["Seed packs are", "flying off shelves.", "Spring fever, huh?"], ["Cold drinks sell", "faster than lanterns.", "Gran'd be shocked."], ["Harvest rush! Bring", "your crops, I'm", "buying, I'm buying."], ["Quiet season. I", "read the ledger. And", "nap. Mostly nap."]],
    "I": [["Spring cleaning at", "the Library. Found", "a pressed violet."], ["Too hot to read?", "Never. Sit by the", "window, it's breezy."], ["Rainy fall days are", "the best for books.", "Come borrow one."], ["Winter reading by", "the lamp. Snow on", "the windows. Bliss."]],
}

EXTRA = {
    "EV_HOBBS": [["You buy, you chat.", "You're good for", "business and soul."], ["Here's a bonus from", "the till. +80g. Don't", "tell the others."]],
    "EV_IVY": [["You read the guide!", "You might be my", "favorite patron."], ["Take this ruby from", "the lost-and-found.", "Finders keepers."]],
    "GIFT_OFFER": [["Oh? Something for", "me, Rebecca?", "How kind!"]],
}


import re
import textwrap


def _fix(pages):
    out = []
    for page in pages:
        text = " ".join(page)
        text = re.sub(r"\+(\d+)g", r"+\1 coins", text)
        lines = textwrap.wrap(text, 18, break_long_words=False)
        for k in range(0, len(lines), 3):
            out.append(lines[k:k + 3])
    return out


def add_to(dialogs):
    for key in "PDWGHI":
        for i, pages in enumerate(LORE[key], 1):
            dialogs[f"LORE_{key}{i}"] = _fix(pages)
    for key in "PDWGHI":
        for i, page in enumerate(SEASON[key]):
            dialogs[f"SEA_{key}{i}"] = _fix([page])
    for k, v in EXTRA.items():
        dialogs[k] = _fix(v)

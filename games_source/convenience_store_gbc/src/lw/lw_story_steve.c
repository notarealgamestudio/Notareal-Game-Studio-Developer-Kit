/* Story, part 4: Steve's texts and the Journal objective for every chapter (both grow each milestone). */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

void steve_talk(void) BANKED {
    if (!FLAG(F_SESSION1)) {
        SAY("STEVE", "Yo, you actually going to that therapist? Dr. Vane. Her office is on Bridgeport, by Gravelly Lake.\n"
                     "Go, man. You've been looking at the store cameras like they owe you money.");
        MSG("SEE DR. VANE");
        return;
    }
    if (gs.chapter == 1) {
        SAY("STEVE", "How'd it go with the shrink? You look like she rearranged your furniture. Go home and sleep, man.");
        return;
    }
    if (gs.chapter == 3) {
        if (FLAG(C_FIRST + 3)) SAY("STEVE", "I saw the video. Those Tinychat goons don't know you. I do. Talk to me before you go down a hole.");
        else SAY("STEVE", "Somebody posted your meltdown on Tinychat. Don't read the comments. Seriously. ...You're gonna read them.");
        return;
    }
    if (gs.chapter == 2 && !FLAG(F_HALLU1)) {
        SAY("STEVE", "Bro. You look like you haven't slept in a week. Go open the shop, routine helps.");
        return;
    }
    if (gs.chapter == 2 && !FLAG(F_SESSION2)) {
        SAY("STEVE", "Yo, people are saying you were fighting nothing behind your counter. Somebody posted it. You good?");
        return;
    }
    if (gs.chapter == 5) {
        SAY("STEVE", "Everybody wants a piece of you now. The street crew, the suit, the Tinychat freaks. Hear them out. Sign nothing.");
        return;
    }
    if (gs.chapter >= 6 && !FLAG(F_M1_DONE)) {
        if (!FLAG(F_M1_ACTIVE)) {
            SAY("STEVE", "Moonlight Holler crates just came in. Sharma wants his share. Take your blue pickup, it's parked on South Tacoma Way.\n"
                         "Press B next to it to get in. Hold A to floor it. Don't run anybody over, bro.");
            FLAG_SET(F_M1_ACTIVE);
            MSG("PICKUP > SHARMA");
        } else {
            SAY("STEVE", "Pickup. Crates. Sharma's lot. Follow the marker.");
        }
        return;
    }
    if (FLAG(F_PHONE_TAKEN)) {
        SAY("", "Rhett has your phone.");
        return;
    }
    if (gs.chapter == 7) {
        if (FLAG(F_RHETT_STAY)) SAY("STEVE", "Who's this Rhett guy? You've been weird since you moved in with him. Call me. Please.");
        else SAY("STEVE", "Atlanta, bro? Text me every day. I mean it. Every day.");
        return;
    }
    if (gs.chapter == 8 && !FLAG(F_TABLE)) {
        SAY("STEVE", "I'm proud of you, man. Walking out of there? Bravest thing I've ever seen.\n"
                     "I called Ben. And Samurai's driving down from Nashville. They're in your hotel room on Peachtree. Go.");
        MSG("HOTEL: BEN+SAMURAI");
        return;
    }
    if (gs.chapter == 8) {
        SAY("STEVE", "Ben and Samurai? Good. Those two never took a dime off you. Remember that when everybody else is handing you stuff.");
        return;
    }
    if (gs.chapter == 9) {
        if (FLAG(F_DETECT_ON)) SAY("STEVE", "You scanning ME with that app? ...What'd it say. No. Don't tell me. I'm a real dude, Austin. I promise.");
        else SAY("STEVE", "Lost a tail in Atlanta, huh? Look at you. Grave sent you some app? Be careful with that, bro.");
        return;
    }
    if (gs.chapter >= 11) {
        if (FLAG(F_BASQ_BOUGHT)) SAY("STEVE", "You bought a PAINTING? With what money? ...Price's? Bro. That's how they get you.");
        else if (FLAG(F_BASQ_BURNED)) SAY("STEVE", "You burned a forty-thousand-dollar painting in a parking lot. I've never been prouder or more confused.");
        else if (FLAG(F_ANJ2)) SAY("STEVE", "Your mom told my mom about Anjali. Everybody's mom knows. Don't mess this up.");
        else SAY("STEVE", "Whatever those doctors told you in that studio, I don't trust them. Never did. I'm handling it.");
        return;
    }
    if (gs.chapter >= 10) {
        if (FLAG(F_ACT_RECRUIT)) SAY("STEVE", "Sharma says a barista texted him a warning before a crew hit the strip. A BARISTA. Your network's real, bro.");
        else if (FLAG(F_ACT_EXPOSED)) SAY("STEVE", "That list is everywhere. My cousin's on it. He's a mailman, Austin. Just a mailman.");
        else SAY("STEVE", "You let them go? ...Yeah. Yeah, I think that was right.");
        return;
    }
    if (gs.chapter >= 6 && FLAG(F_DANI_HIT) && gs.probation) {
        SAY("STEVE", "Bro. Dani? With a CAR? ...Keep your head down till probation's over. Every cop in Lakewood knows your face now.");
        return;
    }
    if (gs.chapter >= 6 && FLAG(F_DANI_NIGHT) && !FLAG(F_DANI_TOLD)) {
        SAY("STEVE", "You and Dani? Again? ...Portland, huh. You good? Actually good?");
        return;
    }
    if (gs.chapter >= 6) {
        if (FLAG(F_M2_DONE)) SAY("STEVE", "You're doing jobs for the suit now? Mission passed, for whom, bro. Think about it.");
        else SAY("STEVE", "Crates delivered. Sharma's happy. The suit's been asking for you outside the store though.");
        return;
    }
    if (story_stage == 0 && FLAG(F_TOLD_STEVE)) {
        SAY("STEVE", "Thanks for telling me all that. I don't know what's real, man. But I know you, and you're not alone in it.");
    }
    switch (story_stage) {
    case 0:
        SAY("STEVE", "Yo Austin. You hear? They robbed Sharma Spice again. Third time this month.\n"
                     "Old man's scared to open up. Go see him, he's two doors down.");
        story_stage = 1;
        MSG("NEW TASK");
        sv_autosave();
        break;
    case 1:
        SAY("STEVE", "Sharma Spice. South of your store. Go, I'll watch the block.");
        break;
    case 2:
        SAY("STEVE", "Catch those shoplifters at your counter, man. Walk right into them. You got this.");
        break;
    case 3:
        SAY("STEVE", "The mandir's down past the clinic. Pandit-ji's got everybody talking.");
        break;
    default:
        SAY("STEVE", "HDL, bro. Look at us. Next stop Tacoma. They got bigger problems up there.");
        break;
    }
}

void story_steve(void) BANKED {
    steve_talk();
}

void story_journal(void) BANKED {
    strcpy(ui_name, "JOURNAL");
    if (gs.chapter == 0) {
        strcpy(ui_text, "Run the shop. Serve customers, keep the shelves stocked, watch for thieves. Steve says I should get out more.");
        ui_dialog();
        return;
    }
    if (!FLAG(F_SESSION1)) {
        strcpy(ui_text, "First Session with Dr. Odile Vane today. Her office is on Bridgeport Way, south shore of Gravelly Lake.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 1) {
        strcpy(ui_text, "That Session got under my skin. Go home and sleep. Mom's place, north-west, past the park.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 2 && !FLAG(F_HALLU1)) {
        strcpy(ui_text, "Nightmares again. Scripts I don't remember agreeing to. Open up Quick Mart. Routine.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 5) {
        strcpy(ui_text, "Faction contacts are waiting outside Quick Mart. Neutral ground. Hear out Teo and Harlan Price. Check Tinychat too.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 7) {
        if (!FLAG(F_QM2_SEEN)) strcpy(ui_text, "New state. Same script. Find Quick Mart #2 downtown, east of Peachtree.");
        else if (!FLAG(F_RHETT_STAY)) strcpy(ui_text, "Rhett, from school, keeps offering his couch. The Lofts, east side. Everybody else keeps writing my lines. Maybe he won't.");
        else if (!FLAG(F_PHONE_BACK)) strcpy(ui_text, "Rhett's loft. He says I need a break from screens. He says a lot of things about who I am. I can't tell which thoughts are mine.");
        else strcpy(ui_text, "I have my phone back. Steve is on the line. The front door is right there.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 8) {
        if (!FLAG(F_TABLE)) strcpy(ui_text, "I got out. Steve called in Ben and Samurai. They're waiting in my hotel room, Peachtree, by Quick Mart #2.");
        else if (!FLAG(F_TAIL_STARTED)) strcpy(ui_text, "Samurai says a gray Ledger sedan is parked outside the hotel. Walk out and lose it.");
        else strcpy(ui_text, "Lose the tail: wait it out, duck into Quick Mart #2, or use a tool. Busted means starting from the hotel again.");
        ui_dialog();
        if (!FLAG(F_BOARD_DOWN) && FLAG(F_BOARD_KEPT)) {
            strcpy(ui_text, "The red string is still on my board. Ben says I can cut it any time.");
            ui_dialog();
        }
        return;
    }
    if (gs.chapter == 9) {
        if (!FLAG(F_DETECT_ON)) strcpy(ui_text, "Grave put an Actor Detector on my phone. Phone, Apps. Turn it on and talk to strangers.");
        else if (!FLAG(F_EXTRA1)) strcpy(ui_text, "Someone in a white mask keeps showing up on the Basement feeds. The downtown park, by the Moonlight Holler stand.");
        else if (!FLAG(F_EXTRA2)) strcpy(ui_text, "The Extra said they'd try the store. Quick Mart #2. The wrong shelf.");
        else if (!FLAG(F_SCAN3) || !FLAG(F_BROKE)) strcpy(ui_text, "Scan three people. Break at least one script. Then go see grave in the Basement.");
        else strcpy(ui_text, "I've seen enough. Grave's waiting in the Basement. Expose them, recruit them, or let them be.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 10) {
        strcpy(ui_text, FLAG(F_ATL_ARRIVED) && world_return_map != MAP_LAKEWOOD
                            ? "Somebody is directing this. Dr. Vane texted: 'Come home, Austin. Tonight we shoot.' Fly home from the airport kiosk, then her office."
                            : "Dr. Vane's office on Bridgeport Way. 'Tonight we shoot.' Sharma's been asking for me too.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 13) {
        strcpy(ui_text, map_id == MAP_BLACKSITE || map_id == MAP_SET
                            ? "The hangar in the middle of the blacksite. The Set is inside. They're waiting. Every road out is a kind of jouissance."
                            : "The JBLM gate on Bridgeport is open now. The blacksite. The hangar. The Set.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 12) {
        strcpy(ui_text, "Flows of Capital. Open the Wallet (Phone, Apps) and fight the market war: three days, pump one, dump one. Then the bets come due.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 11) {
        strcpy(ui_text, FLAG(F_TRADED) ? "I've traded. Dr. Vane wants Session Four. On money. Her office on Bridgeport Way."
                                       : "Price put a Wallet on my phone (Apps). Buy, sell, watch the number. Everyone's rich now, or says they are.");
        ui_dialog();
        if (!FLAG(F_BASQ_DONE) && FLAG(F_BASQ_HINT)) {
            strcpy(ui_text, "Mrs. Okafor's estate sale is still on. The last house past the police station.");
            ui_dialog();
        }
        return;
    }
    if (gs.chapter >= 10) {
        strcpy(ui_text, "Somebody hires actors to play the themes. The Gaze. The Other. The Real. Somebody is directing this. (Chapter 10 is still being built.)");
        ui_dialog();
        return;
    }
    if (gs.chapter >= 6) {
        if (!FLAG(F_M1_DONE)) strcpy(ui_text, "GTA isn't just a game. It's a simulation of race, power and economy. Steve has a delivery job for the pickup.");
        else if (!FLAG(F_M2_DONE)) strcpy(ui_text, "Mission passed. System reinforced. The Script Layer is on my phone now. Harlan Price wants a favor outside Quick Mart.");
        else strcpy(ui_text, "Mission passed. For whom? Next: the Link light rail to SeaTac, from the bus stop on South Tacoma Way.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 3) {
        strcpy(ui_text, "Homework: write down every coincidence. Talk to strangers. Check the van on Steilacoom, the camera across from the shop. Tinychat is talking about me. Then link clues on the case board.");
        ui_dialog();
        return;
    }
    if (gs.chapter == 2 && !FLAG(F_SESSION2)) {
        strcpy(ui_text, "Something came out of the phone game and stood behind my register. Tell Dr. Vane? Or Dr. Anand at the clinic?");
        ui_dialog();
        return;
    }
    switch (story_stage) {
    case 0:
        strcpy(ui_text, "Next Session: next week. Steve's been texting about something on South Tacoma Way. He's by the bench outside.");
        break;
    case 1:
        strcpy(ui_text, "Sharma Spice got robbed again. Go see Mr. Sharma, two doors south of Quick Mart.");
        break;
    case 2:
        strcpy(ui_text, "Catch three shoplifters at Quick Mart. Walk into them before they reach the door.");
        break;
    case 3:
        strcpy(ui_text, "Mr. Sharma says the shopkeepers meet at the mandir. Pandit-ji asked for me.");
        break;
    default:
        strcpy(ui_text, "The Hindu Defense League is real now. Everyone wants me to lead the watch. Dr. Vane's next session is coming up.");
        break;
    }
    ui_dialog();
}

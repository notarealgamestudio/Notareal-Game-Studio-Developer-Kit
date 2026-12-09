/* Chapter 10, "The Gaze and the Scene" (panel 10): "She hires paid actors to highlight Lacan's key themes."
 *
 * Austin flies home. Dr. Vane's office wall slides away: behind it is her studio, and her partner, Dr. Silas
 * Marrow (fictional, like her), who "keeps the cameras on".
 *  1. The five Registers, each a short scene with a paid actor and a choice: Gaze, Other, Real, Symbolic,
 *     Imaginary. Each choice is remembered (reg_pick) and shifts Reality.
 *  2. Austin directs a scene himself: camera, line, cut. This unlocks the Gaze (F_GAZE).
 *  3. Session Three, "On Jouissance": the analysts' conversation that the final chapters turn on. Pleasure has a
 *     limit; jouissance is what happens past it. The symptom is enjoyed. The superego says Enjoy! Surplus-
 *     enjoyment. Every faction is selling a way to enjoy. "Which one will you pay for?"
 *  4. The Magritte-style card, "CECI N'EST PAS MOI." Then Chapter 11.
 * Dr. Vane is never confirmed to be the Director here; she just never denies it.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

void ch10_spawn(void) BANKED {
    lw_actor_t *a;
    if (gs.chapter < 10 || FLAG(F_ANALYSTS_GONE)) return;
    a = actor_add(A_STORY, MPOS(8, 3), SPAL_COP, T_MARROW);
    if (a) a->dir = DIR_LEFT;
}

/* ---------------------------------------------------------------- the five Registers */
static void reg(const char *card, const char *actor, const char *line, const char *menu, const char *after0,
                const char *after1, uint8_t flag, int8_t r0, int8_t r1) {
    uint8_t c;
    strcpy(ui_text, card);
    text_card(1);
    st_backdrop();
    SAY(actor, line);
    c = st_choose("YOUR LINE", menu);
    if (c == 1) {
        FLAG_SET(flag);
        reality_add(r1);
        SAY("DR. VANE", after1);
    } else {
        reality_add(r0);
        SAY("DR. VANE", after0);
    }
}

static void registers(void) {
    reg("REGISTER ONE:||THE GAZE", "ACTOR", "(An actor stands in the dark at the back of the stage. Every camera on the rig turns to face you.)",
        "Stare back\nLook away",
        "Good. The gaze is not the eye looking at you. It is the stain in the picture that tells you you're in it. You found it.",
        "You can look away. The picture keeps looking. That is what a gaze is.", F_REG_GAZE, 2, -2);
    reg("REGISTER TWO:||THE OTHER", "ACTOR", "(She holds out an empty envelope.) What do they want from me? What do they WANT?",
        "Ask her\nGive them it",
        "Desire is the desire of the Other, Austin. You never knew what you wanted. Only what they wanted you to want.",
        "You'd give them anything to stop not knowing. That's how every faction got you in the room.", F_REG_OTHER, 1, -3);
    reg("REGISTER THREE:||THE REAL", "ACTOR", "(He opens his mouth. Nothing comes out. A tone gets louder and louder until the lights shake.)",
        "Say Atlanta\nStay silent",
        "You tried. The words broke. That's the Real: what won't go into words and won't stop coming back.",
        "Silence. 'Some things happened there I still don't have words for.' That card is the Real, Austin. You already wrote it.", F_REG_REAL, -2, 3);
    reg("REGISTER FOUR:||THE SYMBOLIC", "ACTOR", "(A judge's robe, a gavel, a contract with your name already typed on it.) Sign here. Everyone does.",
        "Sign it\nTear it up",
        "You were born into the law, the names, the contracts. Signing just makes it official. Marrow loves a signature.",
        "Torn. Cute. The Symbolic doesn't need your signature, Austin. It just needs you to keep talking.", F_REG_SYMBOL, -1, 2);
    reg("REGISTER FIVE:||THE IMAGINARY", "MIRROR", "(A full-length mirror. Your reflection is wearing a crown and smiling like it knows something.)",
        "Smile back\nBreak it",
        "The ego is a picture you fell in love with. Every faction is selling you a better picture of yourself.",
        "Seven years' bad luck. Or seven years without that picture telling you who you are.", F_REG_IMAG, -3, 4);
}

/* ---------------------------------------------------------------- Austin directs */
static void direct(void) {
    uint8_t cam, line;
    strcpy(ui_text, "NOW YOU DIRECT.||ONE SCENE.|ONE ACTOR.|YOUR CAMERA.");
    text_card(0);
    st_backdrop();
    SAY("DR. MARROW", "Here's the actor. Here's the rig. Point the camera. Give her a line. Then say cut. That's all power ever is.");
    cam = st_choose("CAMERA", "Wide shot\nClose up\nOverhead");
    line = st_choose("HER LINE", "I'm sorry\nI'm watching you\nSay nothing");
    strcpy(ui_name, "THE SCENE");
    strcpy(ui_text, cam == 0 ? "Wide: a small woman alone on a huge stage. " : cam == 1 ? "Close: every line in her face. " : "From above: she looks like evidence. ");
    strcat(ui_text, line == 0 ? "She says she's sorry, to no one, and it sounds true." : line == 1 ? "She says 'I'm watching you' and the crew goes quiet." : "She says nothing. It's the loudest take of the night.");
    ui_dialog();
    st_choose("", "CUT");
    SAY("DR. VANE", cam == 2 ? "Overhead. Like Rhett's camera. You learned that from him." : "See? You decided where the camera points. Now you know how it feels.");
    SAY("AUSTIN", "...It felt good. That's what scares me.");
    FLAG_SET(F_GAZE);
    MSG("THE GAZE");
}

/* ---------------------------------------------------------------- Session Three: on jouissance */
static void session3(void) {
    uint8_t c;
    strcpy(ui_text, "SESSION THREE||ON JOUISSANCE");
    text_card(1);
    st_backdrop();
    SAY("DR. VANE", "Sit, Austin. The couch is where it was. Let's talk about the word you've been avoiding.");
    SAY("DR. VANE", "Pleasure has a limit. You eat, you're full, you stop. Jouissance is what happens when you keep going past the limit and it hurts and you don't stop.");
    SAY("DR. MARROW", "Freud called it beyond the pleasure principle. Lacan gave it a French name so people would pay to hear it.");
    SAY("DR. VANE", "You don't suffer your symptom, Austin. You enjoy it. The cameras, the scripts, the red string. That's why you won't give them up.");
    c = st_choose("AUSTIN", "That's sick\nMaybe\nWhat do you get?");
    if (c == 0) {
        SAY("DR. VANE", "Yes. Jouissance is always a little sick. That's how you know it's real.");
    } else if (c == 1) {
        SAY("DR. VANE", "Maybe. The first honest word you've said on that couch.");
        reality_add(2);
    } else {
        SAY("DR. MARROW", "Ha. He's learning. Plus-de-jouir, Austin. Surplus enjoyment. Marx found surplus value in the factory. We find it in you.");
        SAY("DR. VANE", "Every Session you pay for, every clip they post of you. Somebody squeezes a little enjoyment out of your suffering. Usually me.");
        reality_add(-2);
    }
    SAY("DR. VANE", "The superego has one command, and it isn't 'be good.' It's 'Enjoy!' Enjoy your job, your city, your breakdown. Enjoy, or else.");
    SAY("DR. MARROW", "And every faction out there is selling a way to do it. Power. Money. The law. A wife and a mortgage. Disappearing. Even dying, for some people.");
    SAY("DR. VANE", "So the only question left for the last chapters is simple. Which jouissance will you pay for?");
    SAY("AUSTIN", "And if I don't want any of them?");
    SAY("DR. VANE", "Then you'll enjoy refusing. Everybody pays, Austin. Next Session we talk about money.");
    FLAG_SET(F_SESSION3);
}

static void studio(void) {
    strcpy(ui_text, "THE OFFICE WALL|SLIDES AWAY.||BEHIND IT: LIGHTS,|RIGGING, A CREW.");
    text_card(1);
    st_backdrop();
    SAY("DR. VANE", "Welcome to the studio. I hire actors to play Lacan's key themes. You've been rehearsing for months. Tonight we shoot.");
    SAY("DR. MARROW", "Dr. Silas Marrow. We've met, you just weren't looking. I keep the cameras honest. Mostly I keep them on.");
    SAY("AUSTIN", "So you ARE the Director.");
    SAY("DR. VANE", "I'm your analyst, Austin. Whether that's a different job is something you'll have to decide.");
    registers();
    direct();
    session3();
    strcpy(ui_text, "CECI N'EST|PAS MOI.");
    text_card(0);
    st_backdrop();
    ch11_unlock();
    FLAG_SET(F_CH10_DONE);
    gs.chapter = 11;     /* "Bitcoin Millionaires" */
    world_mark_here();
    sv_autosave();
    world_reload = 1;
}

/* Dr. Vane from Chapter 10 on */
void ch10_vane(void) BANKED {
    if (!FLAG(F_CH10_DONE)) {
        studio();
        return;
    }
    if (FLAG(F_BASQ_BOUGHT)) SAY("DR. VANE", "A Basquiat on your wall. Now you own a piece of the Other's desire. How does it feel to be the one who's envied?");
    else if (FLAG(F_BASQ_BURNED)) SAY("DR. VANE", "You burned it. You destroyed the object to escape it. That's jouissance too, Austin. Maybe the purest kind.");
    else SAY("DR. VANE", "Pay for your Session or don't. Either way the meter is running.");
}

void ch10_marrow(void) BANKED {
    if (!FLAG(F_CH10_DONE)) {
        SAY("DR. MARROW", "She'll see you now. She always sees you. That's the arrangement.");
        return;
    }
    SAY("DR. MARROW", gs.reality < 40 ? "You look tired, Austin. Tired people enjoy the hardest. It's in all the literature."
                                            : "The cameras are on. They're always on. You'd miss them if they weren't.");
}

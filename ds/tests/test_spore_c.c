/* Host tests for the DS evolution-stage rules (engine/godsim/source/spore.c).
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/godsim/source ds/engine/godsim/source/spore.c ds/tests/test_spore_c.c -o /tmp/t_spore
 *
 * The section is built here by hand, in the same layout kit/nrspore.js writes, so unpacking, the trust
 * rules and the save record are proved without a DS build. test_spore_rom.js proves the kit's own bytes.
 */
#include <stdio.h>
#include <string.h>
#include "spore.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }

static void putstr(uint8_t *p, int cap, const char *s)
{
    int i;
    memset(p, 0, (size_t)cap);
    for (i = 0; s && s[i] && i < cap - 1; i++) p[i] = (uint8_t)s[i];
}

/* Two places, two contacts, two replies each, four stages.  Two-way roads: home <-> grove <-> ridge. */
static int build_section(uint8_t *out, int cap)
{
    int at = SPORE_SECTION_HEADER, s;
    if (cap < 4096) return -1;
    memset(out, 0, (size_t)cap);
    out[0] = 1; out[1] = 4; out[2] = SPORE_MAX_PLACES; out[3] = SPORE_MAX_CONTACTS; out[4] = SPORE_MAX_OPTIONS;
    out[5] = SPORE_GREETING; out[6] = SPORE_RESPONSE; out[7] = SPORE_LABEL;
    for (s = 0; s < 4; s++)
    {
        int size = SPORE_STAGE_HEADER + 3 * 28 + (SPORE_CONTACT_HEADER + 3 * 132) + (SPORE_CONTACT_HEADER + 2 * 132), n;
        out[at] = (uint8_t)(size & 255); out[at + 1] = (uint8_t)(size >> 8);
        out[at + 2] = (uint8_t)(s + 2); out[at + 3] = 0; out[at + 4] = 0;
        out[at + 5] = 1; out[at + 6] = 3; out[at + 7] = 2; out[at + 8] = 0;
        out[at + 9] = 143; out[at + 10] = 216; out[at + 11] = 120;
        putstr(out + at + 16, 16, "STAGE");
        putstr(out + at + 36, 16, "LANTERN");
        out[at + 52] = 11; out[at + 53] = 22; out[at + 54] = 33; out[at + 55] = 1;
        n = at + SPORE_STAGE_HEADER;
        /* home: no road lock, roads to 1
           grove: roads to 0 and 2
           ridge: locked, road to 1 only (the unlock opens it) */
        putstr(out + n, 16, "HOME"); out[n + 16] = 20; out[n + 17] = 70; out[n + 18] = 0; out[n + 19] = 0; out[n + 20] = 1; out[n + 21] = 1;
        putstr(out + n + 28, 16, "GROVE"); out[n + 28 + 16] = 50; out[n + 28 + 17] = 40; out[n + 28 + 18] = 1; out[n + 28 + 19] = 0; out[n + 28 + 20] = 2; out[n + 28 + 21] = 0; out[n + 28 + 22] = 2;
        putstr(out + n + 56, 16, "RIDGE"); out[n + 56 + 16] = 80; out[n + 56 + 17] = 30; out[n + 56 + 18] = 3; out[n + 56 + 19] = 1; out[n + 56 + 20] = 1; out[n + 56 + 21] = 1;
        n += 3 * 28;
        /* contact 0 at home: trust 30, ally at 40, replies sing +10, threat -20, ally +6 */
        putstr(out + n, 16, "PAL"); putstr(out + n + 16, 12, "FRIEND");
        out[n + 28] = 0; out[n + 29] = 0; out[n + 30] = 30; out[n + 31] = 40; out[n + 32] = 3;
        out[n + 33] = 10; out[n + 34] = 20; out[n + 35] = 30;
        putstr(out + n + 40, 96, "GOOD TO SEE YOU.");
        n += SPORE_CONTACT_HEADER;
        putstr(out + n, 28, "SING"); out[n + 28] = 10; out[n + 29] = 0; out[n + 30] = 255; putstr(out + n + 32, 96, "THEY HUM BACK.");
        putstr(out + n + 132, 28, "THREATEN"); out[n + 132 + 28] = (uint8_t)(int8_t)-20; out[n + 132 + 29] = 0; out[n + 132 + 30] = 255; putstr(out + n + 132 + 32, 96, "THEY BACK AWAY.");
        putstr(out + n + 264, 28, "ASK TO TRAVEL"); out[n + 264 + 28] = 6; out[n + 264 + 29] = 1; out[n + 264 + 30] = 255; putstr(out + n + 264 + 32, 96, "THEY FOLLOW.");
        n += 3 * 132;
        /* contact 1 at grove: trust 10, ally at 40, opens the ridge, ally reply */
        putstr(out + n, 16, "REED"); putstr(out + n + 16, 12, "BIRD");
        out[n + 28] = 3; out[n + 29] = 1; out[n + 30] = 10; out[n + 31] = 40; out[n + 32] = 2;
        out[n + 33] = 200; out[n + 34] = 160; out[n + 35] = 80;
        putstr(out + n + 40, 96, "A BIRD WATCHES THE ROAD.");
        n += SPORE_CONTACT_HEADER;
        putstr(out + n, 28, "SHOW THE ROAD"); out[n + 28] = 20; out[n + 29] = 0; out[n + 30] = 2; putstr(out + n + 32, 96, "REED FLAPS TOWARD THE RIDGE.");
        putstr(out + n + 132, 28, "JOIN ME"); out[n + 132 + 28] = 6; out[n + 132 + 29] = 1; out[n + 132 + 30] = 255; putstr(out + n + 132 + 32, 96, "REED IS READY.");
        at += size;
    }
    return at;
}

int main(void)
{
    static uint8_t sec[8192], save[SPORE_SAVE_SIZE], bad[SPORE_SAVE_SIZE];
    SporeWorld w, w2;
    SporeGame g, g2;
    int len = build_section(sec, sizeof sec), rc;

    /* ---- the section ---- */
    ck("the test section builds", len > 1000);
    rc = spore_unpack(&w, sec, len);
    ck("a valid section loads", rc == SPORE_OK && w.loaded == 1);
    ck("four stages with their numbers", w.stage[0].number == 2 && w.stage[3].number == 5);
    ck("places, roads and locks arrive", w.stage[0].nplaces == 3 && w.stage[0].place[0].nlinks == 1 && w.stage[0].place[2].locked == 1);
    ck("the stage's starting creature name arrives", w.stage[0].player && !strcmp(w.stage[0].player, "LANTERN"));
    ck("contacts arrive with a greeting, trust and replies", w.stage[0].ncontacts == 2 && w.stage[0].contact[0].trust == 30 && w.stage[0].contact[0].nopts == 3 && !strcmp(w.stage[0].contact[0].opt[0].label, "SING") && !strcmp(w.stage[0].contact[0].greeting, "GOOD TO SEE YOU."));
    ck("a reply's unlock is a place index", w.stage[0].contact[1].opt[0].unlock == 2);
    ck("an ally reply is marked", w.stage[0].contact[0].opt[2].ally == 1 && w.stage[0].contact[0].opt[0].ally == 0);
    ck("a short section is refused", spore_unpack(&w2, sec, 20) == SPORE_ERR_SHORT && !w2.loaded);
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[0] = 2; ck("a future version is refused", spore_unpack(&w2, v, len) == SPORE_ERR_VERSION); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[2] = 12; ck("a section for other caps is refused", spore_unpack(&w2, v, len) == SPORE_ERR_LAYOUT); }
    { uint8_t v[8192]; memset(v, 255, sizeof v); v[0] = 1; v[1] = 4; v[2] = SPORE_MAX_PLACES; v[3] = SPORE_MAX_CONTACTS; v[4] = SPORE_MAX_OPTIONS;
      ck("hostile 0xFF bytes are refused, not read past their fields", spore_unpack(&w2, v, (int)sizeof v) != SPORE_OK); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[16 + 2] = 9; ck("an unknown stage number is refused", spore_unpack(&w2, v, len) == SPORE_ERR_RANGE); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[16 + 6] = 9; ck("a place count above the cap is refused", spore_unpack(&w2, v, len) == SPORE_ERR_RANGE); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[16 + 8] = 7; ck("a start off the map is refused", spore_unpack(&w2, v, len) == SPORE_ERR_RANGE); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); v[16 + SPORE_STAGE_HEADER + 16] = 99; ck("a place position outside the map is refused", spore_unpack(&w2, v, len) == SPORE_ERR_RANGE); }
    { uint8_t v[8192]; memcpy(v, sec, (size_t)len); memset(v + 16 + SPORE_STAGE_HEADER, 'A', 16); ck("an unterminated name is refused", spore_unpack(&w2, v, len) == SPORE_ERR_TEXT); }

    /* ---- a fresh run ---- */
    spore_reset(&w, &g, 0);
    ck("the run starts on the stage's start place", g.stage == 0 && g.node[0] == 0 && g.mode == SPORE_MODE_MAP);
    ck("open places are unlocked and the locked one is not", g.unlocked[0][0] && g.unlocked[0][1] && !g.unlocked[0][2]);
    ck("trust starts where the contact says", g.trust[0][0] == 30 && g.trust[0][1] == 10);
    ck("an out-of-range start stage is clamped", (spore_reset(&w, &g2, 99), g2.stage == 3));
    ck("a fresh run wears the creature packed for the stage", !strcmp(g.look.name, "LANTERN") && g.look.body == 1 && g.look.color[0] == 11 && g.look.color[1] == 22);
    {   SporeLook look; memset(&look, 0, sizeof look); strcpy(look.name, "REEF");
        look.color[0] = 1; look.color[1] = 2; look.color[2] = 3; look.body = 1;
        ck("a creature carried from Stage I replaces the look", spore_carry_look(&g, &look) == 1 && !strcmp(g.look.name, "REEF") && g.look.body == 1);
        look.body = 9; ck("a body plan the engine cannot draw is refused", spore_carry_look(&g, &look) == 0 && g.look.body == 1);
        look.body = 1; look.name[0] = 0;
        ck("a nameless carried creature still gets a name", spore_carry_look(&g, &look) == 1 && !strcmp(g.look.name, "YOU")); }
    ck("a stage with no player name falls back instead of showing an empty label", (w.stage[0].player = "", spore_default_look(&w.stage[0], &g.look), !strcmp(g.look.name, "YOU") && g.look.body == 1));
    w.stage[0].player = "LANTERN";
    spore_reset(&w, &g, 0);

    /* ---- travel ---- */
    spore_reset(&w, &g, 0);
    ck("a road can be walked", spore_travel(&w, &g, 1) == 1 && g.node[0] == 1 && g.visited[0][1]);
    ck("a place with no road is refused", spore_travel(&w, &g, 7) == 0 && spore_travel(&w, &g, 2) == 0);
    ck("a locked place stays closed until someone opens it", spore_travel(&w, &g, 0) == 1 && spore_travel(&w, &g, 1) == 1 && spore_travel(&w, &g, 2) == 0);
    ck("travelling to where you stand is allowed", spore_travel(&w, &g, 1) == 1);

    /* ---- conversation and trust ---- */
    ck("talking needs someone here", (spore_travel(&w, &g, 0), g.mode = SPORE_MODE_MAP, spore_talk(&w, &g), g.talk == 0 && g.mode == SPORE_MODE_TALK));
    ck("a friendly reply raises trust", spore_choose(&w, &g, 0) && g.trust[0][0] == 40 && g.lastOpt == 1);
    ck("an ally reply now recruits", spore_choose(&w, &g, 2) && g.ally[0][0] == 1 && g.allies[0] == 1 && g.status[0] == SPORE_CLEAR);
    ck("a recruited contact cannot be recruited twice", spore_choose(&w, &g, 2) && g.allies[0] == 1);
    { int i; for (i = 0; i < 10; i++) spore_choose(&w, &g, 0); }
    ck("trust cannot pass 100", g.trust[0][0] == 100);
    ck("a hostile reply lowers trust", (spore_choose(&w, &g, 1), g.trust[0][0] == 80));
    ck("an unknown reply is refused", !spore_choose(&w, &g, 9) && !spore_choose(&w, &g, -1));
    spore_leave(&g);
    ck("leaving closes the conversation but keeps trust", g.mode == SPORE_MODE_MAP && g.trust[0][0] == 80);
    ck("a reply cannot be chosen with no conversation open", !spore_choose(&w, &g, 0));

    /* the guide reply opens the locked ridge, and the road can then be walked */
    spore_travel(&w, &g, 1);
    ck("a guide reply opens a locked place", spore_talk(&w, &g) && spore_choose(&w, &g, 0) && g.unlocked[0][2]);
    spore_leave(&g);
    ck("the opened road can be walked", spore_travel(&w, &g, 2) == 1 && g.node[0] == 2);
    ck("only the contact at this place can be talked to", (spore_travel(&w, &g, 1), g.mode = SPORE_MODE_MAP, spore_talk(&w, &g), g.talk == 1));
    spore_leave(&g);

    /* ---- clearing and advancing ---- */
    spore_reset(&w, &g, 0);
    ck("a stage that is not clear refuses to advance", spore_advance(&w, &g) == 0 && g.stage == 0);
    g.allies[0] = 2; g.status[0] = SPORE_CLEAR;
    ck("a clear stage advances to the next one", spore_advance(&w, &g) == 1 && g.stage == 1 && g.node[1] == 0);
    g.stage = 3; g.status[3] = SPORE_CLEAR;
    ck("the last stage reports the campaign complete", spore_advance(&w, &g) == -1);
    ck("the next run has every stage ready", (spore_reset(&w, &g, 1), g.stage == 1 && g.trust[3][0] == 30 && g.status[3] == SPORE_PLAY));

    /* ---- progress and helpers ---- */
    spore_reset(&w, &g, 0);
    g.allies[0] = 2; ck("progress counts the current stage's allies", spore_progress(&w, &g) == 2);
    ck("here and contact helpers follow the map", spore_here(&w, &g)->x == 20 && spore_contact_here(&w, &g)->name[0] == 'P');
    ck("a road helper knows a road from one", spore_link(spore_here(&w, &g), 1) == 1 && spore_link(spore_here(&w, &g), 2) == 0 && spore_link(0, 0) == 0);

    /* ---- the save record ---- */
    spore_reset(&w, &g, 0);
    spore_travel(&w, &g, 1); spore_talk(&w, &g); spore_choose(&w, &g, 0); spore_choose(&w, &g, 0); spore_choose(&w, &g, 1); spore_leave(&g);
    { SporeLook look; memset(&look, 0, sizeof look); strcpy(look.name, "REEF"); look.color[0] = 1; look.color[1] = 2; look.color[2] = 3; look.body = 2;
      ck("the carried creature is set before saving", spore_carry_look(&g, &look) == 1); }
    ck("a run saves", spore_save_record(save, &w, &g) == 1);
    ck("the record starts with the version, the stage count and the stage", save[0] == 1 && save[1] == 4 && save[2] == 0);
    ck("the record loads back", spore_load_record(save, &w, &g2) == 1);
    ck("the loaded run is on the same place, mode and stage", g2.stage == 0 && g2.node[0] == 1 && g2.mode == SPORE_MODE_MAP && g2.talk == 0);
    ck("the loaded run keeps trust, the opened road and allies", g2.trust[0][1] == 56 && g2.unlocked[0][2] && g2.ally[0][1] == 1 && g2.allies[0] == 1);
    ck("the loaded run keeps the creature carried from Stage I", !strcmp(g2.look.name, "REEF") && g2.look.body == 2 && g2.look.color[0] == 1 && g2.look.color[1] == 2);
    ck("a save is deterministic", (spore_save_record(bad, &w, &g2), !memcmp(save, bad, SPORE_SAVE_SIZE)));
    { uint32_t sum; memcpy(bad, save, SPORE_SAVE_SIZE); memset(bad + 232, 0, 20);
      sum = spore_checksum(bad, SPORE_SAVE_SIZE - 4); bad[252] = (uint8_t)(sum & 255); bad[253] = (uint8_t)((sum >> 8) & 255); bad[254] = (uint8_t)((sum >> 16) & 255); bad[255] = (uint8_t)((sum >> 24) & 255);
      ck("a save from before the hand-off still loads and falls back to the stage's creature", spore_load_record(bad, &w, &g2) == 1 && !strcmp(g2.look.name, "LANTERN") && g2.look.color[0] == 11); }
    { uint32_t sum; memcpy(bad, save, SPORE_SAVE_SIZE); bad[251] = 4;
      sum = spore_checksum(bad, SPORE_SAVE_SIZE - 4); bad[252] = (uint8_t)(sum & 255); bad[253] = (uint8_t)((sum >> 8) & 255); bad[254] = (uint8_t)((sum >> 16) & 255); bad[255] = (uint8_t)((sum >> 24) & 255);
      ck("a save naming a body plan the engine cannot draw is refused", spore_load_record(bad, &w, &g2) == 0); }
    { memcpy(bad, save, SPORE_SAVE_SIZE); bad[100] ^= 0xFF; ck("a damaged save is refused", spore_load_record(bad, &w, &g2) == 0); }
    { memcpy(bad, save, SPORE_SAVE_SIZE); bad[0] = 9; ck("an old save version is refused", spore_load_record(bad, &w, &g2) == 0); }
    { memcpy(bad, save, SPORE_SAVE_SIZE); bad[2] = 4; bad[252] = 0; ck("a save naming a stage that does not exist is refused", spore_load_record(bad, &w, &g2) == 0); }
    ck("the checksum changes with the data", spore_checksum(save, 252) != 0 && (bad[0] = save[0] ^ 1, spore_checksum(save, 252) != spore_checksum(bad, 252)));
    ck("a save needs a loaded world", spore_save_record(save, &w2, &g) == 0);

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}

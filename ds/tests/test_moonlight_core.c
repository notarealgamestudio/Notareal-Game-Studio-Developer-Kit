/* host test for engine/moonlight3d/source/mh_core.h: cc -std=gnu99 -I../engine/moonlight3d/source test_moonlight_core.c -o /tmp/tm && /tmp/tm */
#include <stdio.h>
#include "mh_core.h"
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main(void) {
  CHECK(mh_fish_roll(0)==IT_NONE && mh_fish_roll(50)==IT_FISH && mh_fish_roll(95)==IT_WOOD, "fishing roll: nothing / fish / wood");
  CHECK(MH_ITEMS[IT_FISH].sell>0 && MH_ITEMS[IT_ORE].sell>0 && MH_ITEMS[IT_ROD].kind==K_TOOL, "new items have prices and the rod is a tool");

    MhBox a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
    CHECK(box_add(&a, IT_TURNIP, 120) == 0 && box_count(&a, IT_TURNIP) == 120 && a.s[0].n == 99 && a.s[1].n == 21, "stacks split at the stack limit");
    CHECK(box_add(&a, IT_HAY, 1) == 0 && a.s[2].id == IT_HAY, "next free slot");
    CHECK(box_drop(&a, 2, &b, 5) && b.s[5].id == IT_HAY && !a.s[2].id, "drag into an empty chest slot moves it");
    CHECK(box_drop(&a, 1, &a, 0) && a.s[0].n == 99 && a.s[1].n == 21, "merging into a full stack moves nothing past the limit");
    box_add(&b, IT_EGG, 3); b.s[6].id = IT_EGG; b.s[6].n = 4; CHECK(box_drop(&b, 6, &b, 7) && b.s[7].n == 4, "drag onto an empty slot");
    CHECK(box_drop(&b, 7, &b, 5) && b.s[5].id == IT_EGG && b.s[7].id == IT_HAY, "different items swap");
    int g = 0; CHECK(box_sell(&b, 5, &g) && g == 4 * 20 && !b.s[5].id, "selling pays price x count");
    CHECK(box_trash(&b, 7) && !b.s[7].id && !box_trash(&b, 7), "trash empties a slot once");
    MhBox f; memset(&f, 0, sizeof f); for (int i = 0; i < MH_SLOTS; i++) { f.s[i].id = IT_HAY; f.s[i].n = 99; } CHECK(box_add(&f, IT_HAY, 5) == 5, "a full box refuses and reports the leftover");
    MhFarm fm; memset(&fm, 0, sizeof fm); int it, n;
    CHECK(!farm_plant(&fm, 1, 1, IT_TURNIP_SEED), "cannot plant on grass"); CHECK(farm_till(&fm, 1, 1) && !farm_till(&fm, 1, 1), "till once");
    CHECK(!farm_plant(&fm, 1, 1, IT_HOE), "a hoe is not a seed"); CHECK(farm_plant(&fm, 1, 1, IT_TURNIP_SEED) && farm_water(&fm, 1, 1) && !farm_water(&fm, 1, 1), "plant and water once");
    for (int d = 0; d < 3; d++) { farm_newday(&fm); farm_water(&fm, 1, 1); } CHECK(!farm_harvest(&fm, 1, 1, &it, &n), "not ripe after 3 days");
    farm_newday(&fm); CHECK(farm_ripe(&fm.p[1 * MH_PW + 1]) && farm_harvest(&fm, 1, 1, &it, &n) && it == IT_TURNIP && n == 1 && fm.p[1 * MH_PW + 1].state == P_TILLED, "ripe on day 4, harvest returns the soil to tilled");
    farm_till(&fm, 2, 2); farm_plant(&fm, 2, 2, IT_PUMPKIN_SEED); for (int d = 0; d < 20; d++) farm_newday(&fm); CHECK(fm.p[2 * MH_PW + 2].age == 0, "an unwatered crop does not grow");
    MhClock c; clock_init(&c); int over = 0; for (int i = 0; i < (MH_DAY_END - MH_DAY_START) * MH_MIN_FRAMES + 5; i++) over = clock_tick(&c); CHECK(over && c.min == MH_DAY_END, "the day ends at 2 am");
    char s[8]; clock_init(&c); clock_str(&c, s); CHECK(!strcmp(s, " 6:00AM"), "clock text %s", s); c.min = 13 * 60 + 5; clock_str(&c, s); CHECK(!strcmp(s, " 1:05PM"), "afternoon %s", s); c.min = 24 * 60 + 30; clock_str(&c, s); CHECK(!strcmp(s, "12:30AM"), "after midnight %s", s);
    CHECK(daylight(12 * 60) == 32 && daylight(2 * 60) == 6 && daylight(6 * 60) > 6 && daylight(6 * 60) < 32 && daylight(18 * 60) < 32 && daylight(18 * 60) > 6, "daylight curve");
    MhText t; memset(&t, 0, sizeof t); text_key(&t, 'S'); text_key(&t, 'T'); text_key(&t, 'E'); CHECK(!strcmp(t.s, "Ste"), "first letter capital then lower: %s", t.s);
    text_key(&t, KB_SPACE); text_key(&t, 'J'); CHECK(!strcmp(t.s, "Ste J"), "capital after a space: %s", t.s); text_key(&t, KB_BACK); text_key(&t, KB_BACK); CHECK(!strcmp(t.s, "Ste"), "backspace");
    text_key(&t, KB_SHIFT); text_key(&t, 'V'); CHECK(!strcmp(t.s, "SteV"), "shift gives one capital: %s", t.s); text_key(&t, 'A'); CHECK(!strcmp(t.s, "SteVa"), "and shift resets");
    for (int i = 0; i < 20; i++) text_key(&t, 'Q'); CHECK(t.len == MH_NAME, "name length is capped at %d", MH_NAME); CHECK(text_key(&t, KB_OK) == 1, "OK accepts a name"); MhText e; memset(&e, 0, sizeof e); CHECK(text_key(&e, KB_OK) == 0, "OK refuses an empty name");
    MhPin pins[MH_PINS]; memset(pins, 0, sizeof pins); CHECK(pin_toggle(pins, 50, 50, 6) == 0 && pin_toggle(pins, 52, 51, 6) == -1 && !pins[0].on, "tap a pin to remove it");
    for (int i = 0; i < MH_PINS; i++) pin_toggle(pins, 10 + i * 20, 10, 4); CHECK(pin_toggle(pins, 5, 100, 4) == -2, "pins are capped at %d", MH_PINS);
    { MhBox bn; memset(&bn, 0, sizeof bn); box_add(&bn, IT_PUMPKIN, 2); box_add(&bn, IT_EGG, 3); CHECK(bin_sell_all(&bn) == 2 * 90 + 3 * 20 && !box_count(&bn, IT_EGG), "the shipping bin pays out and empties"); }
    MhSave sv; save_defaults(&sv); CHECK(save_valid(&sv) && box_count(&sv.bag, IT_HOE) == 1 && sv.gold == 250, "default save is valid and has the tools"); sv.clk.min = 5; CHECK(!save_valid(&sv), "a corrupt clock is rejected");
    { MhSave q; save_defaults(&q); int g = 0;   /* errands: ask, wait, hand in, done */
      CHECK(quest_talk(&q, 0, &g) == 0 && q.quest[0] == 1, "first talk asks");
      CHECK(quest_talk(&q, 0, &g) == 0 && q.quest[0] == 1, "without the items it keeps waiting");
      box_add(&q.bag, IT_TURNIP, 5); int before = q.gold; CHECK(quest_talk(&q, 0, &g) == 1 && q.quest[0] == 2 && g == 120 && q.gold == before + 120 && box_count(&q.bag, IT_TURNIP) == 2, "handing in takes %d turnips and pays", 3);
      CHECK(quest_talk(&q, 0, &g) == 0 && q.quest[0] == 2, "a finished errand stays finished");
      CHECK(quest_talk(&q, 3, &g) == 0 && q.quest[3] == 0, "an empty errand slot does nothing"); }
    { MhSave q; save_defaults(&q); int slot = -1; for (int i = 0; i < MH_SLOTS; i++) if (q.chest.s[i].id == IT_HAY) slot = i;   /* animal care */
      box_add(&q.bag, IT_HAY, 30); int hs = -1; for (int i = 0; i < MH_SLOTS; i++) if (q.bag.s[i].id == IT_HAY) hs = i; (void)slot;
      CHECK(pet_feed(&q, 0, 0) == 0, "feeding with a hoe in hand does nothing");
      CHECK(pet_feed(&q, 0, hs) == 1 && q.pet[0].fed && box_count(&q.bag, IT_HAY) == 29, "feeding takes one hay and marks the pig fed");
      CHECK(pet_feed(&q, 0, hs) == 2 && box_count(&q.bag, IT_HAY) == 29, "a fed pig refuses a second meal the same day");
      int fl = box_count(&q.chest, IT_FLOWER); CHECK(pets_newday(&q) == 0 && q.pet[0].love == 15 && !q.pet[0].fed && box_count(&q.chest, IT_FLOWER) == fl, "one meal raises love but is not enough for a gift");
      for (int d = 0; d < 3; d++) { pet_feed(&q, 0, hs); pets_newday(&q); } CHECK(q.pet[0].love == 60, "love climbs 15 a day: %d", q.pet[0].love);
      fl = box_count(&q.chest, IT_FLOWER); pet_feed(&q, 0, hs);
      CHECK(pets_newday(&q) == 1 && box_count(&q.chest, IT_FLOWER) == fl + 1, "a well-loved fed pig digs up a wildflower into the chest");
      pets_newday(&q); CHECK(q.pet[0].love == 65, "an unfed pig loses 10 love (%d)", q.pet[0].love); for (int d = 0; d < 20; d++) pets_newday(&q); CHECK(q.pet[0].love == 0, "love never goes below zero");
      MhSave z; save_defaults(&z); box_add(&z.bag, IT_HAY, 1); hs = -1; for (int i = 0; i < MH_SLOTS; i++) if (z.bag.s[i].id == IT_HAY) hs = i; z.pet[1].love = 250; pet_feed(&z, 1, hs); pets_newday(&z); CHECK(z.pet[1].love == 255, "love is capped at 255"); }
    { MhSave q; save_defaults(&q); int g0 = q.gold;   /* the shop */
      CHECK(shop_buy(&q, IT_TURNIP_SEED) == BUY_OK && q.gold == g0 - 20 && box_count(&q.bag, IT_TURNIP_SEED) == 13, "buying a turnip seed costs 20 and lands in the bag");
      CHECK(shop_buy(&q, IT_PUMPKIN) == BUY_NOT_SOLD && q.gold == g0 - 20, "items without a price are not sold");
      q.gold = 5; CHECK(shop_buy(&q, IT_HAY) == BUY_POOR && q.gold == 5, "not enough gold changes nothing");
      q.gold = 500; for (int i = 0; i < MH_SLOTS; i++) if (!q.bag.s[i].id) { q.bag.s[i].id = IT_EGG; q.bag.s[i].n = 1; } CHECK(shop_buy(&q, IT_CARROT_SEED) == BUY_OK, "a seed stack with room still works");
      for (int i = 0; i < MH_SLOTS; i++) if (q.bag.s[i].id == IT_CARROT_SEED) q.bag.s[i].n = 99; CHECK(shop_buy(&q, IT_CARROT_SEED) == BUY_FULL && q.gold == 500 - 30, "a full bag refuses and keeps the gold");
      for (int i = 0; i < 4; i++) CHECK(MH_ITEMS[MH_SHOP[i]].buy > 0, "shelf %d has a price", i); }
    { MhSave q; save_defaults(&q); int bi = 0;   /* the bank loan: story beats, extension, foreclosure, win */
      CHECK(q.debt == 2000 && q.ending == 0 && bank_deadline(&q) == 28, "a new game owes 2000 due day 28");
      q.gold = 100; CHECK(bank_pay(&q, 50, &bi) == 50 && q.debt == 1950 && q.gold == 50 && bi == -1, "paying 50 lowers the debt, no beat yet");
      CHECK(bank_pay(&q, 500, &bi) == 50 && q.gold == 0, "you can only pay what you have"); CHECK(bank_pay(&q, 50, &bi) == 0, "nothing to pay with, nothing paid");
      q.gold = 400; CHECK(bank_pay(&q, 400, &bi) == 400 && bi == 0 && q.beat == 1 && bank_pct(&q) == 25, "a quarter paid fires the first story beat (%d)", bank_pct(&q));
      q.gold = 500; CHECK(bank_pay(&q, 500, &bi) == 500 && bi == 1 && q.beat == 2 && bank_pct(&q) == 50, "half paid fires the second");
      q.gold = 1000; CHECK(bank_pay(&q, 99999, &bi) == 1000 && bi == 3 && q.debt == 0 && q.ending == 1 && q.beat == MH_NBEAT, "paying it all off ends the story happily");
      CHECK(bank_pay(&q, 10, &bi) == 0 && bank_dayend(&q) == 0, "a paid loan stays paid");
      MhSave l; save_defaults(&l); l.clk.day = 28; CHECK(bank_dayend(&l) == 0, "the due day itself is fine"); l.clk.day = 29; CHECK(bank_dayend(&l) == 1 && l.ext == 1 && l.debt == 2200 && bank_deadline(&l) == 42, "missing it adds 10%% and 14 days (%d)", l.debt);
      l.clk.day = 42; CHECK(bank_dayend(&l) == 0, "the extension day is fine"); l.clk.day = 43; CHECK(bank_dayend(&l) == 2 && l.ending == 2, "missing the extension loses the land");
      MhSave n; save_defaults(&n); n.clk.day = 99; mh_debt0 = 0; n.debt = 0; CHECK(bank_dayend(&n) == 0 && bank_pay(&n, 5, &bi) == 0, "no loan means no bank"); mh_debt0 = 2000; }
    { uint8_t d[MHDT_BYTES_QUEST]; memset(d, 0, sizeof d); d[0] = 1; d[1] = MH_DATA_ITEMS - 1; d[2] = 3; d[3] = 42; d[4] = 250; d[6] = 0xB8; d[7] = 0x0B; d[8] = 14; d[9] = 1;
      uint8_t *p = d + MHDT_QUEST_BASE + 80; p[0] = 2; p[1] = IT_EGG; p[2] = 4; p[4] = 44; p[5] = 1; memcpy(p + 8, "FOUR EGGS?", 10);
      d[MHDT_NPC_BASE] = 'Z';
      CHECK(mh_apply(d, sizeof d) && mh_quest[1].giver == 2 && mh_quest[1].item == IT_EGG && mh_quest[1].count == 4 && mh_quest[1].reward == 300 && !strcmp(mh_quest[1].ask, "FOUR EGGS?") && mh_npc[0].name[0] == 'Z', "mh_apply reads people and errands from the block");
      CHECK(mh_debt0 == 3000 && mh_deadline == 14, "the studio can set the loan and its due day (%d, %d)", mh_debt0, mh_deadline); CHECK(!mh_apply(d, 100), "a short block is refused"); }
    { MhBox b; memset(&b, 0, sizeof b); CHECK(mh_cook(&b) == 0, "an empty bag cooks nothing");
      box_add(&b, IT_FISH, 2); CHECK(mh_cook(&b) == 0 && box_count(&b, IT_FISH) == 2, "one ingredient is not a recipe and nothing is used");
      box_add(&b, IT_WOOD, 1); CHECK(mh_cook(&b) == IT_GRILLED && box_count(&b, IT_FISH) == 1 && box_count(&b, IT_WOOD) == 0 && box_count(&b, IT_GRILLED) == 1, "fish and wood make grilled fish and use one of each");
      box_add(&b, IT_PUMPKIN, 1); box_add(&b, IT_EGG, 1); CHECK(mh_cook(&b) == IT_PIE && box_count(&b, IT_EGG) == 0, "pumpkin and egg make a pie");
      box_add(&b, IT_TURNIP, 1); box_add(&b, IT_CARROT, 1); CHECK(mh_cook(&b) == IT_STEW, "turnip and carrot make stew");
      CHECK(MH_ITEMS[IT_PIE].sell > MH_ITEMS[IT_PUMPKIN].sell + MH_ITEMS[IT_EGG].sell, "a cooked dish sells for more than its ingredients"); }
    { MhLove l; MhBox bag, chest; memset(&l, 0, sizeof l); memset(&bag, 0, sizeof bag); memset(&chest, 0, sizeof chest);
      CHECK(love_talk(&l, 3, 5) == 4 && love_talk(&l, 3, 5) == 0 && love_talk(&l, 3, 6) == 4, "talking gives affection once per day");
      box_add(&bag, IT_FLOWER, 2); box_add(&bag, IT_HOE, 1); box_add(&bag, IT_ORE, 1);
      CHECK(love_gift(&l, 3, IT_HOE, 5) == 0, "a tool is not a gift"); CHECK(love_gift(&l, 3, IT_FLOWER, 5) == 20 && love_gift(&l, 3, IT_FLOWER, 5) == -1 && love_gift(&l, 3, IT_FLOWER, 6) == 20, "a flower gives 20 once per day");
      CHECK(love_gift(&l, 4, IT_PIE, 5) == 24, "a pie is a top gift (capped at 24)");
      CHECK(!love_can_propose(&l, 3, &bag) && love_propose(&l, 3, &bag, 7) == 2, "no proposal below 8 hearts"); l.aff[3] = 200; CHECK(love_hearts(&l, 3) == 8, "200 affection is 8 hearts");
      box_remove(&bag, IT_ORE, 1); CHECK(love_propose(&l, 3, &bag, 7) == 3, "needs a flower and an iron ore"); box_add(&bag, IT_ORE, 1);
      CHECK(love_can_propose(&l, 3, &bag) && love_propose(&l, 3, &bag, 7) == 0 && l.spouse == 4 && box_count(&bag, IT_ORE) == 0, "accepted at 8 hearts: married, ore and a flower used");
      CHECK(love_propose(&l, 5, &bag, 8) == 1, "you can only marry one person");
      CHECK(love_newday(&l, &chest) == 1 && box_count(&chest, IT_EGG) == 1, "the spouse leaves an egg each morning"); l.spouse = 0; CHECK(love_newday(&l, &chest) == 0, "no egg when single");
      l.aff[0] = 250; love_talk(&l, 0, 9); love_talk(&l, 0, 10); CHECK(l.aff[0] == 255 && love_hearts(&l, 0) == 10, "affection caps at 255, hearts at 10"); }
    printf("moonlight core: %d checks, %d failed\n", checks, fails); return fails != 0;
}

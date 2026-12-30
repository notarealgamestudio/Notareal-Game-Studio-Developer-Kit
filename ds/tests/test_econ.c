// Host test for ds/engine/northmemphis/source/econ.c: the sigil recipe numbers (MS-21).
// Build: gcc -O2 -o /tmp/test_econ ds/tests/test_econ.c && /tmp/test_econ
#include <stdio.h>
#include <string.h>
#include "../engine/northmemphis/source/econ.c"

static int fails;
#define CHECK(c, msg) do { if (c) printf("ok   %s\n", msg); else { printf("FAIL %s\n", msg); fails++; } } while (0)

int main(void)
{
    econ_new_game();
    CHECK(econ_price(0, 0, 0) == 15, "plain dub sells for $15 at FEAR 0");
    CHECK(econ_price(0, 1, 2) == 45, "sampled dub (value 2) sells for $45 at FEAR 0");

    /* record a sample, press it, sell it */
    econ_record(EC_SAMPLE_VERSE, 2);
    CHECK(ec_sample_val == 2 && ec_sample_kind == EC_SAMPLE_VERSE, "recording stores the sample and its value");
    CHECK(econ_press_sample() == 2, "PRESS turns the sample into a cursed dub");
    CHECK(ec_cursed == 1 && ec_sample_val == 0, "the sample leaves the deck when pressed");
    int was = 0;
    int cash = econ_sell(0, &was);
    CHECK(cash == 45 && was == 1, "selling the cursed dub pays $45");
    CHECK(ec_cursed == 0 && ec_heat == 1 && ec_sold[0] == 1 && ec_fear[0] == 0, "cursed sale: stock down, HEAT up, FEAR waits for 2 sales");

    /* FEAR thresholds 2 / 4 / 7 / 10 / 14 */
    econ_new_game();
    int expect_fear[15] = { 0, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5 };
    for (int i = 0; i < 14; i++) {
        econ_set_stock(0, 1); ec_cstack[0] = 2;
        econ_sell(0, &was);
        if (ec_fear[0] != expect_fear[i]) { printf("FAIL FEAR after %d cursed sales = %d (want %d)\n", i + 1, ec_fear[0], expect_fear[i]); fails++; }
    }
    CHECK(ec_fear[0] == 5 && ec_sold[0] == 14, "FEAR reaches 5 at 14 cursed dubs sold in the district");
    CHECK(ec_heat == 5, "HEAT caps at 5 stars");
    CHECK(econ_price(0, 1, 2) == 135, "FEAR 5 triples the sampled dub to $135");
    econ_set_fear(0, 3); ec_heat = 0;
    CHECK(econ_price(0, 1, 2) == 90, "FEAR 3 doubles the sampled dub to $90");
    CHECK(econ_price(0, 0, 0) == 15, "a plain dub stays a flat $15 at FEAR 3");
    CHECK(econ_price(1, 1, 2) == 45, "another district keeps its own FEAR price");

    /* gear */
    int money = 500;
    CHECK(econ_buy(EC_GEAR_4TRACK, &money) == 1 && money == 350 && econ_has(EC_GEAR_4TRACK), "4-TRACK costs $150 and is owned");
    CHECK(econ_price(0, 1, 2) == 135, "4-TRACK pays x1.5 on sampled dubs");
    CHECK(econ_buy(EC_GEAR_4TRACK, &money) == 0 && money == 350, "buying owned gear does nothing");
    CHECK(econ_buy(EC_GEAR_DUP, &money) == 1 && money == 150, "DUPLICATOR costs $200");
    CHECK(econ_press_plain() == 2 && ec_plain == 2, "DUPLICATOR presses two plain dubs at once");
    econ_record(EC_SAMPLE_SIREN, 3);
    econ_press_sample();
    CHECK(ec_cursed == 2 && ec_cstack[0] == 3 && ec_cstack[1] == 3, "DUPLICATOR presses two cursed dubs with the sample value");
    int m2 = 10;
    CHECK(econ_buy(EC_GEAR_MIC, &m2) == 0 && m2 == 10, "cannot buy gear without the cash");
    CHECK(econ_gear_cost(EC_GEAR_MIC) == 80 && econ_gear_cost(EC_GEAR_CAR) == 300, "MIC $80, CAR $300");
    CHECK(!strcmp(econ_gear_name(EC_GEAR_DRUMBOX), "DRUM BOX"), "gear names for the shop");
    CHECK(!strcmp(econ_sample_name(EC_SAMPLE_PYRAMID), "PYRAMID"), "sample names for the press desk");
    CHECK(EC_SAMPLE_N == 16 && EC_SAMPLE_DEATH == EC_SAMPLE_GRUNT, "the 8 death sample kinds follow the 7 field samples");
    CHECK(!strcmp(econ_sample_name(EC_SAMPLE_GRUNT), "GRUNT") && !strcmp(econ_sample_name(EC_SAMPLE_SCREAM), "SCREAM") && !strcmp(econ_sample_name(EC_SAMPLE_GURGLE), "GURGLE") &&
          !strcmp(econ_sample_name(EC_SAMPLE_COUGH), "COUGH") && !strcmp(econ_sample_name(EC_SAMPLE_WAIL), "WAIL") && !strcmp(econ_sample_name(EC_SAMPLE_YELP), "YELP") &&
          !strcmp(econ_sample_name(EC_SAMPLE_THUD), "THUD") && !strcmp(econ_sample_name(EC_SAMPLE_GASP), "GASP"), "the 8 death sample names for the press desk");
    CHECK(!strcmp(econ_sample_short(EC_SAMPLE_SCREAM), "SCREM") && !strcmp(econ_sample_short(EC_SAMPLE_GURGLE), "GRGL") && !strcmp(econ_sample_short(EC_SAMPLE_SHOT), "SHOT"), "5-letter labels for the sequencer rows");
    econ_new_game();
    CHECK(!econ_recorded_has(EC_SAMPLE_GRUNT) && !econ_recorded_has(EC_SAMPLE_WAIL), "nothing is recorded on a new game");
    econ_record(EC_SAMPLE_THUD, 3);
    CHECK(econ_recorded_has(EC_SAMPLE_THUD) && !econ_recorded_has(EC_SAMPLE_GRUNT) && ec_sample_kind == EC_SAMPLE_THUD, "recording a death sound unlocks that kind in the studio");
    econ_new_game();
    CHECK(!econ_recorded_has(EC_SAMPLE_THUD) && ec_recorded == 0, "a new game forgets the recorded sounds");

    /* selling plain, empty stock, decay */
    econ_new_game();
    CHECK(econ_sell(0, &was) == -1 && was == 0, "no dubs, no sale");
    econ_press_plain();
    CHECK(econ_sell(0, &was) == 15 && was == 0 && ec_heat == 0, "plain sale pays $15 and adds no HEAT");
    econ_set_fear(2, 4);
    CHECK(ec_fear[2] == 4, "econ_set_fear sets the district FEAR");
    ec_heat = 2;
    CHECK(econ_heat_decay() == 1 && ec_heat == 1, "heat decays one star");
    CHECK(econ_heat_add(1) == 2 && econ_heat_add(3) == 5 && econ_heat_add(2) == 5, "crime stars add up (car theft, witness, cursed sale) and cap at 5");
    CHECK(econ_heat_add(0) == 5 && econ_heat_add(-2) == 5, "a zero or negative crime adds no stars");
    ec_heat = 2;
    ec_sold[2] += 5;                                  /* surplus sales above the FEAR 4 threshold (10) */
    CHECK(econ_fear_decay(2) == 1 && ec_fear[2] == 3, "FEAR falls exactly one step after 60 s quiet, even after extra sales");
    CHECK(ec_sold[2] == 7, "the sales count clamps to the new FEAR threshold (7 for FEAR 3)");
    CHECK(econ_fear_decay(2) == 1 && ec_fear[2] == 2 && ec_sold[2] == 4, "a second quiet minute falls one more step");
    for (int q = 0; q < 2; q++) econ_fear_decay(2);
    CHECK(ec_fear[2] == 0 && ec_sold[2] == 0, "FEAR reaches 0 and the sales count clears");
    CHECK(econ_fear_decay(2) == 0, "FEAR 0 stays at 0");
    econ_record(EC_SAMPLE_SHOT, 5);
    ec_cursed = EC_MAX_DUBS; ec_cstack[EC_MAX_DUBS - 1] = 2;
    CHECK(econ_press_sample() == 0 && ec_sample_val == 5, "a full rack refuses the press and keeps the sample");
    ec_cursed = EC_MAX_DUBS - 1;
    CHECK(econ_press_sample() == 5 && ec_cursed == EC_MAX_DUBS && ec_cstack[EC_MAX_DUBS - 1] == 5, "one free slot takes the sample value");
    ec_cursed = 0; ec_plain = 0;
    econ_record(EC_SAMPLE_SHOT, 1);
    CHECK(econ_record(EC_SAMPLE_VERSE, 20) == 0 && ec_sample_val == 9, "sample value caps at 9");
    econ_new_game();
    CHECK(ec_masters == 0 && econ_masters_count() == 0, "masters start empty");

    printf(fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}

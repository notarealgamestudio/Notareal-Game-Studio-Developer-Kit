// ICW crowd and announcer audio, shared by the full game and the studio DS engine.
// Included at the end of theme.c after fx(), sfx() and the sound helpers. Every sound here is generated from the
// DS PSG and noise channels, so it takes no EWRAM and no sample memory.
//
// The announcer voice is a PLACEHOLDER: a short nasal PSG cadence that stands in for a recorded voice.
// Replace announcer_voice_phrase() (or the clips it plays) when real voice clips arrive.

int tv_card = 1, tv_announcer = 1, tv_commentary = 1, tv_crowd = 1, tv_chants = 1;
int tv_in_match = 0;                 // set by match_run: the quiet crowd bed only plays inside a match
int crowd_hype = 20;                 // 0..120: how loud the building is right now; drives the living crowd

static int chant_kind = -1, chant_t, chant_step, chant_len;
static int crowd_bed_t, ann_t = -1, ann_kind, ann_step;
static int gasp_lock, boo_lock, cheer_lock;

static void crowd_decay_tick(void)
{
    if (gasp_lock) gasp_lock--;
    if (boo_lock) boo_lock--;
    if (cheer_lock) cheer_lock--;
    if (chant_kind >= 0) {
        if (--chant_t <= 0) {
            static const int CHANT_FR[2][8] = {
                { 0, 24, 48, 72, 100, 0, 0, 0 },   // THIS - IS - AWE - SOME
                { 0, 28, 56, 84, 0, 0, 0, 0 },     // HEY - HEY - GOOD - BYE
            };
            static const int CHANT_N[2] = { 5, 4 };
            static const int CHANT_HZ[2][5] = {
                { 196, 196, 262, 233, 196 },       // this is awe-some (falling tail)
                { 220, 220, 196, 165, 165 },       // hey hey good-bye
            };
            int n = CHANT_N[chant_kind];
            if (chant_step < n) {
                int hz = CHANT_HZ[chant_kind][chant_step];
                fx(soundPlayPSG(DutyCycle_50, hz, 42, 54), 11 + (chant_step & 1));
                fx(soundPlayPSG(DutyCycle_25, hz * 2, 18, 72), 8);
                fx(soundPlayNoise(3000 + (chant_step & 1) * 400, 34, 48), 30);
                chant_step++; chant_t = CHANT_FR[chant_kind][chant_step] - CHANT_FR[chant_kind][chant_step - 1];
                if (chant_t < 8) chant_t = 8;
            } else { chant_kind = -1; }
        }
    }
    if (ann_t >= 0) {
        if (--ann_t <= 0) {
            static const int ANN_HZ[8] = { 210, 250, 190, 230, 170, 200, 160, 140 };
            int n = ann_kind == 1 ? 6 : 7;
            if (ann_step < n) {
                int i = ann_step;
                fx(soundPlayPSG(DutyCycle_25, ANN_HZ[(i + ann_kind * 3) & 7], 58, 64), 9);
                fx(soundPlayPSG(DutyCycle_12, ANN_HZ[(i + ann_kind * 3) & 7] * 2, 22, 64), 7);
                ann_step++;
                ann_t = (i == n - 1) ? 34 : 9 + (i & 1) * 4;
            } else ann_t = -1;
        }
    }
    if (--crowd_bed_t <= 0) {
        crowd_bed_t = 70 + (frame & 63);
        if (tv_crowd && tv_in_match) {
            int v = 12 + crowd_hype / 7; if (v > 46) v = 46;
            fx(soundPlayNoise(2300 + (frame & 255), v, 34 + ((frame >> 4) & 3) * 16), 46);
        }
    }
    if (crowd_hype > 15 && (frame & 3) == 0) crowd_hype--;
    if (crowd_hype > 60 && (frame & 31) == 0) crowd_hype--;
}

void crowd_audio_tick(void) { crowd_decay_tick(); }

// A regular pop for a fan favourite. power 0 quiet, 1 medium, 2 huge.
void crowd_cheer(int power)
{
    if (!tv_crowd) return;
    if (cheer_lock && power < 2) return;
    cheer_lock = power >= 2 ? 20 : 10;
    crowd_hype += power >= 2 ? 26 : 12; if (crowd_hype > 120) crowd_hype = 120;
    if (power <= 0) { fx(soundPlayNoise(3200, 30, 40), 30); return; }
    if (power == 1) {
        fx(soundPlayNoise(3000, 52, 30), 46); fx(soundPlayNoise(4100, 38, 96), 62);
        fx(soundPlayPSG(DutyCycle_50, 660, 16, 36), 8);
        return;
    }
    fx(soundPlayNoise(2800, 86, 44), 80); fx(soundPlayNoise(4000, 70, 36), 100);
    fx(soundPlayNoise(5200, 44, 22), 66); fx(soundPlayPSG(DutyCycle_50, 784, 22, 40), 10);
}

// Low, rolling boos for a heel. power 0 grumble, 1 medium, 2 loud.
void crowd_boo(int power)
{
    if (!tv_crowd) return;
    if (boo_lock && power < 2) return;
    boo_lock = power >= 2 ? 20 : 10;
    crowd_hype += power >= 2 ? 14 : 7; if (crowd_hype > 120) crowd_hype = 120;
    if (power <= 0) { fx(soundPlayPSG(DutyCycle_25, 120, 34, 48), 24); return; }
    fx(soundPlayPSG(DutyCycle_25, 128, 70, 40), 34);
    fx(soundPlayPSG(DutyCycle_50, 96, 58, 88), 44);
    fx(soundPlayNoise(900, 48, 64), 40);
    if (power >= 2) { fx(soundPlayPSG(DutyCycle_25, 82, 66, 64), 52); fx(soundPlayNoise(1400, 40, 30), 56); }
}

// A short shocked hush: near fall, counter, big miss.
void crowd_gasp(void)
{
    if (!tv_crowd || gasp_lock) return;
    gasp_lock = 16;
    crowd_hype += 4; if (crowd_hype > 120) crowd_hype = 120;
    fx(soundPlayNoise(6200, 68, 64), 6);
    fx(soundPlayNoise(3600, 30, 44), 18);
}

// A chant from the crowd. which 0 = "THIS IS AWESOME", 1 = "HEY HEY GOODBYE".
void crowd_chant(int which)
{
    if (!tv_crowd || !tv_chants || chant_kind >= 0) return;
    if (which < 0 || which > 1) which = 0;
    chant_kind = which; chant_step = 0; chant_t = 1;
    crowd_hype += 18; if (crowd_hype > 120) crowd_hype = 120;
}

// PLACEHOLDER announcer voice. kind 0 = introducing a wrestler, 1 = "your winner".
// Swap this function for the real recorded voice clips later.
void announcer_say(int kind)
{
    if (!tv_announcer) return;
    ann_kind = kind ? 1 : 0; ann_step = 0; ann_t = 1;
}

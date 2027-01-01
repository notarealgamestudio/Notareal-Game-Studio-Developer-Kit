// ICW crowd and announcer audio, shared by the full game and the studio DS engine.
// Included at the end of theme.c after fx(), sfx() and the sound helpers. Every sound here is generated from the
// DS PSG and noise channels, so it takes no EWRAM and no sample memory.
//
// Mix: the music engine owns channels 0-10 and 15. Channel 11 plays PCM one-shots, 12 holds the chant melody,
// 13 plays announcer tones and other PSG effects, and 14 is the crowd noise (bed, cheers, boos, gasps, claps).
// Chants sit on their own PSG channel and an octave above the bass so the crowd is heard over the music.
// PSG tones must be 256 Hz or higher: lower values overflow the DS timer reload and come out as a squeal.
//
// The announcer voice is a PLACEHOLDER: a short nasal PSG cadence that stands in for a recorded voice.
// Replace announcer_phrase() (or the clips it plays) when real voice clips arrive.

int tv_card = 1, tv_announcer = 1, tv_commentary = 1, tv_crowd = 1, tv_chants = 1;
int tv_in_match = 0;                 // set by match_run: the quiet crowd bed only plays inside a match
int crowd_hype = 20;                 // 0..120: how loud the building is right now; drives the living crowd

#define CROWD_CH_NOISE 14
#define CROWD_CH_CHANT 12
#define CROWD_CH_ANN   13
#define CHANT_EV_MAX   32

static int chant_kind = -1, chant_t, chant_i, chant_n;
static int chant_ev_t[CHANT_EV_MAX], chant_ev_k[CHANT_EV_MAX], chant_ev_hz[CHANT_EV_MAX], chant_ev_vol[CHANT_EV_MAX];
static int crowd_bed_t, ann_t = -1, ann_kind, ann_step;
static int gasp_lock, boo_lock, cheer_lock;
static int noise_hold;               // frames a cheer, boo, gasp or clap owns the noise channel (the bed waits)
static int cheer_t, cheer_pow, boo_t, boo_pow, gasp_t;

// A chant: two repeats of the phrase. k 0 = sung syllable (PSG on ch 12, plus a softer upper voice on ch 13 and a
// little crowd noise), k 1 = a hand clap on the noise channel. kind 0 = "THIS IS AWESOME" (with the clap-clap
// clap-clap-clap after it), kind 1 = "HEY HEY GOODBYE".
static void chant_build(int which)
{
    static const int SYL[2][4]  = { { 0, 24, 48, 72 }, { 0, 28, 56, 84 } };
    static const int HZ[2][4]   = { { 392, 392, 524, 466 }, { 440, 440, 392, 330 } };
    static const int CLAP[2][6] = { { 104, 118, 132, 140, 148, 156 }, { -1, -1, -1, -1, -1, -1 } };
    static const int CYC[2]     = { 184, 124 };
    int n = 0;
    for (int r = 0; r < 2; r++) {
        int base = r * CYC[which], vol = r ? 84 : 98;
        for (int s = 0; s < 4; s++) {
            chant_ev_t[n] = base + SYL[which][s]; chant_ev_k[n] = 0;
            chant_ev_hz[n] = HZ[which][s]; chant_ev_vol[n] = vol; n++;
        }
        for (int c = 0; c < 6; c++) if (CLAP[which][c] >= 0) {
            chant_ev_t[n] = base + CLAP[which][c]; chant_ev_k[n] = 1;
            chant_ev_hz[n] = 0; chant_ev_vol[n] = r ? 78 : 96; n++;
        }
    }
    chant_n = n; chant_i = 0; chant_t = 1;
}

static void chant_tick(void)
{
    if (chant_kind < 0) return;
    if (--chant_t > 0) return;
    if (chant_i >= chant_n) { chant_kind = -1; return; }
    int cur = chant_ev_t[chant_i];
    int hz = chant_ev_hz[chant_i], vol = chant_ev_vol[chant_i];
    if (chant_ev_k[chant_i] == 0) {
        snd_psg_tone(CROWD_CH_CHANT, DutyCycle_50, hz, vol, 64); fx(CROWD_CH_CHANT, 15);
        snd_psg_tone(CROWD_CH_ANN, DutyCycle_12, hz * 2, vol / 3, 64); fx(CROWD_CH_ANN, 12);
        snd_noise_ch(CROWD_CH_NOISE, 3000 + (chant_i & 1) * 300, 36, 64); fx(CROWD_CH_NOISE, 15);
        noise_hold = 16;
    } else {                                             // a clap: bright, short, a little off the beat
        snd_noise_ch(CROWD_CH_NOISE, 5200 + ((chant_i * 137) & 511), vol, 64); fx(CROWD_CH_NOISE, 5);
        noise_hold = 7;
    }
    chant_i++;
    chant_t = chant_i < chant_n ? chant_ev_t[chant_i] - cur : 24;
    if (chant_t < 2) chant_t = 2;
}

static void crowd_decay_tick(void)
{
    if (gasp_lock) gasp_lock--;
    if (boo_lock) boo_lock--;
    if (cheer_lock) cheer_lock--;
    if (noise_hold) noise_hold--;
    chant_tick();
    if (cheer_t > 0) {                                   // the pop swells and falls in short noise bursts
        if (--cheer_t % 14 == 0) {
            int b = cheer_pow >= 2 ? 96 : 78;
            snd_noise_ch(CROWD_CH_NOISE, 2600 + ((cheer_t * 211) & 2047), b - (cheer_t >> 2), 44 + (cheer_t & 31));
            fx(CROWD_CH_NOISE, 16);
        }
        if (cheer_t == 0) { fx(CROWD_CH_NOISE, 18); }
    }
    if (boo_t > 0) {                                     // low rolling boos
        if (--boo_t % 16 == 0) {
            int b = boo_pow >= 2 ? 94 : 76;
            snd_noise_ch(CROWD_CH_NOISE, 700 + ((boo_t * 197) & 511), b - (boo_t >> 3), 64);
            fx(CROWD_CH_NOISE, 18);
        }
        if (boo_t == 0) fx(CROWD_CH_NOISE, 16);
    }
    if (gasp_t > 0 && --gasp_t == 8) {                   // the hush falls into a murmur
        snd_noise_ch(CROWD_CH_NOISE, 3600, 56, 50); fx(CROWD_CH_NOISE, 12);
    }
    if (ann_t >= 0) {
        if (--ann_t <= 0) {
            static const int ANN_HZ[8] = { 330, 392, 294, 349, 262, 311, 440, 294 };
            int n = ann_kind == 1 ? 6 : 7;
            if (ann_step < n) {
                int i = ann_step;
                int hz = ANN_HZ[(i + ann_kind * 3) & 7];
                snd_psg_tone(CROWD_CH_ANN, DutyCycle_25, hz, 96, 64);
                ann_step++;
                ann_t = (i == n - 1) ? 34 : 9 + (i & 1) * 4;
            } else ann_t = -1;
        }
    }
    if (--crowd_bed_t <= 0) {
        crowd_bed_t = 50 + (frame & 31);
        if (tv_crowd && tv_in_match && noise_hold <= 0 && chant_kind < 0) {
            int v = 34 + crowd_hype / 3; if (v > 74) v = 74;
            snd_noise_ch(CROWD_CH_NOISE, 2300 + (frame & 255), v, 32 + ((frame >> 4) & 3) * 16);
            fx(CROWD_CH_NOISE, 48);
            noise_hold = 46;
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
    cheer_lock = power >= 2 ? 26 : 14;
    crowd_hype += power >= 2 ? 26 : 12; if (crowd_hype > 120) crowd_hype = 120;
    cheer_pow = power;
    if (power <= 0) { cheer_t = 28; snd_noise_ch(CROWD_CH_NOISE, 2400, 50, 44); fx(CROWD_CH_NOISE, 28); noise_hold = 28; return; }
    cheer_t = power >= 2 ? 98 : 64;
    snd_noise_ch(CROWD_CH_NOISE, 2700, power >= 2 ? 112 : 92, 40);
    fx(CROWD_CH_NOISE, 30);
    noise_hold = cheer_t;
    boo_t = 0;
}

// Low, rolling boos for a heel. power 0 grumble, 1 medium, 2 loud.
void crowd_boo(int power)
{
    if (!tv_crowd) return;
    if (boo_lock && power < 2) return;
    boo_lock = power >= 2 ? 26 : 14;
    crowd_hype += power >= 2 ? 14 : 7; if (crowd_hype > 120) crowd_hype = 120;
    boo_pow = power;
    if (power <= 0) { boo_t = 26; snd_noise_ch(CROWD_CH_NOISE, 900, 52, 64); fx(CROWD_CH_NOISE, 26); noise_hold = 26; return; }
    boo_t = power >= 2 ? 80 : 50;
    snd_noise_ch(CROWD_CH_NOISE, 760, power >= 2 ? 104 : 86, 64);
    fx(CROWD_CH_NOISE, 26);
    noise_hold = boo_t;
    cheer_t = 0;
}

// A short shocked hush: near fall, counter, big miss.
void crowd_gasp(void)
{
    if (!tv_crowd || gasp_lock) return;
    gasp_lock = 16; gasp_t = 16;
    crowd_hype += 4; if (crowd_hype > 120) crowd_hype = 120;
    snd_noise_ch(CROWD_CH_NOISE, 6200, 96, 64); fx(CROWD_CH_NOISE, 10);
    noise_hold = 20;
}

// A chant from the crowd. which 0 = "THIS IS AWESOME", 1 = "HEY HEY GOODBYE".
void crowd_chant(int which)
{
    if (!tv_crowd || !tv_chants || chant_kind >= 0) return;
    if (which < 0 || which > 1) which = 0;
    chant_kind = which;
    chant_build(which);
    crowd_hype += 18; if (crowd_hype > 120) crowd_hype = 120;
}

// PLACEHOLDER announcer voice. kind 0 = introducing a wrestler, 1 = "your winner".
// Swap this function for the real recorded voice clips later.
void announcer_say(int kind)
{
    if (!tv_announcer) return;
    ann_kind = kind ? 1 : 0; ann_step = 0; ann_t = 1;
}

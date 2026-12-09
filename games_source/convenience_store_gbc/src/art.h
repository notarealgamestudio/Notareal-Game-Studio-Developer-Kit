#ifndef FORGE_ART_H
#define FORGE_ART_H
#include <gb/cgb.h>
extern const unsigned char bg_tiles[];
extern const unsigned char anim_b_tiles[];
extern const unsigned char austin_spr[];
extern const unsigned char walk_spr[];
extern const unsigned char lift_spr[];
extern const unsigned char girl_spr[];
extern const unsigned char shopper_spr[];
extern const unsigned char thief_spr[];
extern const unsigned char maya_spr[];
extern const unsigned char leo_spr[];
extern const unsigned char ray_spr[];
extern const unsigned char hero4_spr[];
extern const unsigned char slime_spr[];
extern const unsigned char boss_spr[];
extern const unsigned char golem_spr[];
extern const unsigned char wyrm_spr[];
extern const unsigned char king_spr[];
extern const unsigned char icon_tiles[];
extern const unsigned char town_map[];
extern const unsigned char town_attr[];
extern const unsigned char gym_map[];
extern const unsigned char gym_attr[];
extern const unsigned char dream_map[];
extern const unsigned char dream_attr[];
extern const palette_color_t town_bg_pal[];
extern const palette_color_t gym_bg_pal[];
extern const palette_color_t dream_bg_pal[];
extern const palette_color_t area_pal[];
extern const palette_color_t spr_pal[];
extern const palette_color_t dream_spr_pal[];
extern const palette_color_t boss_pal[];
extern const unsigned char melody[];
#define BG_TILE_COUNT 132
#define ANIM_FIRST 34
#define ANIM_WALK 52
#define MELODY_STEPS 64
#define STEP_FRAMES 8
#define FONT_TILE 190
#define T_SHELF0 46
#define T_SHELF1 45
#define T_SHELF3 44
#define T_MH1 48
#define T_MH3 47
#define T_BAR0 9
#define T_HUD_BG 0
#define T_M_CURSOR 131
#define FIG_AUSTIN 0
#define FIG_WALK 4
#define FIG_LIFT 8
#define FIG_GIRL 12
#define FIG_SHOPPER 16
#define FIG_THIEF 20
#define FIG_MAYA 24
#define FIG_LEO 28
#define FIG_RAY 32
#define FIG_HERO4 36
#define FIG_SLIME 40
#define FIG_BOSS 44
#define FIG_GOLEM 48
#define FIG_WYRM 52
#define FIG_KING 56
#define FIG_COUNT 15
#define ICON_ALERT 60
#define ICON_HEART 61
#define ICON_SPARK 62
#endif

#include <stddef.h>
/* WP-2.4: prints the byte layout of the engine Slot so tests/test_maker.js can compare it with kit/nrmaker.js (needs gcc). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef signed char s8; typedef signed short s16; typedef signed int s32;
static const unsigned char art_bin[1], pal_bin[1], sky_bin[1];
static const unsigned short *cur_pal; static void blit(const u8*a,int w,int h,int x,int y,int f,int s){} static void blit_op(const u8*a,int w,int h,int x,int y){} static void blit_sc(const u8*a,int w,int h,int x,int y,int dw,int dh,int f){} static void rect(int x,int y,int w,int h,unsigned short c){} static void px(int x,int y,unsigned short c){}
#include "mk_atlas.h"
static unsigned short *fb; static void DC_FlushRange(const void*a,int n){} static void dmaCopyWords(int c,const void*a,void*b,int n){} static u16 gold_mix(u16 c){return c;}
#undef CRGB
#define CRGB(r,g,b) 0
#define C_GOLD 0
#include "mk_art.h"
#include "mk_levels.h"
int main(void) { printf("%d %d %d %d %d %d %d %d %d %d\n", (int)sizeof(Slot), (int)offsetof(Slot, theme), (int)offsetof(Slot, style), (int)offsetof(Slot, len), (int)offsetof(Slot, timer), (int)offsetof(Slot, name), (int)offsetof(Slot, t), (int)offsetof(Slot, o), LW, LH); return 0; }

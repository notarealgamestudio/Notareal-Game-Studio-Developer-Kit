/* Host check for the Somari Maker level generator (needs gcc): every campaign + 300 challenge levels have one START, a GOAL, a key before each door, paired warp pipes and a gap under each lift.
   gcc -w -Iengine/maker2d/source -o /tmp/lvcheck tests/somari_levels_check.c && /tmp/lvcheck   (run from ds/) */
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
#define C_WHITE 0
#include "mk_art.h"
#include "mk_levels.h"
static Slot S1;
int main(void){ int nkey=0,ndoor=0,nlift=0,nwarp=0,bad=0,total=0;
 for(int i=0;i<40+300;i++){ if(i<40) camp_level(&S1,i); else gen_level(&S1,5000+i*31,i%6,i%10,0,1); total++;
  int keyc=-1,doorc=-1,w=0,l=0; for(int c=0;c<S1.len;c++)for(int r=0;r<LH;r++){int t=S1.t[r][c]; if(t==T_KEY){nkey++; if(keyc<0)keyc=c;} if(t==T_DOOR){ndoor++; if(doorc<0)doorc=c;} if(t==T_LIFT){nlift++; l++; if(S1.t[10][c+1]||S1.t[10][c+2]) {bad++;printf("lvl %d lift on ground c%d\n",i,c);} } if(t==T_WARP){nwarp++; w++;}}
  if(doorc>=0&&(keyc<0||keyc>doorc)) {bad++; printf("lvl %d key %d door %d\n",i,keyc,doorc);} if(w&1) {bad++;printf("lvl %d odd warps\n",i);}
  int st=0,go=0; for(int c=0;c<S1.len;c++)for(int r=0;r<LH;r++){ if(S1.t[r][c]==T_START)st++; if(S1.t[r][c]==T_GOAL)go++; } if(st!=1||go<1) bad++;
  /* the door must open the level, not close it: clear every gate the way the engine's clear_gate() does, then look for a
     column solid from the floor up to row 5 (the owner's report: the door went and the wall above it was back) */
  for(int c=0;c<S1.len;c++) for(int r=0;r<LH;r++) if(S1.t[r][c]==T_DOOR){
    int a=r,b=r,y; while(a>0&&S1.t[a-1][c]==T_DOOR)a--; while(b<LH-1&&S1.t[b+1][c]==T_DOOR)b++;
    for(y=a;y<=b;y++) S1.t[y][c]=T_AIR; for(y=a-1;y>=0&&S1.t[y][c]==T_HARD;y--) S1.t[y][c]=T_AIR; }
  for(int c=1;c<S1.len-6;c++) if(solid_t(S1.t[9][c])&&solid_t(S1.t[5][c])) {bad++; printf("lvl %d sealed after the door c%d\n",i,c);} }
 printf("levels %d keys %d doors %d lifts %d warps %d problems %d\n",total,nkey,ndoor,nlift,nwarp,bad); return bad!=0; }

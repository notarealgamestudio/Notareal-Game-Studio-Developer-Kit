// Friendship Bracelets DS visual effects (toon shading, ink outlines, shadow volumes, fog, env mapping,
// 2D/3D sandwiching, HDMA shimmer, capture blur, dual-screen panorama). See fx.c for details.
#ifndef FB_FX_H
#define FB_FX_H

// Colour blocks in the 64x64 toon atlas. Blocks 0..107 belong to the 54 FB_BLDGS entries (base = i*2, roof = i*2+1).
enum {
    FX_C_HEDGE = 108, FX_C_WOOD, FX_C_DARK, FX_C_LAMP, FX_C_LAMPLIT, FX_C_DOORGLASS, FX_C_WINGLASS, FX_C_HANDLE,
    FX_C_STONE, FX_C_STONE2, FX_C_STONE3, FX_C_WATER, FX_C_WATER2, FX_C_TRUNK, FX_C_LEAF, FX_C_LEAF2, FX_C_FLOWER,
    FX_C_BENCH, FX_C_BENCH2, FX_C_METAL, FX_C_CREAM, FX_C_ROOFBOX, FX_C_PLAT1, FX_C_PLAT2, FX_C_WHITE, FX_C_GOLD,
    FX_C_STAGE1, FX_C_STAGE2, FX_C_STAGE3, FX_C_MAX
};

#define FX_ID_PLAYER  2
#define FX_ID_PROMPT 16
#define FX_ID_ENV    24

extern int fx_toon_tex;      // texture id of the toon atlas (bound with BIND(fx_toon_tex) before tbox)
extern const s8 fx_sin[64];  // sin(2*pi*i/64) * 127, integer table for the per-frame effects

void fx_init(void);
void fx_tick(void);                      // call right after swiWaitForVBlank(): HDMA re-arm + OAM flush
void fx_layers_reload(void);             // (re)copy sky, shimmer tiles/map and palette into VRAM
void fx_set_sky(int district, int hour); // re-theme sky palette 0..63 and fog colour
void fx_sky_scroll(int x);               // horizontal sky bitmap scroll (pixels, wraps at 512)
void fx_sky_clear(void);                 // glClearColor = current sky zenith (opaque) for the panorama mode
void fx_shimmer(int enable, int frame, int yscroll);  // BG1 glint overlay + per-line HDMA wave
void fx_particles(int count, int frame);              // OBJ sparkles / petals drifting over the 3D view
void fx_edge_colors(int frame);                       // animate the 8 entry edge colour table
void fx_env_sphere(float x, float y, float z, float rad, int spin);  // chrome sphere (world metres)
void fx_shadow_person(float x, float z, float hw, float h);          // 1-bit stencil shadow volume (call in shadow pass)
void fx_shadow_box(float x, float z, float hw, float h, float ex, float ey, float ez);
void fx_beacon(float x, float y, float z, int frame);  // glowing prompt marker (uses FX_ID_PROMPT)
int fx_capture_active(void);
void fx_capture_begin(u16 stage_col);
void fx_capture_frame(void);
void fx_capture_end(void);
void fx_pano_enter(void);
void fx_pano_frame(int top_main);
void fx_pano_end(void);

// gfx.c helpers
void poly_toon(int id);
void poly_fog(int id);
void tbox(float x0, float y0, float z0, float x1, float y1, float z1, int block);

#endif

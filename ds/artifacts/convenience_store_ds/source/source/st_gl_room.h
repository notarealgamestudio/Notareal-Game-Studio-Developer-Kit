/* st_gl_room.h - DS hardware-3D interiors (STORE_DS_GL): tiled vinyl floor, baseboards, ceiling light panels,
 * sky-gradient windows, 3D gondola shelves with product strips and a checkout counter in Quick Mart, 3D arcade
 * cabinets and a prize counter in Holo Hits, and richer furniture for the remaining rooms. Everything is drawn
 * in one anchor at the room centre, so the vertices stay tiny (+-7 m = 0.9 GL units). */
#ifndef ST_GL_ROOM_H
#define ST_GL_ROOM_H

static void gl_room_push(void)
{
    glPushMatrix();
    glTranslatef((ROOM_W * 0.5f - camx) * GSC, -camy * GSC, (ROOM_D * 0.5f - camz) * GSC);
}
/* box in room metres (drawn in the current room anchor) */
static void gl_rbox(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    g_boxl(x0 - ROOM_W * 0.5f, y0, z0 - ROOM_D * 0.5f, x1 - ROOM_W * 0.5f, y1, z1 - ROOM_D * 0.5f, r, g, b);
}
/* textured quad on a wall facing the room camera (+z), u in texels from the left, v in texels from the top */
static void gl_rtex_front(float x0, float y0, float x1, float y1, float z, float u0, float v0, float u1, float v1, int r, int g, int b)
{
    float ox = ROOM_W * 0.5f, oz = ROOM_D * 0.5f;
    g_rgb(r, g, b);
    glBegin(GL_QUADS);
    gt(u0, v1); gv(x0 - ox, y0, z - oz);
    gt(u1, v1); gv(x1 - ox, y0, z - oz);
    gt(u1, v0); gv(x1 - ox, y1, z - oz);
    gt(u0, v0); gv(x0 - ox, y1, z - oz);
    glEnd();
}
/* whole-room tiled vinyl floor: 64-texel tile texture = 2 m, so 32 texels per metre */
static void gl_rfloor(int fr, int fg, int fb)
{
    float ox = ROOM_W * 0.5f, oz = ROOM_D * 0.5f;
    int r = fr + 6; if (r > 31) r = 31; int g = fg + 6; if (g > 31) g = 31; int b = fb + 6; if (b > 31) b = 31;
    float u1 = ROOM_W * 32.0f, v1 = ROOM_D * 32.0f;
    g_bind(gtex_floor);
    g_rgb(r, g, b);
    glBegin(GL_QUADS);
    gt(0, v1); gv(-ox, 0, -oz);
    gt(0, 0); gv(-ox, 0, ROOM_D - oz);
    gt(u1, 0); gv(ROOM_W - ox, 0, ROOM_D - oz);
    gt(u1, v1); gv(ROOM_W - ox, 0, -oz);
    glEnd();
}
/* three back-wall windows with a painted sky gradient (4 bands) and a light frame */
static void gl_room_windows(float n, float dusk)
{
    int tr = g_comb(10, 1, n), tg = g_comb(18, 2, n), tb = g_comb(29, 7, n);
    int br = g_comb(22, 3, n), bg = g_comb(27, 5, n), bb = g_comb(30, 11, n);
    br = g_comb(br, 28, dusk * 0.7f); bg = g_comb(bg, 14, dusk * 0.7f); bb = g_comb(bb, 10, dusk * 0.7f);
    float ox = ROOM_W * 0.5f, oz = ROOM_D * 0.5f;
    g_bind(0);
    for (int w = 0; w < 3; w++)
    {
        float x0 = 2.0f + w * 4.2f, x1 = 4.0f + w * 4.2f, y0 = 1.6f, y1 = 3.2f;
        glBegin(GL_QUADS);
        for (int k = 0; k < 4; k++)
        {
            float ya = y1 - (y1 - y0) * k * 0.25f, yb = y1 - (y1 - y0) * (k + 1) * 0.25f;
            g_rgb(g_comb(tr, br, k * 0.25f), g_comb(tg, bg, k * 0.25f), g_comb(tb, bb, k * 0.25f));
            gv(x0 - ox, ya, 0.05f - oz); gv(x1 - ox, ya, 0.05f - oz);
            g_rgb(g_comb(tr, br, (k + 1) * 0.25f), g_comb(tg, bg, (k + 1) * 0.25f), g_comb(tb, bb, (k + 1) * 0.25f));
            gv(x1 - ox, yb, 0.05f - oz); gv(x0 - ox, yb, 0.05f - oz);
        }
        glEnd();
        gl_rbox(x0 - 0.1f, 1.5f, 0.02f, x1 + 0.1f, 1.62f, 0.12f, 27, 27, 29);                    /* sill */
        gl_rbox((x0 + x1) * 0.5f - 0.05f, 1.6f, 0.05f, (x0 + x1) * 0.5f + 0.05f, 3.2f, 0.12f, 27, 27, 29); /* mullion */
        gl_rbox(x0 - 0.1f, 3.2f, 0.02f, x1 + 0.1f, 3.3f, 0.12f, 21, 21, 23);                    /* lintel */
    }
}
/* floor, baseboards, ceiling light panels and windows shared by every room */
static void gl_room_shell(float fr, float fg, float fb, float wr, float wg, float wb)
{
    float hr = game_min / 60.0f, n = night_amt();
    float dusk = (hr > 16.5f && hr < 20.5f) ? 1.0f - f_abs(hr - 18.5f) / 2.0f : (hr > 5.0f && hr < 8.0f) ? 1.0f - f_abs(hr - 6.4f) / 1.6f : 0; if (dusk < 0) dusk = 0;
    gl_rfloor((int)fr, (int)fg, (int)fb);
    int br = (int)(wr * 0.5f), bg = (int)(wg * 0.5f), bb = (int)(wb * 0.5f);
    gl_rbox(0, 0, 0, ROOM_W, 0.18f, 0.07f, br, bg, bb);                                    /* baseboards */
    gl_rbox(0, 0, 0, 0.07f, 0.18f, ROOM_D, br, bg, bb);
    gl_rbox(ROOM_W - 0.07f, 0, 0, ROOM_W, 0.18f, ROOM_D, br, bg, bb);
    gl_rbox(3.5f - 0.9f, 4.14f, 3.3f, 3.5f + 0.9f, 4.18f, 4.1f, 31, 31, 27);               /* ceiling light panels */
    gl_rbox(7.0f - 0.9f, 4.14f, 3.3f, 7.0f + 0.9f, 4.18f, 4.1f, 31, 31, 27);
    gl_rbox(10.5f - 0.9f, 4.14f, 3.3f, 10.5f + 0.9f, 4.18f, 4.1f, 31, 31, 27);
    gl_room_windows(n, dusk);
}

/* all furniture for the current room (th), drawn inside one room-centre anchor */
static void gl_room_furniture(int th, int fr, int fg, int fb, int wr, int wg, int wb)
{
    gl_room_push();
    gl_room_shell((float)fr, (float)fg, (float)fb, (float)wr, (float)wg, (float)wb);
    if (th == 1)
    {
        /* Quick Mart: three 3D gondola shelves with product strips (centres z 1.6, 3.8, 6.0 = the collision rows) */
        for (int r = 0; r < 3; r++)
        {
            float z = 1.6f + r * 2.2f;
            gl_rbox(1.5f, 0, z - 0.42f, 8.5f, 0.22f, z + 0.42f, 15, 15, 17);                 /* plinth */
            gl_rbox(1.5f, 0.22f, z - 0.07f, 8.5f, 1.70f, z + 0.07f, 21, 21, 24);             /* centre panel */
            gl_rbox(1.45f, 1.70f, z - 0.30f, 8.55f, 1.78f, z + 0.30f, 28, 28, 30);           /* canopy cap */
            for (int s = 0; s < 3; s++)
            {
                float sy = 0.40f + s * 0.44f;
                gl_rbox(1.5f, sy - 0.05f, z + 0.05f, 8.5f, sy, z + 0.44f, 25, 25, 27);       /* shelf board */
                gl_rbox(1.5f, sy - 0.075f, z + 0.42f, 8.5f, sy - 0.045f, z + 0.46f, 29, 26, 10); /* yellow price rail */
                g_bind(gtex_products);
                gl_rtex_front(1.55f, sy, 8.45f, sy + 0.34f, z + 0.435f, 0, 4.8f, 6.9f * 80.0f, 32.0f, 31, 31, 31);
            }
        }
        /* checkout counter (x 10.4..11.2, z 3.5..8.5 = the collision box), belt and register */
        gl_rbox(10.4f, 0, 3.5f, 11.2f, 1.0f, 8.5f, 17, 11, 7);
        gl_rbox(10.34f, 1.0f, 3.44f, 11.26f, 1.07f, 8.56f, 30, 26, 20);
        gl_rbox(10.5f, 1.07f, 6.0f, 11.1f, 1.09f, 7.6f, 6, 6, 7);                             /* belt */
        gl_rbox(10.55f, 1.07f, 5.1f, 11.05f, 1.22f, 5.6f, 23, 23, 25);                       /* register base */
        gl_rbox(10.62f, 1.22f, 5.12f, 10.98f, 1.46f, 5.30f, 6, 18, 12);                      /* display */
        gl_rbox(10.62f, 1.46f, 5.14f, 10.98f, 1.50f, 5.26f, 25, 24, 22);
        /* produce crates in the front-left corner */
        for (int k = 0; k < 3; k++)
        {
            float cz = 8.05f + k * 0.5f;
            gl_rbox(0.25f, 0, cz, 1.35f, 0.55f, cz + 0.48f, 20, 14, 8);
            gl_rbox(0.32f, 0.55f, cz + 0.07f, 1.28f, 0.80f, cz + 0.41f, k == 0 ? 10 : k == 1 ? 26 : 28, k == 0 ? 24 : k == 1 ? 8 : 16, k == 2 ? 5 : 8);
        }
        /* glass-door fridge along the right wall (x 12.4..13.8, z 0.2..2.6) */
        gl_rbox(12.4f, 0, 0.2f, 13.8f, 2.4f, 2.6f, 24, 28, 31);
        gl_rbox(12.62f, 0.35f, 2.60f, 13.00f, 2.20f, 2.64f, 9, 18, 28);                       /* three glass doors */
        gl_rbox(13.05f, 0.35f, 2.60f, 13.43f, 2.20f, 2.64f, 9, 18, 28);
        gl_rbox(13.48f, 0.35f, 2.60f, 13.72f, 2.20f, 2.64f, 9, 18, 28);
        gl_rbox(12.55f, 0.25f, 2.60f, 12.60f, 2.30f, 2.66f, 28, 28, 29);                     /* door frames */
        gl_rbox(13.76f - 0.06f, 0.25f, 2.60f, 13.76f, 2.30f, 2.66f, 28, 28, 29);
        /* red shop sign strip over the back wall */
        gl_rbox(5.0f, 3.0f, 0.07f, 9.0f, 3.55f, 0.11f, 28, 6, 4);
        gl_rbox(5.1f, 3.12f, 0.11f, 8.9f, 3.42f, 0.13f, 29, 29, 26);
    }
    else if (th == 11)
    {
        /* Holo Hits arcade: four 3D cabinets along the back wall (x 1.0..11.6, z 0.2..1.2) */
        static const unsigned char AC[4][3] = { { 20, 9, 30 }, { 8, 15, 30 }, { 29, 9, 12 }, { 8, 24, 16 } };
        static const unsigned char AM[4][3] = { { 30, 26, 8 }, { 8, 26, 28 }, { 30, 16, 8 }, { 22, 30, 10 } };
        for (int k = 0; k < 4; k++)
        {
            float cx = 1.8f + k * 2.5f, x0 = cx - 0.78f, x1 = cx + 0.78f;
            gl_rbox(x0, 0, 0.2f, x1, 2.05f, 1.18f, AC[k][0], AC[k][1], AC[k][2]);
            gl_rbox(x0 + 0.06f, 0.25f, 1.18f, x1 - 0.06f, 0.80f, 1.25f, 10, 10, 14);         /* coin door */
            gl_rbox(x0, 2.05f, 0.28f, x1, 2.22f, 1.08f, AM[k][0], AM[k][1], AM[k][2]);       /* marquee */
            gl_rbox(x0 + 0.12f, 0.92f, 1.10f, x1 - 0.12f, 1.86f, 1.24f, 5, 5, 8);            /* screen bezel */
            g_bind(gtex_arcade);
            gl_rtex_front(x0 + 0.20f, 1.02f, x1 - 0.20f, 1.76f, 1.245f, 0, 0, 32, 32, 31, 31, 31);
            gl_rbox(x0 + 0.05f, 0.84f, 1.20f, x1 - 0.05f, 0.92f, 1.50f, 14, 14, 18);         /* control panel */
            gl_rbox(cx - 0.22f, 0.92f, 1.32f, cx - 0.14f, 1.08f, 1.40f, 28, 6, 6);           /* joystick + button */
            gl_rbox(cx + 0.10f, 0.92f, 1.32f, cx + 0.24f, 0.97f, 1.40f, 28, 26, 6);
        }
        /* prize counter (x 8..12, z 5..7) with monitor, prize box and shelf */
        gl_rbox(8.0f, 0, 5.0f, 12.0f, 0.86f, 7.0f, 12, 8, 18);
        gl_rbox(7.9f, 0.86f, 4.9f, 12.1f, 0.95f, 7.1f, 30, 22, 10);
        gl_rbox(8.3f, 0.95f, 5.4f, 9.0f, 1.35f, 5.8f, 6, 6, 8);
        gl_rbox(8.35f, 1.00f, 5.8f, 8.95f, 1.30f, 5.83f, 8, 24, 24);
        gl_rbox(10.2f, 0.95f, 5.6f, 11.6f, 1.40f, 6.4f, 24, 18, 8);
        gl_rbox(10.4f, 1.40f, 5.8f, 11.4f, 1.60f, 6.2f, 26, 10, 22);
        /* bench on the left (x 1..3, z 5..8) */
        gl_rbox(1.0f, 0.35f, 5.0f, 3.0f, 0.52f, 8.0f, 18, 8, 12);
        gl_rbox(1.0f, 0.52f, 7.72f, 3.0f, 1.05f, 8.0f, 22, 10, 14);
        gl_rbox(1.05f, 0, 5.05f, 1.25f, 0.35f, 5.25f, 7, 7, 9);
        gl_rbox(2.75f, 0, 7.55f, 2.95f, 0.35f, 7.75f, 7, 7, 9);
        /* neon strips on the back wall */
        gl_rbox(0.5f, 3.0f, 0.07f, 6.0f, 3.12f, 0.12f, 28, 8, 28);
        gl_rbox(8.0f, 3.0f, 0.07f, 13.5f, 3.12f, 0.12f, 8, 24, 28);
    }
    else if (th == 8 || th == R_SET)
    {
        gl_rbox(2.0f, 0, 2.0f, 6.0f, 0.6f, 3.2f, 16, 6, 6);                                  /* sofa */
        gl_rbox(2.1f, 0.6f, 2.9f, 3.0f, 1.28f, 3.2f, 19, 8, 8);
        gl_rbox(3.5f, 0.6f, 2.9f, 4.5f, 1.28f, 3.2f, 19, 8, 8);
        gl_rbox(5.0f, 0.6f, 2.9f, 5.9f, 1.28f, 3.2f, 19, 8, 8);
        gl_rbox(9.0f, 0, 2.0f, 10.5f, 1.0f, 3.5f, 9, 8, 6);                                  /* desk */
        gl_rbox(8.94f, 1.0f, 1.94f, 10.56f, 1.07f, 3.56f, 20, 16, 10);
        gl_rbox(9.3f, 1.07f, 2.3f, 10.1f, 1.07f + 0.34f, 2.42f, 7, 7, 9);                   /* laptop */
        gl_rbox(9.34f, 1.12f, 2.42f, 10.06f, 1.38f, 2.45f, 10, 22, 30);
        gl_rbox(5.0f, 1.5f, 0.06f, 8.0f, 3.2f, 0.10f, 28, 28, 27);                           /* whiteboard */
        gl_rbox(6.2f, 2.1f, 0.10f, 6.8f, 2.6f, 0.14f, 6, 12, 22);
        if (th == R_SET)
        {
            gl_rbox(1.0f, 0, 6.0f, 3.0f, 2.2f, 7.0f, 6, 6, 8);                               /* lighting rigs */
            gl_rbox(11.0f, 0, 6.0f, 13.0f, 2.2f, 7.0f, 6, 6, 8);
            gl_rbox(5.5f, 0, 1.2f, 8.5f, 0.5f, 2.2f, 24, 20, 8);                             /* camera dolly */
            gl_rbox(6.4f, 0.5f, 1.4f, 7.6f, 1.0f, 2.0f, 10, 10, 12);
        }
    }
    else if (th == 3)
    {
        gl_rbox(5.0f, 0, 0.2f, 9.0f, 0.8f, 1.6f, 28, 18, 6);                                /* altar table */
        gl_rbox(4.86f, 0.8f, 0.1f, 9.14f, 0.88f, 1.72f, 30, 24, 10);
        gl_rbox(6.6f, 0.88f, 0.5f, 7.4f, 1.1f, 1.1f, 20, 14, 8);
        gl_rbox(6.85f, 2.6f, 0.5f, 7.15f, 3.4f, 0.8f, 29, 23, 9);                           /* golden figure */
        gl_rbox(6.9f, 3.4f, 0.55f, 7.1f, 3.75f, 0.75f, 30, 26, 12);
        gl_rbox(6.75f, 1.1f, 0.6f, 7.25f, 2.6f, 0.7f, 24, 18, 8);
        gl_rbox(3.0f, 0, 6.0f, 4.0f, 0.2f, 8.0f, 24, 8, 6);                                 /* prayer mats */
        gl_rbox(10.0f, 0, 6.0f, 11.0f, 0.2f, 8.0f, 24, 8, 6);
    }
    else if (th == 10)
    {
        gl_rbox(1.0f, 0, 1.0f, 5.0f, 0.4f, 3.0f, 6, 6, 7);                                  /* desks */
        gl_rbox(0.95f, 0.4f, 0.95f, 5.05f, 0.46f, 3.05f, 13, 13, 15);
        gl_rbox(2.2f, 0.46f, 1.2f, 3.4f, 0.95f, 1.35f, 8, 16, 24);
        gl_rbox(3.5f, 0.46f, 1.25f, 4.3f, 0.70f, 1.42f, 22, 22, 24);
        gl_rbox(9.0f, 0, 1.0f, 12.5f, 1.1f, 2.0f, 14, 12, 4);                               /* counter */
        gl_rbox(8.94f, 1.1f, 0.94f, 12.56f, 1.17f, 2.06f, 26, 22, 12);
        gl_rbox(11.2f, 1.17f, 1.15f, 11.9f, 1.55f, 1.35f, 7, 7, 9);
        gl_rbox(11.26f, 1.2f, 1.35f, 11.84f, 1.5f, 1.38f, 8, 22, 26);
        for (int k = 0; k < 3; k++) gl_rbox(1.0f + k * 4.2f, 0, 6.0f, 3.5f + k * 4.2f, 0.9f, 8.0f, 24 - k * 6, 4 + k * 2, 3);
    }
    else if (th == 9)
    {
        gl_rbox(2.0f, 0, 2.0f, 5.0f, 0.5f, 3.0f, 12, 8, 5);                                 /* beds */
        gl_rbox(2.1f, 0.5f, 2.1f, 3.2f, 0.64f, 2.9f, 29, 28, 26);
        gl_rbox(2.0f, 0, 2.0f, 5.0f, 1.0f, 2.15f, 20, 14, 9);
        gl_rbox(9.0f, 0, 3.0f, 12.0f, 0.5f, 4.2f, 12, 8, 5);
        gl_rbox(9.4f, 0.5f, 3.1f, 11.0f, 0.64f, 4.1f, 29, 28, 26);
        gl_rbox(9.0f, 0, 3.0f, 12.0f, 1.0f, 3.15f, 20, 14, 9);
        gl_rbox(1.0f, 0, 6.0f, 2.2f, 1.1f, 7.0f, 8, 6, 5);                                  /* plant pot + plant */
        gl_rbox(1.25f, 1.1f, 6.25f, 1.95f, 2.2f, 6.75f, 6, 20, 8);
    }
    else if (th == R_HOTEL)
    {
        gl_rbox(1.0f, 0, 1.0f, 5.0f, 0.6f, 4.0f, 24, 20, 14);                               /* bed */
        gl_rbox(1.0f, 0.6f, 1.0f, 5.0f, 1.5f, 1.2f, 14, 10, 8);
        gl_rbox(1.3f, 0.6f, 1.25f, 2.6f, 0.80f, 2.25f, 29, 29, 27);
        gl_rbox(3.4f, 0.6f, 1.25f, 4.7f, 0.80f, 2.25f, 29, 29, 27);
        gl_rbox(8.0f, 0, 5.0f, 12.0f, 0.8f, 7.0f, 10, 7, 5);                                /* dresser + TV */
        gl_rbox(8.0f, 0.8f, 5.2f, 11.5f, 1.0f, 6.8f, 24, 24, 20);
        gl_rbox(9.3f, 1.0f, 5.4f, 10.7f, 1.7f, 5.65f, 7, 7, 9);
        gl_rbox(9.4f, 1.08f, 5.65f, 10.6f, 1.62f, 5.68f, 10, 18, 28);
        gl_rbox(0.2f, 2.8f, 0.06f, 5.8f, 2.9f, 0.11f, 18, 14, 10);                          /* curtain rail */
        for (int k = 0; k < 6; k++) gl_rbox(0.6f + k * 0.9f, 0.9f, 0.06f, 0.64f + k * 0.9f, 2.8f, 0.12f, 26, 6, 6);
    }
    else if (th == R_LOFT)
    {
        gl_rbox(1.0f, 0, 6.0f, 5.0f, 0.6f, 8.0f, 10, 12, 18);                               /* kitchen counter */
        gl_rbox(0.94f, 0.6f, 5.94f, 5.06f, 0.68f, 8.06f, 22, 22, 26);
        gl_rbox(1.4f, 0.68f, 6.6f, 2.6f, 0.70f, 7.4f, 8, 8, 10);                            /* sink */
        gl_rbox(9.0f, 0, 1.0f, 13.0f, 0.9f, 3.0f, 6, 6, 7);                                 /* media unit + TV */
        gl_rbox(9.5f, 0.9f, 1.2f, 10.5f, 1.3f, 2.0f, 4, 4, 5);
        gl_rbox(10.9f, 0.9f, 1.3f, 12.7f, 1.9f, 1.42f, 8, 10, 16);
        gl_rbox(11.0f, 0.96f, 1.42f, 12.6f, 1.84f, 1.45f, 10, 20, 30);
        gl_rbox(5.0f, 0, 1.0f, 8.0f, 1.4f, 1.6f, 4, 4, 6);                                  /* sofa back */
        gl_rbox(5.1f, 1.4f, 1.05f, 6.4f, 1.9f, 1.5f, 8, 8, 12);
        gl_rbox(6.6f, 1.4f, 1.05f, 7.9f, 1.9f, 1.5f, 8, 8, 12);
    }
    else if (th >= 200 && th < 300)
    {
        gl_rbox(1.0f, 0, 1.0f, 4.0f, 0.7f, 3.0f, 24, 12, 8);                                /* table */
        gl_rbox(0.94f, 0.7f, 0.94f, 4.06f, 0.78f, 3.06f, 28, 22, 14);
        gl_rbox(10.0f, 0, 5.0f, 13.0f, 0.5f, 7.0f, 10, 8, 6);                               /* bench */
        gl_rbox(1.0f, 0, 8.0f, 1.4f, 0.8f, 9.4f, 22, 18, 12);                               /* shelves with goods */
        gl_rbox(1.0f, 1.4f, 8.0f, 1.4f, 2.1f, 9.4f, 22, 18, 12);
        gl_rbox(1.02f, 0.8f, 8.15f, 1.38f, 1.1f, 8.7f, 26, 8, 8);
        gl_rbox(1.02f, 0.8f, 8.8f, 1.38f, 1.06f, 9.3f, 8, 20, 26);
        gl_rbox(1.02f, 1.4f, 8.15f, 1.38f, 1.70f, 8.7f, 28, 24, 8);
        gl_rbox(1.02f, 1.4f, 8.8f, 1.38f, 1.66f, 9.3f, 10, 22, 10);
    }
    else
    {
        /* generic room counter (x 9..12.5, z 3..4) with top slab, register and screen */
        gl_rbox(9.0f, 0, 3.0f, 12.5f, 1.02f, 4.0f, 16, 12, 9);
        gl_rbox(8.94f, 1.02f, 2.94f, 12.56f, 1.10f, 4.06f, 26, 22, 16);
        gl_rbox(9.4f, 1.10f, 3.3f, 10.0f, 1.40f, 3.7f, 20, 20, 22);
        gl_rbox(9.5f, 1.40f, 3.42f, 9.9f, 1.62f, 3.52f, 8, 20, 24);
        gl_rbox(10.8f, 1.10f, 3.2f, 11.9f, 1.45f, 3.8f, 18, 14, 10);
    }
    glPopMatrix(1);
}
#endif /* ST_GL_ROOM_H */

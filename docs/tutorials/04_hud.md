# 4. HUD layout

Open **Story**, then **HUD layout**. A piece is a label, a number, a meter, a timer or a clock. Pick a screen corner (TL TR BL BR TC BC); pieces stack inside the safe area so they never overlap. The canvas shows exactly where the ROM will draw them.

Press **Export** to get `hud_gen.h`. Engines draw it with `hud_draw_layout()` (`ds/engine/common/nrhud.h`). Tests: `ds/tests/test_nrhudlayout.js` and a C check that the placement matches.

Not finished: only Moonlight Holler DS draws from the layout today; the other engines still use their own HUD code (WP-5.6).

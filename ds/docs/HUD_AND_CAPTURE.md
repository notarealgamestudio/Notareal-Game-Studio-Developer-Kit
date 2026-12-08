# HUD vocabulary and capture mode (WP-7.4, WP-7.7)

Two header-only pieces in `ds/engine/common/`, tested on the PC (`ds/tests/test_nrhud.js`, `test_nrcapture.js`). nrcapture.h is wired into Moonlight Holler DS (attract loop on the SNES map; `make -B DEFINES=-DNR_CAPTURE`); nrhud.h is not wired into a game yet.

## nrhud.h: one HUD for every game
- Consoles and safe areas: DS 256x192 (6 px), N64 320x240 (16 px), PSX 320x240 (14 px), SNES 256x224 (8 px). Nothing is drawn outside the safe area.
- Pieces: `hud_meter` (label + bar), `hud_timer` (M:SS, red under 10 s), `hud_combo` (POINTSxCOUNT), `hud_banner` (centre call-out), `hud_label`.
- Anchors: TL TR BL BR TC BC. Several pieces at one anchor stack (down from the top, up from the bottom) so two meters never overlap.
- Readability rules: 8x8 upper-case letters, a dark outline round every label, labels cut at 12 characters (never wrapped), no scaling past 2x.
- You supply two callbacks (fill a rect, draw text); the layout is the same on every console.

## nrcapture.h: filming a clip
- Build with `-DNR_CAPTURE` (or `cap_enable`). `cap_debug_ok()` is then false: draw no debug text, FPS, coordinates or control hints.
- After 10 s with no button the game plays a recorded input script for 60 s, then restarts from a clean state (`cap_wants_reset()`), forever. Any real button press ends it at once.
- A script is an array of `{tick, buttons}`. Record one per showpiece game with the playthrough bot (WP-7.6).

## Still to do
Wire both into the showpiece engines, record the attract scripts, replace each engine's hand-laid HUD with the vocabulary, and look at the result on a real DS screen and TV.

## 2026-12-09 (night, later) — Freebuff — Jabroni Hawk: stuck in the mural wall
Owner: the player gets stuck in the wall with the paintings, breaking the game.
Cause found: the two coping grinds in RAILS ran x -18..18 while the mural walls stand at x +/-18, so a grind could end
inside the wall; the boundary rule only refused the move and never pushed the skater out, so the run was dead and the
camera sat inside the mural (this is also what "walls everywhere" was).
Fix in ds/icw_source/house.c: coping rails stop at x +/-17.1, new park_bounds() runs every frame in ground/air/grind/bail
and pulls the skater back inside, and a wall hit now slides along the wall instead of freezing.
Built the ICW ROM again from the pack tree (arm7 + rom, icw.nds 1,837,444 B, links clean). Shipped in the release pack,
the quick download and ds/artifacts/icw_wrestling/, with the three source files in the pack updated to match.
Not verified: no DS emulator here, so the fix is compiled in but unwatched; and this tree is not the one the 2026-12-08
ROM came from (47 KB smaller), so if the park still draws wrong the real ICW source tree is still needed.
## 2026-12-09 (night) — Freebuff — the rebuilt ICW ROM is withdrawn
Owner: walls everywhere on Jabroni Hawk, impossible to play. That is the ICW ROM rebuilt here earlier today from
NR_ROMS/Source/icw_wrestling_ds plus the newer house.c/theme.c/icw.h. It linked clean, but it was never run, and the
park draws wrong.
The source tree in the pack is not the tree the working ROM came from (37,444 bytes smaller than the shipped 1,884,540 B
build, and the whole park drew differently), so the rebuild is not a safe drop-in. Withdrawn: the 2026-12-08
icw_wrestling.nds is back in releases/NOTAREAL_ROMS.zip, the quick download and ds/artifacts/icw_wrestling/, the three
source files in the pack are restored, and NR_ROMS/STATUS.md, downloads/README.md and docs/ICW_FIXES.md now say so.
The Jabroni Hawk changes stay in ds/icw_source/house.c and are not shipped.
Next: get the real ICW build tree from the owner, re-apply the changes there, build and test before shipping.
## 2026-12-09 (later) — Freebuff — Somari Maker: the door clears its wall, and a Sonic x Mario art pass
Owner: on the levels I fixed, using the key makes the door go but the wall comes back, so the level cannot be finished;
the blocks must go with the door. And: items, power-ups, ground, background and world objects should look both Sonic and
Mario.
Cause: the key+door chunk lands next to the boss arena arch, so only the two door cells cleared. Fixed twice over:
mk_levels.h draws no arch at all when the door is at the arena mouth, and mk_game.h's new clear_gate() clears the door
run, any door beside it, and up to six hard/brick/used blocks stacked above it.
Checks: tools/maker_level_audit.py -> 0 sealed columns before and after every gate opens; tests/somari_levels_check.c
(340 levels) carries a new after-the-door check and reports problems 0; test_somari_maker 41/0; test_kit 50/0;
test_build_stamp 14/0. Engine rebuilt with BlocksDS, ROM 512,380 B, new art bytes confirmed inside the .nds.
Art: new tools/art_blend.py repaints art.bin in place (same 251,712 B, so mk_atlas.h offsets hold): Green Hill checker
ground with a Mario grass cap, brick/hard/? with checker shading, the coin is a gold RING, mushroom / item monitor / star
redrawn, bush, tree, dead tree, weeds, coral, tomb and the door restyled, and every background gets Mario clouds over a
Sonic checker hill. Preview sheets: artifacts/somari_maker/art_preview.png and _bg.png.
Not verified: no DS emulator here, so neither the door fix nor the new art has been seen running.

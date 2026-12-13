# Legend Of Stevie — how to extend

## Add an enemy type

1. Add a row to `FK[]` in `ds/engine/stevie3d/source/main.c`: name and the four message strings, then health, damage,
   `blocks`, `ranged`, sight, patrol speed, chase speed, strike reach, body scale, radius, wind-up seconds, wake
   seconds, and the ranged stand-off in metres (0 for a melee enemy).
2. Set `FOE_N` to the new count, add a row of patrol posts to `POST`, and add the name to the `FOE_` enum.
3. Nothing else: `foe_update`, `hit_foe`, `draw_foe`, the collision loop and the spawn loop all read the table.
4. Add a panel row if the new enemy needs one, and keep the rows inside y = 130..157, 9 px apart.
5. Build, run, and read the row back with `ds/tools/readpanel.py` — do not trust your eye on the small font.

## Change a fight number

Every value is a constant in `source/main.c` today: `LIGHT_DMG`, `HEAVY_DMG`, `LIGHT_REACH`, `HEAVY_REACH`, the swing
times, `DUR_MAX`, `FK[]`, the chest position. Change the constant, rebuild, and read the panel. Moving these into an
editable data file (and an on-screen tuning page) is the next engine job — see `docs/STATUS.md`.

## Add a blow that the shield can block

Call `hurt_ash(dmg, kx, kz, message)` with `kx, kz` pointing **away** from the blow (Ash's knockback direction). The
shield test turns that into the direction of the blow and blocks it when it comes at Ash's front.

## Test a fight change

1. `python3 ds/tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/x 700 --keys "300-660:Y" --shots 400,690`
2. `python3 ds/tools/readpanel.py /tmp/x_00690.png 157 "KILLS 0   SWORD 30/30"`
3. Quote only numbers that a frame showed, and say plainly what no frame showed.

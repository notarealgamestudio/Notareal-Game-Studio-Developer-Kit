# Legend Of Stevie — problems and fixes

```
PROBLEM: The whole world slides past at twice the walking speed, and props look planted only at the origin.
CONTEXT: stevie3d, all drawing; first camera build.
CAUSE: Geometry was built relative to Ash (vertex = world - player) while gluLookAt was given Ash's absolute position.
FIX: Draw relative and place the camera at (eye - player) looking at (0, EYE, 0); subtract the player height from y too.
VERIFY: The plateau, trees and pillars stay still while Ash walks; docs/LEGEND_OF_STEVIE.md rule 7.
```

```
PROBLEM: A DS 3D scene of ~11,000 vertices ran at 8 fps.
CONTEXT: stevie3d, per-frame tree and mountain build.
CAUSE: sinf()/cosf() per vertex and per tree: about 1,000 software trig calls a frame.
FIX: Build every repeated mesh once at boot into s16 tables and add the position per frame with integer adds.
VERIFY: The same scene drew with a handful of trig calls; docs/LEGEND_OF_STEVIE.md rule 2.
```

```
PROBLEM: X (run), Y (shield and paraglider) and the stylus did nothing in the Stevie3D ROM.
CONTEXT: stevie3d input; ds/arm7 custom ARM7; DeSmuME harness.
CAUSE: libnds's key word for this ROM carries only the ten low buttons. The custom ARM7 publishes X, Y and the pen in
    the shared mailbox (shared/mailbox.h) and never writes libnds's word, so keysHeld() was clear for all three.
FIX: In step(), read MAILBOX->keyxy too and fold those bits into keysHeld()/keysDown(), and take the pen position from
    mb->px/mb->py. Ignore the 0xFFFF fill the ARM7 writes before its first poll (check mb->frame7).
VERIFY: The panel showed SHIELD UP and stalled stamina only after the change; before it, holding Y moved nothing.
```

```
PROBLEM: The archer fired but Ash never lost health.
CONTEXT: stevie3d fight, ranged enemy.
CAUSE: The arrow started 1.15 m above the archer's feet and dropped 3 m/s while the hit test allowed only 1 m of
    height error, so a shot at a target 10 m away flew low or high.
FIX: Give the arrow a vertical speed that carries it from the archer's hand to Ash's chest over the flight time.
VERIFY: Ash 100 -> 93 -> 86 with the arrow messages on the panel.
```

```
PROBLEM: A second enemy type would not block, and the panel still showed one enemy.
CONTEXT: stevie3d fight, the armoured brute.
CAUSE: The block test read a global enemy instead of the one that was hit, and the panel printed enemy 0 twice.
FIX: Test the enemy passed to hit_foe(), add a per-kind blocks flag and a guard meter, and print one row and one bar
    per enemy.
VERIFY: Guard 171/180 GUARD, break at 162/180 OPEN, 0/180 DEAD; shots/stevie3d_brute*.png.
```

```
PROBLEM: A broken sword left Ash with no attack.
CONTEXT: stevie3d fight, sword wear.
CAUSE: Wear counted down with no path back.
FIX: At 0 the sword breaks, the panel says SWORD BROKEN - GO TO THE CHEST, a new sword is taken within 3 m of the chest,
    and going down also restores it with health.
VERIFY: SWORD 30/30 -> 0/30 with the message; 30/30 again after a death (shots/stevie3d_sword_broken.png).
```

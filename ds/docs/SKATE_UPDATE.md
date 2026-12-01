# Tony Soprano Pro Skater - gaps, mall, skaters, ending

What the DS skate engine gained (ds/engine/skate3d/source/skate3d.c, wrestler.c, icw.h):

- Extras layer: floors/blocks (XBox), wedges and escalators (XWedge), gaps with a pit (XGap). Built per level in `xtras_setup()`; `surf()` and `solid_at()` read them.
- Jumpable gaps in the four neighbourhoods plus a vert-ramp gap; clearing one gives a bonus, falling short bails and respawns.
- Level 5, The Mall: two storeys, an escalator, a ramp over a water fountain with live spray, shop fronts. Defined as `NR.SKATE_MALL` in kit/nrkit.js and appended in tools/build_soprano.js (N64 keeps four levels).
- Bada Bing: bikini dancers at the door and three girls who walk in and out of it; touching one bails ("WATCH THE LADIES!").
- Letters lowered to reachable heights; manuals and nose manuals are easier.
- Skater menu: Tony, Junior, Paulie, Chris, Vito (Look presets in `set_sk_look`).
- Ending: when levels 1-4 each had all seven letters and all gabagool at the end of a run, `ending()` plays once: street, car, slow-motion bullet through the juice carton, shoulder hit, black-and-white flashback (sandwich, ducks, Bada Bing), 3 s black, THE END, back to the menu.
- Black and white: `g_bw` (see knowledge entry ds-greyscale-flashback).

Tested only in the DeSmuME emulator (screenshots of the mall, the fountain jump, Bada Bing walkers and bail, the skater menu and the ending). Not tested on hardware; audio was not listened to.

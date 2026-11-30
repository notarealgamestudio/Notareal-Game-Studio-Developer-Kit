# ICW (DS) body physics, intro and skate fixes

Notareal Game Studio. Written for the kit's internal AI.

## What was tested and what wasn't
- Tested in DeSmuME: the intro plays end to end and the camera shows the action; a match runs and fighters fall and lie flat; the skate level dumpster no longer sticks.
- Not tested: audio by ear (the punk pattern and the quieter skate effects are compiled in but nobody has listened); real hardware (RG DS Plus). The exact "audio problems" in ICW are unconfirmed.

## 1. Stuck in the dumpster (house.c)
Cause: collision zeroed speed or bailed in place. Fix: slide along the face, turn away on a head-on hit, push out from the dumpster centre, and surf() returns the dumpster top (1.2) so the skater lands on it.

## 2. Skate music and effects (theme.c, icw.h, house.c)
- Added bgm pattern 5 (punk, 172 BPM). skate_run saves bgm_now(), starts it and restores the old song on exit.
- Added SFX_TRICK, SFX_LAND, SFX_BAIL at low volume so effects stay under the music.

## 3. Body physics (motion.c/h)
Per-joint spring-dampers toward the target pose. Falls integrate body angle with gravity-like acceleration, bounce up to 3 times, kick the limbs, snap the head and skid the root. Hits shove the root, twist and buckle the knees, then shake the camera. Idle bodies breathe.

## 4. Intro (intro.c)
Replaced the scripted fall-through with an action sequence: running clothesline flip, groggy rise, collar tie-up, whip, rope rebound, flying dropkick that launches Python through the ceiling, swap to the bottom screen as he crashes down, Steve's dive cover and a 1-2-3 count. Big hits hold three frames each for slow motion, with dust and plaster particles. launch() sets a ballistic arc whose spin lands the body flat; fly_step() integrates it.
Lessons: keep the camera above the apron or the ring skirt fills the screen; never let two bodies overlap in x/z at the same time.

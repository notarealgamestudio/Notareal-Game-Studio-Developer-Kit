# Notareal Wrestling 64: how to improve it, from the ROMs

Sources: WM2000, No Mercy, Attitude, War Zone, WCW vs nWo World Tour (title only), WCW/nWo Revenge, WCW Nitro, WCW Mayhem (main menu only), WCW Backstage Assault (screen stayed black in the emulator; not studied). Frames: `wrestling_refs/`. "Seen" = in a frame. "Known" = general knowledge, unverified here.

## 1. Rendering (largest visible gap)
1. **Depth buffer.** Painter's sort per part gives wrong overlaps (jagged seams on thighs, shirt vs pecs). Every real game uses a z-buffer. Add a 320x240 u16 depth plane (150 KB) to `fill_poly*`; delete the part-order hacks (`tq_after`).
2. **Body mesh.** Real models are single skinned meshes with a smooth torso, deltoids, hips, knees. Replace prism limbs with lofted rings (8-10 rings per limb, shared ring between segments) so joints are continuous; add hands with fingers as 2-3 boxes, shaped boots, kneepads (seen on Attitude/WM2000/War Zone), wrist tape (seen).
3. **Head.** Face wrap is 14 quads; add ears, nose, brow as real geometry on the skull mesh; hair as several shaped caps (mohawk, bun, long, afro) not one band.
4. **Shadows.** Blob shadow now exists; add a darker contact core and make it follow the fighter's lowest point when on the ropes.
5. **Camera.** WM2000: high, whole ring, fighters 15-20% of screen. Attitude/War Zone: lower and closer, swings around grapples (seen). Offer both as camera options, auto-zoom when fighters are close, cut to a replay-style angle on finishers.
6. **Arena set.** Seen: staircase/ramp, curtain and truss stage (Attitude), barricade and fans with signs (WM2000), flag bunting around the apron (Nitro), tron. Add entrance ramp use, ring skirt by arena, turnbuckle pad colours, ring posts with steps, announcer table, referee model.

## 2. HUD and menus
- Top-of-screen HUD option (Attitude/War Zone): name plates, timer in the middle, green health bar, **segmented special meter under it**, **STUN bar** beside the name (seen in War Zone). Keep our bottom bar as the WM2000 option.
- Ring-out count under each name when outside the ring (Nitro shows 20, seen); on-screen result text for DQ / count-out (seen).
- Match setup like No Mercy: tabs MATCH / PLAYER / ARENA / RULES / BELT, arena list with preview image, rules page (time limit, pin, TKO, interference, ring-out count, submission, rope break, bloodshed) (seen on WM2000/No Mercy).
- Select screen done (portrait grid + turning model). Add a **second page**, wrestler stats (height, weight, type), and a Random button.
- Create-a-wrestler like Revenge's **costume change** (seen): costume number, mask number, two rows of colour strips, turning model preview, name-entry grid with Before/After. Our create screen has no preview and no colour strips.
- Pak/save prompt at boot (Revenge, World Tour, Mayhem all show a Controller Pak message).
- Mayhem main menu (seen): QUICK START, MAIN EVENT, PAY-PER-VIEW PASSWORD, CREATE WRESTLER, GLOBAL OPTIONS in a blue swoosh frame with button hints at the bottom. Quick Start is a good first menu entry for us.

## 3. Gameplay (known, to match)
- Grapple system: tap = weak grapple, hold = strong; move set depends on position (front/back/running/corner/top rope/ground); reversals with a timing window; spirit meter that fills with offence and taunts and lights specials/finishers; pin with kick-out meter; submissions with a struggle; rope breaks; bleeding; interference; weapons; ladder/cage/TLC/ironman/royal rumble.
- Outside the ring: Nitro (seen) lets fighters brawl at the barricade; add whip into barricade, steps, announce table, count-out.
- Entrance sequences (WM2000 stage stairs suggest them): walk down the ramp, pose, ropes.
- Stun state (War Zone, seen): fighter staggers after heavy hits, vulnerable to grapple.
- AI: difficulty tiers, reversals by skill.

## 4. Priority order
1. Depth buffer + lofted body (looks).
2. Match setup tabs + rules page + Quick Start.
3. Costume/creator screen with preview and colour strips.
4. Top HUD option with special + stun meters.
5. Outside-ring brawling and count-out.
6. Grapple/reversal/spirit parity, entrances, more arenas.

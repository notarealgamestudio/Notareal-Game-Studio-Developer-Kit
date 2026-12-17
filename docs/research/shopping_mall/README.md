# Real shopping mall layout research (WP-7.146)

Sources read before changing the DS mall level:

- Emporium Melbourne food court, ArchitectureAU: <http://architectureau.com/articles/emporium-melbourne>
  - Eateries sit at the edge of the dining area with seating in the middle, so the middle stays open and the
    stalls are easy to find.
- Robina Town Centre food court precinct and seating zones, Design Clarity:
  <https://designclarity.net/projects/rdm-qic-robina-town-centre-gold-coast/food-court-precinct-and-seating-zones>
  - Food operators line the perimeter walls; the central floor is left open for shared tables.
  - Seating is grouped in zones (long tables, benches, softer clusters) instead of one repeated row.
  - Escalators connect the multi-level retail walkways and keep the levels visible to each other.
  - Upper galleries/balconies are glazed or open, so people can look down onto the floor below.
- CR Land Wuxi MixC mall, Ippolito Fleitz Group: <https://ifgroup.org/en/project/cr-land-wuxi-mixc-mall>
  - A skylit atrium over the main concourse gives the space height and light.
  - Balconies carry seating and planting; escalators are placed where they draw the eye to the next floor.
- Mitsui Shopping Park Lalaport Sakai, Tanseisha:
  <https://www.tanseisha.co.jp/en/works/detail/mitsui-shopping-park-lalaport-sakai>
  - Linear concourse with inward-facing storefronts on both sides; anchors at the ends pull people through the
    whole length.

## Layout rules used in `geo_mall()` and `xtras_setup()` case 4

1. **Linear concourse with stores on both sides.** Long central walkway (x +-14.6 m, z -19..25.8 m), eight
   inward-facing glass storefront bays per side on both floors, with signs `BOOKS` and `CAFE` on the left and
   `TOYS` and `PIZZA` on the right.
2. **Two floors with open-to-below balconies.** Upper decks at y 3.2 m along x +-8.6..14.6 m with railings and
   shop fronts behind them; the middle strip is open to the skylights so the floors read as one tall space.
3. **Paired escalators.** One up and one down on each side (x 9.1..11.3 and 11.7..13.9, z 12.5..20.5) joining
   the concourse to each balcony.
4. **Food court as the far anchor.** A `FOOD COURT` portal beam at z -19 opens into a wider hall (x +-25.5 m,
   z -31.8..-19 m). Six counter stalls line the back wall (coloured front counters, cream lip, menu board and
   sign), with four shared tables with long benches in the open middle and planters along the concourse.
5. **Entrance behind the spawn.** Doors and a `THE MALL` sign on the z 25.8 m wall, so the player starts at the
   entrance looking down the full length toward the food court.
6. **Playable version of the balcony rule.** Rolling or jumping from the upper deck down to the lower floor
   scores its own `BALCONY GAP` (+1500) gap trick; dropping on the same upper deck does not.
7. **Life in the mall.** The Bada Bing dancers' looks (`walker_look[]`) are reused as four shoppers walking the
   ground storefronts, the upper balcony and the food court, plus three patrolling guards.

## Sources not used as exact plans

The real malls are larger than a 76 x 68 m DS arena. The level keeps their organizing ideas (linear concourse,
inward storefronts, open balcony atrium, skylights, paired escalators, perimeter food stalls with central
seating) and compresses the dimensions to fit the DS draw budget and the 1.75x minimap.

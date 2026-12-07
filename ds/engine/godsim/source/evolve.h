/* evolve.h - the bridge from a cleared Stage I cell to the creature that starts Stage II.
 *
 * The cell you built has a name, one of eight colours and the parts you grew. Its shape decides the body
 * plan of the creature you walk out as: predators and armour (jaw, toxin, electric organ, shell, spikes)
 * become a brute, sensors without a weapon become a bird, and everything else stays the swimmer's
 * quadruped. The name and palette colour are carried unchanged.
 *
 * Portable C, host-tested beside cell.c (ds/tests/test_evolve_c.c) and compared with kit/nrspore.js
 * NRSpore.fromCell by ds/tests/test_evolution_handoff.js, so the editor preview and the DS agree.
 */
#pragma once
#include "cell.h"
#include "spore.h"

void evolve_from_cell(const CellBuild *b, SporeLook *out);

// Host checks for the Crypt Keys waveforms (engine/sigil/source/keys.h) against the kit mirror (kit/nrsigil.js S.keys()).
// Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/sigil/source ds/tests/test_keys_c.c -o /tmp/t_keys_c
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "keys.h"
static uint32_t fnv(const int8_t *a, int n) { uint32_t c = 2166136261u; for (int i = 0; i < n; i++) { c ^= (uint8_t)a[i]; c *= 16777619u; } return c; }
int main(void)
{
    static int8_t kw[20][128];
    sy_init(); keys_build(kw);
    int fail = 0;
    for (int v = 0; v < 20; v++) { int pk = 0; for (int i = 0; i < 128; i++) { if (kw[v][i] > pk) pk = kw[v][i]; if (-kw[v][i] > pk) pk = -kw[v][i]; } if (pk < 80) { printf("FAIL voice %d peak %d\n", v, pk); fail++; } printf("V%d %u\n", v, (unsigned)fnv(kw[v], 128)); }
    if (memcmp(kw[0], kw[1], 128) == 0) { printf("FAIL voices 0 and 1 identical\n"); fail++; }
    printf("test_keys_c: %d voices, %d failed\n", 20, fail);
    return fail ? 1 : 0;
}

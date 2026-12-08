/* host harness for engine/common/nrlogic.h: reads commands on stdin, prints effects. Used by logic_c_diff.js */
#include <stdio.h>
#include <string.h>
#include "../engine/common/nrlogic.h"
static void fx(int k, int a, int b, int c) { printf("fx %d %d %d %d\n", k, a, b, c); }
static lg_u8 buf[8192];
int main(void)
{   char cmd[16];
    while (scanf("%15s", cmd) == 1)
    {   if (!strcmp(cmd, "L")) { char hex[16400]; scanf("%16399s", hex); int n = strlen(hex) / 2; for (int i = 0; i < n; i++) { unsigned v; sscanf(hex + i * 2, "%2x", &v); buf[i] = v; } printf("init %d\n", lg_init(buf, fx)); }
        else if (!strcmp(cmd, "F")) { int t, a, b; scanf("%d %d %d", &t, &a, &b); lg_fire(t, a, b, 0, 0); puts("."); }
        else if (!strcmp(cmd, "T")) { lg_tick(); puts("."); }
        else if (!strcmp(cmd, "Q")) { printf("S"); for (int i = 0; i < 32; i++) printf(" %d", lg_var(i)); for (int i = 0; i < 32; i++) printf(" %d", lg_switch(i)); for (int i = 0; i < 32; i++) printf(" %d", lg_item(i)); printf(" %d\n", lg_get_score()); }
    }
    return 0;
}

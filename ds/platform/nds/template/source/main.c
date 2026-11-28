/* Notareal Game Studio - starter game for a new Nintendo DS project.
 * Deliberately plain libnds: it proves the toolchain, the ROM packaging and the
 * emulator harness work before any engine code is added. The AI edits this file
 * (and adds files next to it) through the developer tools.
 */
#include <nds.h>
#include <stdio.h>

int main(int argc, char* argv[]) {
    consoleDemoInit();
    iprintf("\x1b[2J");
    iprintf("\n\n");
    iprintf("   NOTAREAL GAME STUDIO\n");
    iprintf("   --------------------\n\n");
    iprintf("   __TITLE__\n\n");
    iprintf("   Built with devkitARM + libnds\n");
    iprintf("   Nintendo DS\n\n\n");
    iprintf("   START  quit\n");
    iprintf("   A      count\n\n");

    int presses = 0;
    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        int down = keysDown();
        if (down & KEY_START) break;
        if (down & KEY_A) {
            presses++;
            iprintf("\x1b[22;0H   A pressed %d time(s)   ", presses);
        }
        if (down & KEY_TOUCH) {
            touchPosition t;
            touchRead(&t);
            iprintf("\x1b[23;0H   touch %d,%d            ", t.px, t.py);
        }
    }
    return 0;
}

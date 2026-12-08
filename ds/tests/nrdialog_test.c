/* host test for engine/common/nrdialog.h: nrdialog_test blob.bin entry flags c0 c1 ... prints the transcript like NRDialog.transcript */
#include <stdio.h>
#include <stdlib.h>
#include "../engine/common/nrdialog.h"
int main(int argc, char **argv)
{
    static unsigned char buf[8192]; FILE *f = fopen(argv[1], "rb"); if (!f) return 2; size_t n = fread(buf, 1, sizeof buf, f); fclose(f); (void)n;
    Dlg d; if (!dlg_start(&d, buf, atoi(argv[2]), (unsigned)atoi(argv[3]))) return 3; int k = 4, guard = 0;
    while (!dlg_done(&d) && guard++ < 500) {
        if (dlg_action(&d) != DLG_NONE) printf("! do %d\n", dlg_action(&d)); const char *w = dlg_who(&d); printf("%s%s%s\n", w, *w ? ": " : "", dlg_text(&d)); int c = dlg_nchoices(&d);
        if (c) { int pick = k < argc ? atoi(argv[k++]) : 0; if (pick >= c) pick = c - 1; printf("> %s\n", dlg_choice(&d, pick)); dlg_choose(&d, pick); } else dlg_advance(&d);
    }
    return 0;
}

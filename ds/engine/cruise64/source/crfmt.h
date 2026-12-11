/* CRFMT - the game's own text formatter, so no snprintf from newlib goes into the game code.
 *
 * Why: libdragon's printf is the toolchain's newlib one, and its argument fetch uses LWU. The stock ParaLLEl N64
 * core on the RG DS Plus (ARM64 recompiler) dies with SIGILL on LWU. The title and the menu format their lines
 * before anything is drawn, so the game died at boot. Bmac Goes to War hit the same crash and fixed it the same
 * way (bm_fmt in engine/bmac64/source/bmac.c).
 *
 * Supports what this game uses: %s %c %d %u %x %X %f %%, with the "-" and "0" flags, a width and a .precision.
 * Include this before the headers that format text (render.h, race.h) so their calls are redirected too. */
#ifndef CRFMT_H
#define CRFMT_H
#include <stdarg.h>
#include <string.h>

static int cr_fmt(char *out, unsigned cap, const char *f, ...)
{
    char buf[256]; int n = 0; va_list ap; va_start(ap, f);
    for (; *f; f++)
    {
        if (*f != '%') { if (n < 255) buf[n++] = *f; continue; }
        f++; int left = 0, zero = 0, width = 0, prec = -1;
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { zero = 1; f++; }
        while (*f >= '0' && *f <= '9') { width = width * 10 + (*f - '0'); f++; }
        if (*f == '.') { f++; prec = 0; while (*f >= '0' && *f <= '9') { prec = prec * 10 + (*f - '0'); f++; } }
        char c = *f, num[80], one = 0; int len = 0; const char *s = 0;
        if (c == 's') { s = va_arg(ap, const char *); if (!s) s = ""; len = (int)strlen(s); if (prec >= 0 && len > prec) len = prec; }
        else if (c == 'c') { one = (char)va_arg(ap, int); s = &one; len = 1; }
        else if (c == 'd' || c == 'u' || c == 'x' || c == 'X')
        {
            unsigned u; int neg = 0;
            if (c == 'd') { int v = va_arg(ap, int); if (v < 0) { neg = 1; u = 0u - (unsigned)v; } else u = (unsigned)v; }
            else u = va_arg(ap, unsigned);
            {   const char *d = c == 'X' ? "0123456789ABCDEF" : "0123456789abcdef"; char rb[32]; int k = 0;
                unsigned base = (c == 'x' || c == 'X') ? 16u : 10u;
                if (!u) rb[k++] = '0';
                while (u) { rb[k++] = d[u % base]; u /= base; }
                while (k) num[len++] = rb[--k];
                if (neg && len < 79) { for (k = len; k > 0; k--) num[k] = num[k - 1]; num[0] = '-'; len++; }
                s = num; }
        }
        else if (c == 'f')
        {
            double v = va_arg(ap, double); int neg = 0;
            if (prec < 0) prec = 6;
            if (v < 0) { neg = 1; v = -v; }
            double scale = 1; for (int i = 0; i < prec; i++) scale *= 10;
            unsigned long long ip = (unsigned long long)v, fp = (unsigned long long)((v - (double)ip) * scale + 0.5);
            if (fp >= (unsigned long long)scale) { fp = 0; ip++; }
            {   char rb[32]; int r = 0;
                if (!ip) rb[r++] = '0';
                while (ip) { rb[r++] = (char)('0' + (int)(ip % 10)); ip /= 10; }
                if (neg && len < 79) num[len++] = '-';
                while (r) num[len++] = rb[--r]; }
            if (prec > 0 && len + prec < 79) { num[len++] = '.'; for (int i = prec - 1; i >= 0; i--) { num[len + i] = (char)('0' + (int)(fp % 10)); fp /= 10; } len += prec; }
            s = num;
        }
        else { one = c ? c : '%'; s = &one; len = 1; }
        {   int pad = width > len ? width - len : 0, i;
            if (!left) for (i = 0; i < pad; i++) if (n < 255) buf[n++] = zero ? '0' : ' ';
            for (i = 0; i < len; i++) if (n < 255) buf[n++] = s[i];
            if (left) for (i = 0; i < pad; i++) if (n < 255) buf[n++] = ' '; }
        if (!*f) break;
    }
    va_end(ap);
    {   int k = cap ? (n < (int)cap - 1 ? n : (int)cap - 1) : 0;
        if (cap) { if (k > 0) memcpy(out, buf, (size_t)k); out[k] = 0; }
        return k; }
}
#define snprintf cr_fmt
#endif

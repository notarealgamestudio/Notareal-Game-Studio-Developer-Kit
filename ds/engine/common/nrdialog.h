/* nrdialog.h - plays a branching dialogue compiled by kit/nrdialog.js (WP-5.2). Header only, no libnds.
 *
 *   Dlg d; dlg_start(&d, NR_DIALOG, DLG_START, flags);   // flags: 32 story flags you keep in your save
 *   while (!dlg_done(&d)) {
 *       show(dlg_who(&d), dlg_text(&d));                  // speech box
 *       int n = dlg_nchoices(&d);                         // 0 = a plain line: call dlg_advance(&d) on A
 *       for (i < n) show(dlg_choice(&d, i));              // only the choices whose [if flag] is set are counted
 *       n ? dlg_choose(&d, picked) : dlg_advance(&d);
 *   }
 *   flags = d.flags;                                      // keep what the talk set
 */
#ifndef NRDIALOG_H
#define NRDIALOG_H
#define DLG_NONE 255
#define DLG_HEAD 12
#define DLG_NODE 28
typedef struct { const unsigned char *b; int cur; unsigned flags; } Dlg;
static inline int dlg_u16(const unsigned char *p) { return p[0] | p[1] << 8; }
static inline const unsigned char *dlg_node(const Dlg *d) { return d->b + DLG_HEAD + d->cur * DLG_NODE; }
static inline const char *dlg_str(const Dlg *d, int off) { return (const char *)d->b + dlg_u16(d->b + 8) + off; }
static inline void dlg_enter(Dlg *d, int n) { d->cur = n; if (n != DLG_NONE) { const unsigned char *o = dlg_node(d); if (o[2] != DLG_NONE) d->flags |= 1u << o[2]; } }
static inline int dlg_start(Dlg *d, const unsigned char *blob, int entry, unsigned flags)
{ d->b = blob; d->flags = flags; d->cur = DLG_NONE; if (blob[0] != 'N' || blob[1] != 'R' || blob[2] != 'D' || blob[3] != 'G' || blob[4] != 1) return 0; dlg_enter(d, entry); return 1; }
static inline int dlg_done(const Dlg *d) { return d->cur == DLG_NONE; }
static inline const char *dlg_text(const Dlg *d) { return dlg_str(d, dlg_u16(dlg_node(d) + 6)); }
static inline const char *dlg_who(const Dlg *d) { return dlg_str(d, dlg_u16(dlg_node(d) + 8)); }
static inline int dlg_action(const Dlg *d) { return dlg_node(d)[3]; }   /* a [do name] on this node: DLGA_NAME, or 255 for none */
static inline int dlg_slot(const Dlg *d, int i)   /* the i-th choice that is allowed to show, as a byte offset into the node (or -1) */
{ const unsigned char *o = dlg_node(d); if (o[0] != 1) return -1; int seen = 0; for (int c = 0; c < o[4]; c++) { const unsigned char *q = o + 10 + c * 6; if (q[3] == DLG_NONE || ((d->flags >> q[3]) & 1)) { if (seen++ == i) return 10 + c * 6; } } return -1; }
static inline int dlg_nchoices(const Dlg *d) { int n = 0; while (dlg_slot(d, n) >= 0) n++; return n; }
static inline const char *dlg_choice(const Dlg *d, int i) { int s = dlg_slot(d, i); return s < 0 ? "" : dlg_str(d, dlg_u16(dlg_node(d) + s)); }
static inline void dlg_advance(Dlg *d) { const unsigned char *o = dlg_node(d); if (o[0] == 0) dlg_enter(d, o[1]); }
static inline void dlg_choose(Dlg *d, int i) { int s = dlg_slot(d, i); if (s < 0) { d->cur = DLG_NONE; return; } dlg_enter(d, dlg_node(d)[s + 2]); }
#endif

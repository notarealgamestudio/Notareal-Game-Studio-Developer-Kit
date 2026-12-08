# ADR 0004: Platform profiles

Status: proposed (WP-1.6)

**Context.** Console limits (screen, palette, sprite and texture sizes, polygon budget, audio, memory, save type) are spread through `nrlimits.js`, `nrfit.js`, `nrverify.js` and the mini-engine exporter (`nrmini.js` `M.CON`).

**Decision.** `ds/kit/platforms/<console>.json` for DS, N64, PSX, SNES, GB, GBC, GBA and NES hold those numbers once, including known hard limits learned the hard way (for example: GB VRAM writes only in vblank, NES attribute table is one byte per 32x32 px with 4 palettes, N64 ROMs must run on stock ParaLLEl). `nrlimits.js` re-exports from them; `nrfit.js`, `nrverify.js` and the exporters read them.

**Consequences.** One place to fix a limit. No behaviour change on day one: the profile values start equal to today's constants, and a test compares them.

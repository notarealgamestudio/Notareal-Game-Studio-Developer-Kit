# Do-not-touch list (WP-0.3)

Files, formats and names that must not be renamed, removed or have their format changed without the owner's approval. Growing new layers around them is fine; breaking them is not.

## Formats
- **`NRGDATA1` block.** The data block every engine ROM carries and the studio patches (`ds/kit/nrbuild.js`, per-engine writers such as `nrcruise64.js`, `nrmini.js` for the `NRMNDATA` mini blob, `nrsnes.js`). Add new sections; never reorder, resize or reinterpret existing ones, and keep the checksum rule. Old ROMs and saved projects must keep working.
- **Mini-engine data blob** (`NRMNDATA`, extra header pointer at NRD offset 48, fields +0..+26). Change by appending fields only. Engines in `mini/` read it by fixed offsets.
- **Project JSON written by the editor** (version = studio version). New schema work (WP-1.1) wraps and migrates it; it never drops fields the editor saves today.
- **ROM header and logo rules.** N64 ROMs use `ipl3_notareal.z64`; titles in headers are the owner's. N64 ROMs must keep running on stock ParaLLEl (RG DS Plus). PlayStation output is a `.bin` + `.cue` pair, never a bare PS-EXE.

## Files
- `ds/editor/build_editor.py`: the module list. Every browser-safe `ds/kit/` module must be listed (guarded by `ds/tests/test_kit.js`); Node-only modules stay out (`nremu.js`, `nrscan.js`, `nrselflearn.js`, `nrworkspace.js`).
- `ds/engine/w3soft/source/soft.h` and the software renderer it feeds: shared by wrestling64 and cruise64. A change here moves both games.
- `ds/dist/notareal_studio.html` and `ds/launcher/studio.html` are generated: rebuild with `build_editor.py`, never hand-edit (`ds/tests/test_build_stamp.js` checks the hash).
- `AGENTS.md`, `docs/COORDINATION.md`, `docs/plan/tasks.json` (shared work claims).
- `ds/kit/nrknowledge.js`: Joy's fix library. Entries are appended, never deleted.

## Names (never rename or retitle)
Tony Soprano Pro Skater - Glorified Crew, Get Away Drivers, Squared Circle Icons, ICW, Moonlight Holler (Super Moonlight Holler), Convenience Store 64, Bmac Goes to War, Richmond 64, Cosmos Keeper, Somari Maker, Lakewood Run, Memphis Sigil / Hollow Chorus, NOTAREAL Game Studio, NOTAREAL HOOPS, and every character name the owner gave. If unsure, ask.

## Areas owned by another agent
- Wrestling 64 renderer and Bmac engine work have recently been done by Freebuff; fetch and read `docs/SESSION_LOG.md` before editing them and say in the session report what you changed.

## Not in this repo
- The ICW game itself (notes for Joy are fine). No known-character look-alikes. No control hints on play screens.

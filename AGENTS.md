# Working rules for this repository

These rules come from the owner and stay in force for every session.

## North star: no-code is the completion test

**The test for every feature is: could someone who does not know code use what is on screen to turn this game into a different game?**

- Every game element a user might reasonably want to change needs an on-screen control, a live preview, and persistence in the project: characters, sprites, looks, animation, levels, objects, rules, numbers, scoring, music, data, win conditions and presentation.
- A feature is not finished if changing it still requires editing a `.js`, `.json`, `.c`, `.h` or config file. Exposing a hard-coded value is part of shipping the feature, not an extra.
- The editor must carry the whole tool set: drag/drop object palettes, create-a-character and sprite editors, rule/preset editors, asset pickers, and undo/redo. Research Lab findings should become usable presets where the engine can consume them.
- Judge new work against this: does it let a non-coder make a substantially different game from this one? If not, it is an internal improvement, not progress toward completion.

## Keep going on customisation

- The goal of the studio is that **every game is completely customisable and editable in the program**: users should have
  as many tools as possible to change every element of a game (worlds, levels, characters, sprites, rules, numbers, music,
  data), and the Research Lab data should be usable in game-type-appropriate presets (see `ds/kit/nrrecipes.js`).
- Treat that as an always-on workstream: keep adding and improving customisation tools, presets and content for each engine,
  engine by engine, without waiting to be asked for each piece.
- If the owner does not answer straight away, wait a few seconds and then carry on working. Only stop for something major that
  genuinely needs their decision: publishing/deploying, deleting things, credentials or payments, installing a large
  toolchain, or a change that alters their stated intent.

## Repository practice

- Work inside this repository only; do not touch sibling worktrees or shared Git configuration.
- **Finish every task the owner asks for.** When the work is done and its checks pass, commit it and push it to
  `main` in the same turn, without waiting to be asked for a commit or a push. The owner asking for a change *is* the
  authorisation to land it — stopping for a separate "commit" or "push" is leaving the task unfinished. Report checks
  that were run and, just as plainly, anything that was not verified.
- Still stop before destructive or hard-to-undo actions the owner has not asked for: deleting files or data,
  deploying/publishing a site, credentials or payments, force-pushes, or discarding someone else's uncommitted work.
- Console engines are C and their ROMs are prebuilt. A DS ROM **can** be rebuilt here: install BlocksDS without root as
  `docs/EMULATORS.md` ("Toolchains for rebuilding console ROMs") describes, then `make` in the engine folder. But no DS
  emulator runs here (the core needs `libGL.so.1`), so a rebuilt `.nds` is unplayed: `NRVerify.rom` only checks the file,
  never the game. Say plainly that the ROM was built but not run.
- N64 and SNES **can** be rebuilt here: install libdragon and PVSnesLib as `docs/EMULATORS.md` ("Toolchains for rebuilding
  console ROMs") and `snes/README.md` describe, then build and boot the ROM in the harness. A rebuild that was never
  booted is not verified; say which emulator showed what.
- **The owner tests every build on an Anbernic RG DS Plus** (RK3568, Linux, RetroArch and DraStic). Write on-screen
  hints for that device: which `roms/` folder (`roms/NDS`, `roms/N64`, `roms/SFC`, `roms/PSX`, `roms/GB`, `roms/GBA`) and
  which core opens it. PlayStation builds are a `.bin` + `.cue` pair opened by the `.cue`; never ship or point at a bare
  PS-EXE, and never tell the owner to install a program the handheld does not have (DuckStation, ePSXe, a Windows `.exe`).
- **Every game opens on the NOTAREAL logo.** Show the studio's NOTAREAL logo at the start of every game, then go to
  the title or straight into play. Keep the logo short (about one to two seconds) and let A, START or touch skip it. A
  long logo or cut-scene reads as a crash on the handheld, so put any other intro after the title, let A or START skip
  it, and never block the pad while it runs. Check it the same way every time: boot the ROM in the harness with no
  keys; an early frame shot shows the NOTAREAL logo, and the frame 120 shot is the title or the game.
  (Owner rule, 2026-12-23. This replaces the 2026-12-11 rule that allowed no boot film.)
- Keep the editor bundle complete: every browser-safe module in `ds/kit/` must be listed in `ds/editor/build_editor.py`
  (`ds/tests/test_kit.js` guards this). Node-only modules stay out: `nremu.js`, `nrscan.js`, `nrselflearn.js`,
  `nrworkspace.js`.

## Shared master plan (Claude, Freebuff and Joy)

- The owner's product specification is `docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md` (original `.docx` beside it).
- The plan built from it is `docs/MASTER_PLAN.md`; live status is `docs/plan/tasks.json`, shown in `docs/TASKBOARD.md`.
- **Follow `docs/COORDINATION.md` every session**: fetch/merge, read the top of `docs/SESSION_LOG.md`, claim a work
  package in `tasks.json` (and push the claim) before working, and write a session report before stopping, because the
  owner switches between Claude and Freebuff when usage runs out.

# Joy: what she needs to do everything Claude and Freebuff did (plan, 2026-12-07)

Owner's words (2026-12-07): make sure Joy has all the tools, reason and logic to be a fully functional AI assistant and do
everything that has been done by Claude and Freebuff to make these games, and become the ultimate game creation tool.
Earlier (memory): the offline AI bundled inside the kit is the crux of the Dev Kit; model and engine inside the zip, no separate
download; access to all scanner data; internal emulators to test ROMs; every ROM's source available; every problem documented;
the AI builds engines itself instead of Claude hand-building them; research online (Joy has opt-in web research).

## What Joy has today (from `kit/nrcapabilities.js` `C.JOY`, `kit/nrtools.js`, `kit/nrdevtools.js`, `kit/nrfixes.js`)
| Kind of work | Tools | Needs |
|---|---|---|
| Read/change the open game | project_summary/get/set/add/remove, set_design, set_race, set_arcade, caps_set, kit_set_text, kit_set_sprite | - |
| Plan a game, write words | make_game | local model |
| Answer a console problem | fix_list, fix_about, game_knowledge, caps_brief (+ fix_record to add) | - |
| Web research | web_status, web_search, web_read, research_save/list/delete | desktop + web switch |
| Project folders | project_create, file_list/read/write/patch, workspace_backup | desktop |
| Rebuild an engine | engine_build (BlocksDS / libdragon / PVSnesLib / PSn00bSDK), build_project, **rom_freshness (new)** | desktop + toolchain |
| Check a ROM's bytes | rom_verify, rom_validate, rom_inspect | - |
| Studio player | emu_play/press/hold/wait/screenshot/control/test, **screen_read (new)** | desktop |
| Real emulator harness | emulator_run (scripted keys, screenshots inline), emulator_check/setup/play_file/list, gameplay_test | desktop |
| ROM source libraries | romlib_status/search/list/read | desktop + library zips |
| Learn from a ROM | learn_scan, scan_apply, scan_summary, how_to_scan, scan_search/table/set | desktop |
| Export / delete | export_rom, build_project / file_delete, workspace_restore (asks first) | - |
Guide now includes the finish-a-game work method; 126+ knowledge entries plus the three process entries added today.

## What Claude and Freebuff do that Joy still cannot (gaps, most important first)
1. **Edit engine C safely across the tree.** File tools are scoped to a project workspace; engine forks exist via dev_tools, but
   there is no "patch engine source → rebuild → copy template → re-export" single tool. Add `engine_patch` (exact-text replace inside
   `ds/engine/<id>/` with automatic backup) and `engine_ship` (build, copy to the template path the exporter reads, re-run
   `rom_freshness`).
2. **See the screen.** A text-only local model cannot read images; `screen_read` gives OCR + stats, but stylised game fonts OCR
   poorly. Add: per-engine RAM probes (read game state from symbols, like Claude used `nm` + memory reads: mode, position, score)
   exposed as `emu_state` for DS (py-desmume memory) and N64 (libretro memory) so Joy can check positions/flags, not pixels.
3. **Scripted play recipes per game.** Claude keeps button scripts (e.g. Tony Soprano: START@250/330/720, A@800; Get Away
   Drivers: START@100, A at 300/500/700/900/1100, hold A from 1500). Store them as data per game (`playtest` recipes) so Joy can
   reach a level without trial and error.
4. **Plans and owner's words as retrievable knowledge.** `game_knowledge` should read `docs/plans/*.md` and the per-game docs,
   chunked, so Joy retrieves the exact facts (distilled, not summarised) for the game she is working on.
5. **Evaluate Joy herself.** No offline eval exists. Add 50 scripted requests → expected tool sequences (from real sessions:
   "the vert ramp does not launch", "car drives through the sea", "make the title footer say X") and score the local model.
6. **Model inside the zip.** Owner wants the model and engine bundled; check the current desktop package and the ~2 GB download
   path; choose a model size that runs on his PC; document.
7. **Bigger plans than 8 steps.** The tool loop is 8 steps; a game polish task needs a task list that persists across turns (like
   Claude's task list) and resumes. Add a `joy_tasks` store in the project with status per step.
8. **Asset generation**: Claude generates textures/sprites/music with Python scripts (`gen_store_art.py`, `gen_cruise_music.py`,
   `music_inst.py`). Wrap them as tools (`art_generate`, `music_generate`) with their parameters, so Joy can make art/music offline.
9. **Git**: commit and push to the shared repo after each chunk (owner rule for Claude/Freebuff); Joy could offer a `save_version`
   tool (local git commit; pushing stays an approval-level action).

## Order
1 → 3 → 2 → 4 (each makes Joy able to finish one real fix end to end), then 7, 8, 5, 6, 9. Each lands with tests in
`tests/test_devtools.js` / `tests/test_tools.js` and a capability row so the user sees it on screen (no orphan tools).

## Personality and study journal (added 2026-12-07)
Owner's words: Joy needs to be capable of conversation, mostly about game creation, with a positive and upbeat demeanour and a
fun and slightly flirty attitude, with curiosity about learning more from ROM files, even playing through emulators in the
program to study and make notes on how to make better games.
- `kit/nrjoy.js`: persona (upbeat, curious about ROMs, honest about what was not tested); style `flirty` (default: warm teasing,
  compliments about ideas, never sexual or about anyone's body, drops it when the user is frustrated), `playful`, `business`
  (tool `joy_style`, remembered per computer) so friends sharing the studio can turn the flirting off.
- Conversation routing: `NRJoy.isChat` sends chat (greetings, thanks, opinions, "what do you think", idea requests, plain
  questions that are not jobs) to a free-text reply: the local AI with `chatPrompt` (persona + open game + study notes + matching
  knowledge + last 6 lines of the conversation), or offline replies in character. The dock shows "💬 Joy:" and keeps history.
- Study journal: `rom_study` (plays a ROM in the emulator harness with a study script: boot, START through menus, A, then wander
  and try every button; reads every screenshot with `screen_read`; writes a note), `study_notes`, `study_note_add`; stored in
  `Notareal_Data/joy_study_notes.json` (desktop) or localStorage (page); the chat prompt and the guide make Joy use them.
- Tests: `tests/test_joy_persona.js` (27), in CI. Not verified: a real local model's replies (none installed here); a real
  `rom_study` run through the desktop program (the harness path is the same as `emulator_run`).


## Status 2026-12-07 (execution)
Done: gap 1 (`engine_patch`, `engine_ship`; engine_build gained `force`), gap 3 (`play_recipes` + `kit/playrecipes.json`: Tony Soprano, Get Away Drivers, Convenience Store 64, Bmac), gap 9 (`save_version`, local commit only). Tests in tests/test_devtools.js. Not done: gap 2 emu_state RAM probes, 4 plans as knowledge, 5 eval set, 6 model in zip, 7 persistent task list, 8 asset generator tools.
Also done: gap 4 as the `plan_search` tool (sections of docs/plans/*.md, ranked by word hits).
Also done: gap 7 as the `joy_tasks` tool (persistent list, resumes from disk).
Also done: gap 2 for N64 as `emu_state` (tools/emurun.py --ram; DS not yet), gap 8 as `asset_generate` (store_art, store_music, cruise_music, skate_faces, title_logo).
Also done: gap 5, the evaluation set: `tests/joy_eval.json` (51 real requests with required tools), `kit/nrjoyeval.js`, `tools/joy_eval.js`, `tests/test_joy_eval.js` (CI). Baseline: the offline keyword router passes 9 of 51 (18%, recall 19%), which is the floor a local model must beat. A real local model was NOT scored (none installed here): record its plans as JSON and run `node tools/joy_eval.js --plans plans.json`.


## Roles (WP-4.6, 2026-12-08)
Seven roles in `kit/nrroles.js`: Director (no limits), Designer, Art, Story, Builder, Sound, QA. A role limits which tools may CHANGE the game and gives
Joy working instructions; reading is always allowed. No role set (the default) means no limits, so Joy is never hampered unless the owner picks one.
Set with `role_set` (`none` lifts it); `role_list` shows them. The role lives on the project (`P.nr.role`); `T.run` refuses a change outside the role with a plain
message saying which role to switch to, and `T.PROMPT` adds the role text for the model. Only Director and Builder may run destructive tools; QA changes nothing
and always says "not run on hardware". Tested in `tests/test_roles.js`.

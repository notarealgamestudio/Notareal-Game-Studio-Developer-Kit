# ADR 0003: Visual logic

Status: proposed (WP-2.5, WP-2.6)

**Context.** There is no trigger/condition/action system. Behaviour is per-engine presets and numbers. A non-coder cannot make a door open when a switch is touched.

**Decision.** A small closed vocabulary in `ds/kit/nrlogic.js`: triggers (enter area, touch object, button, timer, level start, enemy defeated, dialogue choice), conditions (variable compare, has item, switch on), actions (show/hide/move object, play sound, change variable, give item, start dialogue, load level, spawn, score, checkpoint), flow (sequence, branch, delay). It compiles to a compact byte list stored as a new `NRGDATA1` section (`LOGC`). Engines run it with a small C interpreter. Each engine manifest lists the actions it supports; the editor (`editor_logic.js`) blocks the rest.

**Consequences.** One logic format for every engine, added as a new section, so existing ROM data is untouched. The first interpreter goes into the vertical-slice engine (ADR 0006) and is tested by a bot before any other engine gets it.

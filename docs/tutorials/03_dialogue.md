# 3. Dialogue and choices

Open **Story**, then the dialogue panel. Write a script like this:

```
@start
JOE: Door was open? I locked that.
? Ask about it -> door
? Leave -> end
@door
JOE: Whatever. Want a turn on the console?
```

- `@name` starts a node. `SPEAKER: text` is a line (84 characters max).
- `? choice -> node` is a choice (three per node, 26 characters each). Add `[if flag]` to show it only when a flag is set, `[set flag]` to set one, `[do action]` to run a game action.
- `-> node` jumps on without a choice.

The studio shows the compile result and the byte size. Export writes `dlg_*.h`, which a DS engine includes and plays with `dlg_begin()` (see `ds/engine/common/nrdialog.h`). Moonlight Holler DS uses it at the store counter. Tests: `ds/tests/test_nrdialog.js` (JS and C agree).

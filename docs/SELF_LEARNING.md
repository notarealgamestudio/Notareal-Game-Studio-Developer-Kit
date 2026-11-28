# Self-learning mode

The studio can keep learning while you do something else: it scans ROMs on this computer, stores what it measured as
facts, and - if you allow it - asks a research endpoint for what it cannot measure. It runs until you stop it.

```bash
# offline: ROMs only, nothing leaves the computer
node ds/tools/devkit.js learn --roms ~/roms,~/more-roms --store .devkit

# online: also asks the research endpoint you configured
node ds/tools/devkit.js learn --roms ~/roms --online --research http://127.0.0.1:8080/research

# from another terminal (or the AI): stop it
node ds/tools/devkit.js learn --store .devkit --stop

# what it knows now
node ds/tools/devkit.js learn --store .devkit --status
```

## What it does with a ROM

`ds/kit/nrlab.js` already reads DS, GBA, GB/GBC, SNES, NES, N64 and PlayStation images: header, file formats, code
reachable from the entry point, which hardware each routine talks to, engine fingerprints and shipping budgets. The
learner turns each measurement into a fact:

```json
{ "topic": "budget:n64", "fact": "A shipped Nintendo 64 game: 2.0 MB total.",
  "source": "rom:world.z64", "confidence": 0.9, "mode": "offline", "at": "…" }
```

Only measurements are stored - no ROM bytes, art, text or code. The store is one JSON file (`learning.json`) with
`facts`, `scans`, `seen` (dedupe hashes) and `sessions`.

## Offline vs online

| Mode | Network | Behaviour |
| --- | --- | --- |
| `offline` (default) | **never touched** | scans ROMs; when every file is scanned it idles until stopped |
| `online` | only the endpoint you pass as `research` | scans, then asks for gaps (e.g. a console with no ROM yet) |

`nrselflearn.js` contains no fetch call and no URL. Online mode works only because the caller injects
`research(question)`; the CLI builds it from `--research <url>` with `SL.httpResearch(url)`, and the test suite injects
a stub and asserts it is **not** called in offline mode.

## Running until you stop it

`SL.run(session, { roms, stopFile })` loops until any of these is true:

- `SL.requestStop(session)` was called,
- the stop file exists (`learn --stop` writes it; the default is `<store>/.learn-stop`),
- `maxSteps` / `maxMs` were set and reached (used by tests and by `--minutes`).

Without those limits it keeps running, idling between passes when there is nothing new. Ctrl+C also ends it and the
session is recorded in `sessions`.

## What the AI gets

- `learn_scan` (tool, `workspace`): scan one ROM now and return the facts.
- `learn_status` (tool, `read`): counts, platforms, store path, last session.
- Every planning prompt retrieves the learned facts that match the request
  (`NRTools.retrieve` → "Learned from ROMs on this computer … [source]"), so the offline model plans with real
  measurements from games on disk without any network.
- Sessions are journaled in the store, so a long learning run is auditable: mode, steps, fact count and end reason.

## Limits, stated plainly

- The scanner recognises the seven console families above; anything else is recorded as `unknown` and skipped.
- Files over 64 MB are skipped (the scanner streams; the learner caps whole-file reads).
- Research quality is whatever endpoint you point it at. With no endpoint, online mode reports "no research endpoint"
  and learns nothing extra - it does not invent facts.
- Facts are measurements and research answers, not playthroughs: nothing here boots a game. Emulator coverage is a
  separate layer (`docs/EMULATORS.md`).

# ADR 0002: Engine manifest

Status: proposed (WP-1.4, WP-1.5)

**Context.** What each engine can do lives in `nrengines.js`, `nrenginekit.js`, `nrcaps.js`, `nrcapabilities.js`, `docs/ENGINE_REGISTRY.md` and the C sources. They disagree, and nothing ties a claim to a test.

**Decision.** One `manifest.json` per engine (id, version, genres, platforms, editors, asset types, supported logic actions, toolchain, limits, known limitations). Each feature carries one of four states: `tested` (a passing test or bot proves it), `limited`, `editor-only` (studio shows it, the ROM ignores it), `unsupported`. The first manifests are generated from the existing kit modules. `tools/gen_capability_matrix.js` writes `docs/CAPABILITY_MATRIX.md` from them, and `test_capabilities.js` fails a `tested` claim that has no passing test.

**Consequences.** The studio can show a capability report before a game is created and block unsupported actions with a plain explanation. Existing modules stay; manifests are generated views over them at first.

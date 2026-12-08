# ADR 0001: Project format

Status: proposed (WP-1.1)

**Context.** The editor saves one project JSON (version = studio version, example `ds/examples/lakewood_run.json`). Each engine reads data from the `NRGDATA1` block. Nothing validates or migrates a project, and a saved file from an older studio has no formal upgrade path.

**Decision.** Keep the project JSON as the single source of truth and add `ds/kit/nrproject.js` with `validate(project)` and `migrate(project)`. The file gains a `schema` number and a `meta` block (identity, target platforms, engine id and version, build metadata); every existing key stays where it is. Assets are referenced by id (WP-1.2), not path. `NRGDATA1` stays the ROM-side format and is generated from the project, never edited by hand.

**Consequences.** Old projects load through `migrate`; the editor saves the same data wrapped and checked. Tests: `ds/tests/test_project_schema.js` migrates every example and one saved project per editor tab. Existing keys are never dropped (see `docs/audit/PROTECTED.md`).

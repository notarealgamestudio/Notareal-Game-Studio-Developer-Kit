# ADR 0005: Agent coordination

Status: accepted (already in force: `docs/COORDINATION.md`)

**Context.** The owner switches between Claude and Freebuff when usage runs out, and both push to the same repository.

**Decision.** Everyone works on `main` (the owner's rule; the handoff's branches are not used, see `MASTER_PLAN.md` section 9). Each session fetches and merges first, reads the top of `docs/SESSION_LOG.md`, claims a work package in `docs/plan/tasks.json` and pushes the claim, commits small, and writes a session report in the fixed format before stopping. Reports say whether a change was data-only or a rebuilt ROM, and which emulator or device it ran on.

**Consequences.** Collisions are avoided by claims and small commits, not branches. Joy reads the same task file (WP-4.7).

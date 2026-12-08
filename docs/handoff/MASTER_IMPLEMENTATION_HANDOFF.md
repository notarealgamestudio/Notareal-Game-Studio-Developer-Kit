<!-- Text copy of Notareal_Game_Studio_Master_Implementation_Handoff.docx (the owner's handoff, added 2026-12-08). The .docx next to it is the original. -->
**NOTAREAL GAME STUDIO**

**Master Product & Technical Implementation Handoff**

*For Claude and Freebuff*

  --------------------------------------------------------------------------------------------------------------
  **Repository**                      https://github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit
  ----------------------------------- --------------------------------------------------------------------------
  **Product goal**                    An approachable, all-in-one game creation studio for beginners and
                                      advanced creators

  **Core approach**                   Multiple specialised engines + shared visual tools + AI-assisted
                                      creation/testing

  **Initial platform priority**       Nintendo DS first; preserve support for the wider retro and modern
                                      platform roadmap
  --------------------------------------------------------------------------------------------------------------

# 1. Mission and product definition

Build Notareal Game Studio as a complete game-making environment, not
merely a launcher or collection of disconnected engines. A person with
no programming experience should be able to start with an idea, create
characters and assets, build levels, define gameplay, add story and
audio, test the result, and export a playable game.

The product should combine the most useful ideas from Unity and Godot
(general-purpose editor and extensibility), GBDK and other retro SDKs
(real platform-specific development), Super Mario Maker (immediate
visual creation), and RPG Maker (accessible data-driven systems and
event authoring). Do not copy protected assets, branding, or proprietary
implementation. Learn from their workflows.

## Non-negotiable product principles

-   Beginner-first: the common path must not require users to write code
    or understand technical console details.

-   Real games, not mock-ups: editor features must be implemented by the
    runtime and survive export.

-   Preserve existing work: audit the repository before refactoring;
    retain working engines, tools, project data, and history.

-   Honest capability reporting: distinguish tested support, partial
    support, editor-only features, and unsupported features.

-   One project, multiple levels of control: Maker Mode and Advanced
    Studio edit the same underlying project.

-   Offline-first where practical: core editing, local projects, builds
    and testing should not require an account or cloud service.

-   AI is optional and permissioned: users can create games without AI;
    Joy must ask before destructive or externally consequential actions.

-   Platform-aware: retro hardware constraints must be validated early,
    not discovered after a project is complete.

# 2. Existing repository: audit before changing anything

Repository URL:
https://github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit

The prior project review identified an existing foundation that may
include multiple engine starters, platform/game combinations, shared
editors, a Joy assistant/tool registry, capability checks, ROM research
utilities, tests and packaging. Treat those as leads to verify against
the current branch, not as guaranteed current facts. Re-read the README,
inspect the actual tree, run the existing tests and build, and record
the baseline before proposing changes.

## Required first-pass audit

-   Record the default branch, current commit, working-tree state,
    supported operating systems, runtime/language versions and build
    commands.

-   Inventory all existing engines, editors, platform exporters,
    emulator integrations, AI tools, asset formats and tests.

-   For each engine, identify what is genuinely editable, what is
    hardcoded, what is implemented only in the UI, and what actually
    reaches a playable export.

-   Run every documented test and build command. Record failures without
    silently fixing or deleting tests.

-   Identify duplicate systems that should become shared modules, but do
    not extract them until their dependencies and behaviour are
    understood.

-   Create a baseline report and a risk list. Include files/modules that
    must not be removed or renamed without explicit approval.

Important: do not replace the repository with a clean-slate
architecture. Implement incrementally around the existing code. Keep the
user\'s existing project names, engine names, game concepts and intended
platform priorities intact.

# 3. Target architecture

Move gradually toward four cooperating layers. The exact directory
layout must be adapted to the repository\'s current language, framework
and conventions.

  -----------------------------------------------------------------------
  **Layer**                           **Responsibility**
  ----------------------------------- -----------------------------------
  **Studio application**              Project manager, home screen,
                                      visual editors, asset browser,
                                      inspectors, timeline, debugging
                                      panels and export workflow.

  **Shared creation/core services**   Project schema, object model, event
                                      system, asset pipeline, animation,
                                      audio, dialogue, save data,
                                      capability registry and validation.

  **Specialised engine modules**      Platformer, RPG, wrestling,
                                      fighting, racing, skateboarding,
                                      farming/life sim, sports,
                                      simulation, arcade and 3D-world
                                      engines.

  **Platform backends/exporters**     Nintendo DS, N64, PS1, GBA, SNES,
                                      NES, GB/GBC, desktop and web
                                      targets, each with explicit
                                      toolchain and runtime constraints.
  -----------------------------------------------------------------------

Joy AI should be a cross-cutting service that uses documented studio
actions and engine capabilities. It should not bypass project validation
or directly mutate arbitrary files when a safe structured operation
exists.

# 4. Universal project format and asset pipeline

Create or formalise a versioned project format that describes the game
independently of any one editor screen. Each engine may add a namespaced
extension, while shared data remains portable.

-   Project identity: project ID, title, author, schema version, engine
    ID/version, target platform(s), project settings and
    licences/attributions.

-   Content: scenes/levels, entities, components, characters, objects,
    tilesets, sprites, textures, models, animations, audio, dialogue,
    quests, UI, input maps and localisation.

-   Gameplay: events, variables, conditions, actions, behaviours, rules,
    progression, inventory and save-data definitions.

-   Build metadata: target profile, asset budgets, compression settings,
    toolchain versions, build configuration and validation results.

-   References: stable asset IDs and dependency relationships rather
    than fragile absolute paths.

-   Reliability: schema validation, migrations, autosave, backups, crash
    recovery, undo/redo and project version history.

## Asset pipeline requirements

-   Use importers/converters that preserve original source assets
    alongside generated platform-ready versions.

-   Track source, generated output, import settings, dependencies and
    conversion warnings.

-   Support tags, search, favourites, reusable packs, duplicate
    detection and drag-and-drop placement.

-   Provide platform profiles for sprite dimensions, palettes, texture
    sizes, polygon budgets, audio formats, memory and animation limits.

-   Never silently discard detail during conversion; show a preview and
    explain quality or compatibility trade-offs.

# 5. Beginner-facing creation experience

## Two modes, one project

Maker Mode is the default. It offers guided workflows, plain-language
labels, templates, drag-and-drop tools and safe presets. Advanced Studio
exposes deeper engine settings, scripting, source files, build
configuration, profiling and debugging. Both modes must edit the same
project data so users can move between them without conversion or loss.

## New Game Wizard

1.  Choose a genre or describe the game in ordinary language.

2.  Choose a target platform or select \'help me choose\'.

3.  Recommend a compatible engine based on the required features and
    platform.

4.  Show a clear capability report and any limitations before project
    creation.

5.  Choose blank project, guided template or sample project.

6.  Create initial character, scene/level, gameplay loop and UI with
    optional Joy assistance.

7.  Guide the user through art, animation, audio, dialogue, testing and
    export.

8.  Keep a visible project checklist with completed, blocked and
    not-yet-started tasks.

# 6. Shared visual editors

  -----------------------------------------------------------------------
  **Editor**                          **Minimum useful capability**
  ----------------------------------- -----------------------------------
  **Scene/world editor**              Place, move, rotate, scale, group
                                      and inspect objects; layers,
                                      snapping, camera preview,
                                      hierarchy, prefabs/templates and
                                      undo/redo.

  **Tilemap/level editor**            Paint tiles, layers, collision,
                                      triggers, spawn points, terrain
                                      rules, room connections and level
                                      goals.

  **Sprite/pixel-art editor**         Canvas, palette, layers, frames,
                                      onion-skinning, sprite sheets, tile
                                      slicing and platform palette
                                      validation.

  **Animation editor**                Frame/timeline animation, keyframes
                                      where supported, animation states,
                                      transitions, events and preview.

  **Character creator**               Appearance, stats, equipment,
                                      abilities, collision shape,
                                      animation mapping and reusable
                                      character templates.

  **Object/behaviour editor**         Properties, components,
                                      interactions, collision, state,
                                      tags, variables and reusable object
                                      templates.

  **Physics/collision editor**        Collision shapes, hitboxes,
                                      hurtboxes, gravity, movement
                                      profiles, debug overlays and
                                      platform-specific constraints.

  **Visual logic editor**             Event/condition/action graph or
                                      block system for triggers,
                                      variables, branching, timers,
                                      signals and reusable behaviours.

  **Dialogue/quest editor**           Branching dialogue, speaker
                                      portraits, conditions, choices,
                                      quest objectives, rewards and
                                      localisation.

  **UI/HUD editor**                   Menus, buttons, HUD, inventory,
                                      dialogue boxes, layouts, navigation
                                      and controller/touch input.

  **Timeline/cutscene editor**        Camera, animation, dialogue, audio,
                                      event tracks, timing and skip
                                      behaviour.

  **Audio studio**                    Import, trim, loop, sequence, mix,
                                      assign sound events and convert to
                                      target formats.
  -----------------------------------------------------------------------

# 7. Visual logic: no-code gameplay

This is a critical product feature. A beginner must be able to make
meaningful gameplay without source-code editing. Implement a visual
event system with a small, consistent vocabulary:

-   Triggers: player enters area, object touched, button pressed, timer
    elapsed, level started, enemy defeated, dialogue choice selected.

-   Conditions: variable comparison, item owned, quest state, distance,
    health/stamina threshold, switch enabled.

-   Actions: move/show/hide object, play animation/audio, change
    variable, give/take item, start dialogue, load scene, spawn entity,
    award score, set checkpoint.

-   Flow: sequence, branch, repeat, delay, call reusable behaviour and
    send/receive event.

-   Debugging: highlight the active node/block, show variable values,
    explain why a branch did or did not execute.

Example beginner recipe: \'When player touches coin → add 1 to coin
count → play pickup sound → remove coin\'. The same logical recipe must
be compiled/adapted to each engine\'s runtime. If an action is
unsupported by the selected engine/platform, block it with a clear
explanation or offer an alternative; never pretend it works.

# 8. Engine plugin contract and capability registry

Each engine should implement a documented interface/manifest. Adapt
names to the codebase, but include the following concepts:

-   Engine identity, version, description, supported genres and target
    platforms.

-   Editors and asset types the engine exposes.

-   Runtime systems and supported visual-logic actions.

-   Import/export handlers and required external toolchains.

-   Build, run, test and debug entry points.

-   Memory, graphics, audio, input and performance constraints.

-   Known limitations and feature maturity.

## Capability states

-   Implemented and tested: works in editor, runtime and exported build.

-   Implemented with limitations: works under documented restrictions.

-   Editor-only / not exported: visible or editable but not implemented
    in the target runtime.

-   Not supported: unavailable for this engine/platform.

Generate the compatibility matrix from engine manifests and automated
tests wherever possible. Avoid manually maintained claims that drift
away from the actual code.

# 9. Joy AI: from chatbot to project-operating assistant

Joy should understand the current project, use approved studio tools,
make structured edits, run tests and report what changed. Support both
AI implementation approaches already selected for the project:
local/on-device or locally hosted models where practical, and optional
external/cloud models. Keep the model provider replaceable and do not
make cloud AI mandatory for core authoring.

  -----------------------------------------------------------------------
  **Role**                            **Responsibility**
  ----------------------------------- -----------------------------------
  **Studio Director**                 Coordinates tasks, maintains
                                      project context, tracks
                                      dependencies and asks for approval
                                      when needed.

  **Game Designer**                   Plans gameplay loops, rules,
                                      progression, levels and balancing.

  **Art Director**                    Creates or edits art assets,
                                      maintains visual consistency and
                                      maps assets to engine constraints.

  **Story Writer**                    Creates characters, dialogue,
                                      branching stories, quests and
                                      cutscenes.

  **Programmer/Technical Builder**    Creates engine-compatible logic,
                                      data and code when required;
                                      explains changes.

  **Sound Designer**                  Plans audio, creates or imports
                                      sound assets and assigns events.

  **QA Tester**                       Runs builds, simulates input,
                                      checks behaviours, detects
                                      regressions and verifies fixes.
  -----------------------------------------------------------------------

## Joy requirements

-   Project memory must be structured and inspectable: project summary,
    engine/platform, asset index, level summaries, system dependencies,
    current tasks and known issues.

-   Use a tool registry with schemas, permissions, validation and audit
    logs. Prefer high-level actions such as create_scene or
    set_object_property over arbitrary file editing.

-   Show changes in the actual editor/preview. Provide a change summary
    and affected files/assets.

-   Use checkpoints/undo before broad or risky edits. Ask before
    deleting, overwriting, changing project identity or invoking
    external services.

-   When a task is ambiguous, ask one focused question; otherwise make
    reversible, sensible assumptions and state them.

-   Do not claim an action succeeded until the tool/build/test confirms
    it.

-   Create a repeatable benchmark of natural-language tasks and expected
    tool sequences. Measure success, wrong-tool calls, destructive
    errors, unsupported-feature claims and recovery.

# 10. Integrated emulator, preview and QA laboratory

Make testing accessible from the studio with a unified Run/Test
workflow. Use emulator integrations or managed external installations
according to licence and distribution requirements. Do not assume every
emulator can legally or technically be bundled.

-   Launch the selected emulator/build from the project and display it
    in an integrated panel where technically feasible.

-   Support input simulation, controller mapping, touch input where
    applicable, pause/resume, reset, screenshots and save states where
    supported.

-   Expose frame stepping, FPS, memory/VRAM usage where measurable,
    audio status, logs and crash diagnostics.

-   Offer collision/hitbox overlays, object IDs, scene hierarchy
    inspection and variable watch windows.

-   Let Joy run repeatable playtest scripts and collect screenshots,
    logs and failure reproduction steps.

-   Compare the editor preview with the actual exported build; report
    differences.

-   Keep emulator-specific capabilities explicit. Do not promise save
    states, frame stepping or remote control unless the selected
    emulator integration supports them.

Potential emulator candidates to evaluate (not automatic bundling
decisions): melonDS or DeSmuME for DS; mGBA for GBA/GB/GBC; Mesen or
Snes9x for NES/SNES; Mupen64Plus for N64; DuckStation or another
suitable PCSX-based option for PS1. Verify current licence terms,
headless/automation support, command-line interface, debugging APIs and
redistribution rules before selecting.

# 11. Platform/export pipeline

Build/export must be a first-class guided workflow. Each target needs a
versioned platform profile and a reproducible toolchain definition.

-   Validate toolchain installation and versions before building.

-   Validate assets and gameplay features against target limits before
    compilation.

-   Show actionable errors in beginner language, with an optional
    technical detail view.

-   Run the build in a controlled process and capture complete logs.

-   Run post-build validation and, where possible, launch the output in
    the configured emulator.

-   Record build settings, tool versions, warnings and output hashes for
    reproducibility.

-   Keep source projects portable and separate from generated build
    outputs.

-   Never claim a native console build if the result is only a
    browser/HTML wrapper or desktop simulation.

# 12. Game Recipe and template library

Create reusable, versioned recipes that combine visual logic, data,
assets and configuration. Recipes should be engine-aware and declare
dependencies.

-   Core recipes: platform movement, top-down movement, inventory,
    dialogue, quest, save/checkpoint, shops, crafting and enemy
    behaviour.

-   Genre recipes: turn-based combat, dungeon rooms,
    farming/crops/seasons, racing laps/vehicles, wrestling
    grapples/pins/match rules, sports scoring and rhythm timing.

-   Each recipe includes: description, supported engines/platforms,
    dependencies, required assets, setup steps, customisable settings,
    tests and known limitations.

-   Allow creators to export/share their own recipes and asset packs,
    with licence and attribution metadata.

# 13. Suggested repository destination

Use this as a conceptual destination, not a mandate to move files
immediately:

studio/\
app/ \# application shell, navigation, project workflow\
editors/ \# scene, tilemap, sprite, animation, UI, audio, logic\
project-manager/ \# create/open/save/version/recovery\
asset-manager/ \# import, catalogue, conversion, dependency graph\
export-manager/ \# build orchestration and packaging\
core/\
project-schema/ \# versioned project format and migrations\
events/ \# shared event and visual-logic model\
assets/ \# asset metadata and pipeline contracts\
capabilities/ \# engine/platform feature declarations\
services/ \# shared audio, animation, dialogue, save abstractions\
engines/\
\<engine-id\>/ \# specialised editor/runtime/adapters\
platforms/\
ds/ n64/ ps1/ gba/ snes/ nes/ gameboy/ pc/ web/\
joy/\
context/ tools/ roles/ evaluation/ permissions/\
testing/\
emulator-adapters/ automation/ fixtures/ regression/\
recipes/\
templates/\
docs/

# 14. Phased delivery plan

## Phase 0 --- Repository baseline and product contracts

-   Audit repository, build/test baseline and current engine inventory.

-   Write architecture decision records for project format, engine
    contract, visual logic and platform profiles.

-   Identify a small end-to-end vertical slice and freeze scope.

## Phase 1 --- Shared foundation

-   Versioned project schema, asset IDs, migrations, autosave and
    recovery.

-   Engine manifests and generated capability matrix.

-   Common asset import pipeline and platform validation interfaces.

## Phase 2 --- Beginner creation workflow

-   New Game Wizard, Maker Mode, project checklist and templates.

-   Scene/object editor and one strong level editor for the first
    reference engine.

-   Visual logic MVP with triggers, conditions, variables and actions.

## Phase 3 --- DS reference vertical slice

-   Choose one DS engine/game type that can be completed end-to-end
    without undermining the user\'s wider engine plans.

-   Create a custom game from blank/template using only Maker Mode.

-   Build a ROM, launch it in an emulator, test on actual DS hardware
    where available, and verify the exported result.

-   Use this slice to prove project schema, editor, runtime, Joy and
    export all work together.

## Phase 4 --- Joy project operator

-   Structured project context, safe tool actions, permission model and
    audit log.

-   Natural-language editing, visible change summaries and reversible
    operations.

-   Automated QA scripts and a benchmark suite.

## Phase 5 --- Expand shared editors and engines

-   Add character/animation, dialogue/quest, UI, audio and timeline
    editors.

-   Port shared systems into additional engines through adapters.

-   Remove hardcoded demo-only constraints in priority engines and
    update capability states.

## Phase 6 --- Emulator lab and creator ecosystem

-   Add emulator adapters, profiling, input simulation and automated
    regression.

-   Add recipe/asset pack import and export, documentation and
    tutorials.

-   Only then broaden platform coverage and consider a community
    library/marketplace.

# 15. Definition of done and acceptance tests

  -----------------------------------------------------------------------
  **Acceptance gate**                 **Pass condition**
  ----------------------------------- -----------------------------------
  **Beginner test**                   A first-time user can create a
                                      playable game without opening or
                                      editing source code.

  **Customisation test**              The user can create a substantially
                                      different game from the template,
                                      not just rename it or recolour it.

  **Creative independence test**      The user can create/import
                                      characters, art, animation, levels,
                                      gameplay, story, menus, music and
                                      sound.

  **Export test**                     The output is a real build for the
                                      selected target and is validated in
                                      an emulator or actual target
                                      hardware where available.

  **AI test**                         Joy can interpret a request, make
                                      structured changes, run the game,
                                      detect a defined failure and verify
                                      a fix.

  **Data safety test**                Autosave, backups, undo and
                                      recovery protect project data
                                      through crashes and interrupted
                                      builds.

  **Capability honesty test**         Every feature is accurately marked
                                      according to editor, runtime and
                                      exported-build support.

  **Regression test**                 Existing projects and previously
                                      supported workflows continue to
                                      work after updates.
  -----------------------------------------------------------------------

# 16. Engineering quality, security and licensing

-   Use modular interfaces and dependency injection where appropriate;
    avoid one giant editor module or engine-specific conditionals spread
    throughout the UI.

-   Add unit tests for schemas/converters, integration tests for
    editor-to-runtime data, and end-to-end tests for build/run/export.

-   Keep CI checks for formatting, static analysis, tests, packaging and
    dependency/licence scanning.

-   Pin toolchain and dependency versions where reproducible builds
    require it.

-   Treat imported projects, assets, scripts and AI-generated content as
    untrusted input. Validate paths, archive extraction, file sizes and
    executable actions.

-   Use sandboxing or explicit confirmation for running user scripts and
    external tools.

-   Maintain a third-party notices file and review emulator, SDK,
    compiler, font, audio and asset licences before redistribution.

-   Do not bundle copyrighted game ROMs, proprietary SDKs or commercial
    assets. Users must supply legally obtained source materials where
    required.

# 17. How Claude and Freebuff should work on this project

Use the same handoff as the shared product specification. Coordinate
through Git branches, commits and written status reports; do not let
both agents independently rewrite the same modules.

## Recommended division of work

-   Claude: lead architecture review, project schema/engine contracts,
    Joy orchestration design, technical specifications and code review
    of cross-cutting changes.

-   Freebuff: independently inspect the repository, identify concrete
    implementation opportunities, build/test smaller isolated modules or
    prototypes, and report compatibility with the agreed architecture.

-   Both agents: read the current README and this handoff first; report
    what exists before implementing; preserve existing code; use small
    reviewable commits; never assume a proposed folder or feature
    already exists.

-   The project owner makes final decisions on product scope, engine
    priorities, naming, destructive refactors and merge conflicts.

## Required report format after each work session

-   Files inspected and files changed.

-   What was implemented and what remains incomplete.

-   Commands/tests/builds run and their actual results.

-   Known limitations, risks and assumptions.

-   Screenshots or reproducible steps for UI changes.

-   Commit hash/branch and exact next recommended task.

# 18. First instruction to the coding agents

  -----------------------------------------------------------------------
  You are helping develop Notareal Game Studio Developer Kit. The goal is
  to make the most approachable, capable all-in-one game creation
  environment possible, especially for people who have never programmed.\
  \
  Read this entire handoff and inspect the actual GitHub repository
  before changing code. Do not start by rewriting the application or
  inventing a new architecture detached from the existing code. First
  produce a repository audit: current structure, existing features,
  build/test status, engine/platform inventory, hardcoded limitations,
  and the best small end-to-end vertical slice.\
  \
  Preserve the existing project identity, working code, engine-specific
  projects and the Nintendo DS-first development priority. The selected
  AI strategy is BOTH local and optional external/cloud AI. The engine
  library should support BOTH specialised engines and
  shared/general-purpose systems.\
  \
  After the audit, propose a staged implementation plan mapped to actual
  files and dependencies. Identify which existing modules can be reused.
  Wait for approval before destructive refactors. Then implement in
  small, testable increments. Every feature must work through the actual
  runtime and exported game, not merely appear in the UI. Keep capability
  claims honest and add tests for every meaningful change.\
  \
  The first major product milestone is a beginner-friendly vertical
  slice: create a new DS game using Maker Mode, edit a scene/level,
  create or configure a character, add gameplay using visual logic, run
  it in an emulator, build a real ROM, and verify the result. Joy should
  assist through safe, structured tools and must not claim success
  without test/build evidence.\
  \
  Do not rename the product, existing game projects, or user-defined
  characters and concepts. Do not delete existing functionality to make
  the architecture look cleaner. Report findings and proposed changes
  before making high-impact changes.
  -----------------------------------------------------------------------

  -----------------------------------------------------------------------

# 19. Final product vision

Notareal Game Studio should let a creator choose what they want to make
rather than forcing them to learn a particular engine first. The studio
should recommend an engine, expose the right visual tools, translate
no-code logic into that engine\'s runtime, help create assets, test the
game, and produce a truthful, working export.

**The goal is not simply to make game development easier for
programmers.\
The goal is to make creating a complete game possible for people who
have never programmed.**

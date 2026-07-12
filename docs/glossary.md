# Addictive — Glossary

Project-specific vocabulary, so a fresh conversation shares your language immediately instead
of re-deriving it from scratch. This is a living document — Claude should add a term here
whenever a new one gets defined or clarified in conversation (see `CLAUDE.md`'s "Documentation
maintenance" section).

Format: **term** — one or two sentences, plus a pointer to where it's implemented if relevant.

---

**Config** — A value object carrying all shared visual style/layout data for one component type (e.g. `PanelConfig`, `HeaderConfig`). Immutable once constructed; one instance is vended by `ConfigFactory` and shared by every component built from the same key. See `docs/conventions.md` → "Component and config architecture".

**Key** — A `ConfigKeys::XxxType` enumerator identifying one specific config instance (e.g. `ConfigKeys::CloseButton`). A component is constructed from a key plus any per-instance content; it resolves its config from `ConfigFactory` using that key.

**ConfigFactory** — The singleton (`src/Graphics/Configs/ConfigFactory.h/.cpp`) that owns and vends every config instance, keyed by its `ConfigKeys` enum value. Same `getInstance()` pattern as `ColorManager`/`FontManager`.

**StateColorConfig** — A named group of colors (base, mandatory, plus an open set of `StateColorConfig::State` values — today `Hover`/`Select`) describing one visual role (e.g. "a button's background"). Resolved via `ConfigKeys::StateColorType` keys through `ConfigFactory::getStateColorConfig()`. Don't confuse `ConfigKeys::StateColorType` (which *role*) with `StateColorConfig::State` (which *interaction moment* within that role) — see `docs/conventions.md`'s "Two different 'state' axes" note. See `docs/conventions.md` rules 6–9 for how `StateColorType` keys are named and when they're shared.

**Co-located (owners)** — Two owning config keys are "co-located" when they're permanently, structurally tied to the same parent by design (e.g. `CloseButton`/`MinimizeButton` always sit in a header; `PresetBrowserMenuDropdown` always builds `PresetBrowserMenuItem` rows) — not merely because their current values happen to match. This is the bar for sharing a `StateColorType` key across separate owners.

**Shared widget shape (convention)** — When two or more areas of the plugin independently need the same interaction/rendering shape (a live meter, a curve plot, a bipolar drag control), default to one shared `Component`/`Unit` with config-driven variants rather than a near-identical widget per area — the `BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` split is the reference precedent (axis is the variant). Contrast with genuinely different *behavior* (e.g. `TextLabelStaticComponent` read-only display vs. `TextLabelDraggableComponent`'s drag gesture), which stays two separate components. See `docs/conventions.md` → "Component and config architecture".

**Shared-concept prefix** — The naming scheme for a `StateColorType` key shared across co-located owners: concatenate the owner responsible for the grouping with the component family being grouped into one unbroken token (e.g. `HeaderButton`, `PresetBrowserMenu`), then exactly one underscore before the role.

**Component family** — A set of `Graphics/Components/` classes sharing real implementation (not just a naming resemblance) via a common `Base<Distinction><Type>` ancestor, e.g. the *interactive* family (`BaseInteractiveComponent`/`BaseInteractiveSliderComponent`: hover/press tracking, `onClick`, color-state resolution). Two families that can't share one C++ inheritance branch (e.g. because one needs to derive `juce::Slider`) still share their real reusable logic via a value object like `StateColorConfig` instead. See `docs/conventions.md` → "Component family / base-class structure".

**Per-axis fixedness** — A component's width and height are each independently either fixed (frozen at an authored pixel constant) or flexible (stretches/shares space with its layout siblings), rather than the whole component being uniformly "resizable" or not. Expressed end-to-end as `std::optional<int>`: `std::nullopt` on an axis means it flexes, a value means it's fixed at that many pixels. Carried by every config's `fixedWidth`/`fixedHeight` fields, forwarded by a component's `getFixedWidth()`/`getFixedHeight()` overrides, and consumed per-axis by `BaseComponent::layoutRow()`. Replaced the earlier whole-component `resizable` bool (resizes plan §4.2, 2026-07-10) — see `docs/conventions.md`'s "Per-axis fixed size" and "`layoutRow()`" entries.

**Scale step / ladder** — The graceful-degradation mechanism for a fixed axis that doesn't fit its allotted layout space (resizes plan §4.3, 2026-07-10): `Constants::componentScaleSteps` authors a downscale-only ladder (`{0.5, 0.6, 0.7, 0.8, 0.9, 1.0}`), and `BaseComponent::selectScaleStep()` picks the largest rung a starved fixed axis fits at, applied via a uniform `AffineTransform::scale()` so the component's authored logical size never changes, only its on-screen footprint. Distinct from **per-axis fixedness** above, which decides *whether* an axis is fixed at all — the ladder only kicks in once a fixed axis is already starved. See `docs/conventions.md`'s "Starved-fixed-axis scale steps" entry. The ladder has two independent triggers, composed via `BaseComponent::effectiveScaleStep()` (whichever is smaller wins): `selectScaleStep()` itself (**local** — this one component against its own immediate allotted space) and `GlobalScaleManager` (**global** — the editor's overall current size vs. its 1300×700 reference, settled 2026-07-12; see `docs/conventions.md`'s "Global (editor-wide) downscale step" entry). Not to be confused with a possible future user-facing "global zoom" (upscale-capable, its own separate ladder, unbuilt) — same word, different mechanism.

**Unit** — A composite widget under `src/Graphics/Units/` (e.g. `PresetBrowserComponent`, `TuningComponent`) built by composing several `Graphics/Components/` widgets into one named UI section, rather than being a primitive itself. Contrast with a plain **Component** (`src/Graphics/Components/`), which is a single-purpose primitive. See `docs/conventions.md` → "Folder layout".

**docs_old/** — Superseded snapshots of docs that have been renamed out of `docs/` (via `git mv`) once outdated. Never read or rely on content in `docs_old/` without asking first — treat it as historically interesting, not authoritative; using it unchecked risks "old doc poisoning" (acting on stale decisions that were later revised).

**lessons.md** (`docs/lessons.md`) — Running log of discoveries, bugs, and decisions, one entry per heading. Managed via `scripts/manage_lessons.py`.

**structure.md** (`docs/structure.md`) — Annotated ASCII tree of the project's file structure, kept in sync whenever files/folders are added, moved, renamed, or deleted.

**conventions.md** (`docs/conventions.md`) — Single source of truth for established architecture, code-style, and UX conventions (this file's sibling).

**plugin-vision.md** (`docs/plugin-vision.md`) — The overall architectural vision for Addictive (signal chain, oscillator types, modulation systems, UI layout, dev priority stack). Reference it when producing implementation plans to keep new work aligned with the long-term direction.

**docs/plans/** — One dated markdown file per planning session (`YYYY-MM-DD_short-name.md`), holding the concrete implementation plan being executed. **Actively lifecycle-managed**: at most 1–2 plans exist here at once, exactly one is "the active plan" at any point in a conversation, and adding to "the plan" unprompted means adding to that one — see `CLAUDE.md`'s "Plan & overview lifecycle". A finished plan moves to `docs_old/plans/`. While a plan is actively being implemented, out-of-scope bugs or loose ends noticed along the way (e.g. something unrelated that crashes, a pre-existing inconsistency not worth derailing the current step for) get appended to that plan's own file under a trailing "Known issues" section, rather than into `docs/lessons.md` — keeps them attached to the context they were found in, and feeds directly into designing whichever plan comes next.

**docs/overviews/** — Dated codebase snapshots and code-review reports (`YYYY-MM-DD_description.md`), produced after major sprints or review passes. Unlike `docs/plans/`, nothing here is an actionable spec meant to be implemented directly — it's informational: current-state analysis, or forward-looking synthesis (e.g. `2026-07-04_future-architecture-snapshot.md`) not yet decided in a planning session. **Managed less strictly than `docs/plans/`**: no active/passive distinction, no count cap, and moved to `docs_old/overviews/` manually by the developer rather than automatically on completion. Long-term/architectural considerations noticed while implementing a plan get appended to whichever overview fits best (see `CLAUDE.md`).

**docs/human documentation/** — Per-file design-reasoning docs mirroring `src/`'s folder structure 1:1 (including the `src/` segment itself), e.g. `src/Graphics/Components/HeaderComponent.h/.cpp` → `docs/human documentation/src/Graphics/Components/HeaderComponent.md`. Captures *why* a file is built the way it is (alternatives considered, constraints, open friction with `plugin-vision.md`) — not what the code does, which well-named identifiers already show. See `docs/human documentation/_process.md` for the full template and process; also see **Module doc** below.

**Module doc** (`_module.md`) — A doc placed at a subsystem's folder root (e.g. `docs/human documentation/src/Graphics/Configs/_module.md`) capturing design reasoning shared across every file in that subsystem, so it isn't restated (and left to go stale) in every per-file doc. A per-file doc links up to the relevant module doc instead of repeating shared architecture.

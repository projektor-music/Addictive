# Graphics — module doc

## Related docs
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" — the full mechanical spec of how the pattern this doc explains actually works today.
- [`docs/conventions.md`](docs/conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)" — the named, general form of the key/reference-tree fix described below; `ConfigFactory` is one instance of a pattern shared with `ColorManager`/`FontManager` and expected to keep recurring (e.g. a proposed future `IconManager`).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §9 "Skin / Config System" and §10 "Command Syntax" — the future system this whole folder's shape was built to serve.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) "Dev priority stack" — where the Effects Patcher (see Open questions below) sits relative to everything else.
- [`docs/glossary.md`](docs/glossary.md) — **Config**, **Key**, **ConfigFactory** terms.
- Child module docs, one level deeper into each subsystem this file introduces: [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md), [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md), [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md).

## Role
`src/Graphics/` is this project's own widget-and-styling library built on top of raw JUCE components — every visual property of every widget is externalized into a config object instead of hardcoded, so the whole UI can be uniformly re-skinned and live-edited via commands rather than recompiled.

## Design reasoning

**Origin: the skin system, not code cleanliness, is why this split exists.** Plugin-vision §9 describes skins exposing the *full config surface* of every widget (not just colors — sizes, padding, fonts, layout flags, icon sets), and §10 describes a live command syntax that edits that same surface (`config.HeaderConfig.backgroundColor = #1A1A2E`). Both require every visual property to live somewhere addressable and swappable, outside the widget that draws it. The Component/Config split was built specifically to make that possible — it wasn't adopted first for reusability or tidiness and only later found useful for skinning.

### How the config model reached its current shape

Three iterations, each fixing what the previous one made unworkable.

**First iteration: plain components with a setter per parameter.** Before configs existed at all, components were plain JUCE components taking directly-passed parameters, with a separate setter for each configurable value. This made one class responsible for everything at once: painting, tracking its own currently-assigned color state, handling enabled/disabled behavior changes, *and* being the entry point both the skin loader and the command window would need to reach into to change appearance. That concentration of responsibility is what config data was pulled out to fix.

**Second iteration: configs existed, but were owned inline — and this didn't scale.** The next attempt introduced config objects, but components still owned their own config directly, and a config that needed a child config held that child *by value*, constructed inline. This produced a literal tree of full config objects shadowing the component tree. That's incompatible with skinning at the root: a skin reload needs to change one shared style and have every instance built from it repaint identically, but an inline-owned tree means N independent copies of the same logical style that can drift apart, with no single place to edit for all of them at once.

**The fix: store a tree of references, not a tree of objects — the direct origin of the key system.** Nesting configs by value was building the wrong tree: values where references were needed. That recognition produced today's shape. [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) holds exactly one real instance per style, and any config or component needing a child holds only that child's **key**, resolving the actual instance from the factory.

It is also why `Configs/` is a full top-level sibling of `Components/` rather than something nested per-component-file: the shared-single-instance model requires config data to live independently of any one component's construction and lifetime.

**This is the general pattern, not a Graphics-specific fix.** `ConfigFactory` collapsing a would-be tree of embedded config objects into one owning collection, addressable by key, is the same shape as [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)/[`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md) each owning the single canonical collection of colours or fonts rather than letting those values scatter across call sites. See `docs/conventions.md`'s "Single owning collection per object type" — a deliberate strategy expected to recur as new categories of shared object are identified, not something this system arrived at by accident.

### Two consequences of tightening the model

**A smaller, parallel cleanup: presence-of-key replaced bool flags for optional children.** At roughly the same stage, some components carried a bool flag (e.g. a `hasHeader`-style field) *alongside* an optionally-present child config — the same information carried twice. Collapsing this to "the optional key's presence **is** the signal" (today's `std::optional<ConfigKeys::HeaderType>` pattern, see `conventions.md`) wasn't a bug fix; no incident forced it. It was recognized as redundant state that could in principle disagree with itself, and removing it read cleaner without changing plugin behavior.

**A concrete casualty of tightening the model: HeaderComponent's dependency on PanelComponent was removed.** Under an earlier design, [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) would signal to its [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) whether to draw an outline, driven by the panel's own config — a direct component-to-component dependency crossing the parent/child boundary. That coupling is gone today: a header's own top edge is now an unconditional visual it always draws regardless of its parent, and the state that genuinely does need to travel from panel to header (`floating`, `minimized`) goes through explicit setters with the panel as sole source of truth (`PanelComponent::setFloating` → `HeaderComponent::setFloating`). The general lesson that came out of this: a parent/child visual relationship should be either genuinely independent, or explicit pushed-down state through a setter — not an ad hoc cross-reference between the two components' internals.

### Why `Units/` is a separate folder

**Composition is the distinguishing property.** A Component is a single, indivisible, directly-painted widget. A Unit is defined purely by being **built out of other Components (or Units)** — [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md), for instance, assembles several [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md)s into one functional cluster.

That is a structural distinction rather than a styling one, and it is what earns `Units/` its own top-level folder alongside `Components/` and `Configs/` instead of being sorted alphabetically in among the primitive widgets.

## History & evolution

The Design reasoning above traces how the *config* tree reached its key-based shape; this section covers the folder-level history that predates and surrounds it — the abandoned layout model and widget taxonomy the current folder is the successor to. (Sources: the pre-repo-era 2.1(a) reconstruction — the old `projektor-music/Addictive` repo's Obsidian vault + the video transcript — and the 2026-07-23 grill; both are inlined here so this doc stands alone.)

**The interface came first; this folder predates the DSP.** The project began as interface work — "really focusing on what I wanted the interface to do… making sliders, buttons, and all kind of interface windows" — and moved into DSP only once the developer realised sound required it. The old repo confirms the ordering exactly: `PanelComponent`/`ButtonComponent`/`ColourManager`/`FontManager` land day one (`9f210f0`, 2025-10-26); [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) not until a week later (`0b13e01`, 2025-11-02). `src/Graphics/` is the oldest and most-developed part of the plugin, which is why its reasoning is this thoroughly recovered while later systems' is thinner.

**The wrap-or-rebuild decision has a date: 2025-10-26** — the project's *first* conversation, recovered
from the ChatGPT export 2026-07-25. He put the fork explicitly: *"should every component of mine also
extend the JUCE component or storing a reference to the matching component which is the link between the
2? or should I, from scratch, without any references to the JUCE framework itself, make my own library."*
The answer that shipped is the first branch — extend `juce::Component` — which is why this folder is "a
library **on top of** JUCE" rather than a replacement for it. **It also means the inheritance-vs-composition
tension flagged in [`docs/lessons.md`](docs/lessons.md) (2026-07-04) as "no decision ever made between
them" is more precisely stated as: the *JUCE-boundary* half was decided on day one, and the half that was
never settled is the internal one** — `PanelComponent` extended by subclassing versus `Units/` extended by
composition.

### ABANDONED: `BaseUIComponent` and the "custom graphics library" (2025)

The original architecture — written up in the old repo's Obsidian vault before most of the code existed — was a custom component library over JUCE with **one root base class** (`BaseUIComponent`) that every widget extended, and **16 planned component types**: `Container`, `Window`, `Slider`, `Knob`, `Button`, `Switch`, `Label`, `Dot`, `Line`, `Square`, `Rectangle`, `Triangle`, `Circle`, `Ellipse`, `TabList`, `Tab`. A primitive-shape taxonomy, in other words, not the function-first widget set that exists today.

Its defining mechanic was **percentage-normalized layout**: each component stored position and size as fractions of its parent, converted to pixels at `setBounds()` time, so moving or resizing a container moved its children — which required every child to know its parent's pixel size.

Three things in the current folder are its successors, none percentage-based: today's [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and siblings (2026-07-05), `layoutRow()`'s FlexBox layout, and absolute pixels authored against a reference resolution. **The 2025 vault is also where the 1300×700 reference resolution comes from** — "The interface has ability to rescale but has a default resolution of 1300 x 700px."

**Why percentages were dropped: a maintainability refactor, not a broken mechanic.** The layout change was a *symptom*, and the realisation that something had to change came *earlier* than the resizes work. The root problem was that each component implemented its own position **and** all its configuration logic inside itself, which was "massively unmaintainable."

That single problem is why **both** the config system ([`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)) **and** the inheritance-based [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) structure were created — both pull positioning and config *out* of the individual components.

On the layout mechanism specifically, percentages *could* have been kept. FlexBox won because the resize logic being implemented "would fit better with a flexbox over percentage-calculation-based implementations" — a fit judgement about the resize behaviour, not a verdict that percentages were broken. *(The scaling machinery that actually shipped is a discrete downscale-only step ladder in `GlobalScaleManager`, Core-side. Noted here only so it isn't re-derived.)*

**Why the 16-primitive taxonomy was dropped: it was a wishlist, never a built design.** The vault was "one of the very first things I wrote, most of it before I started coding," when the developer had "forgotten the actual requirements of what JUCE components needed" and "had a very different vision for the plugin."

Only the types with a real consumer were ever built — `Button`, `Panel`, `BoxSlider` (plus its `LookAndFeel`s), `HorizontalViewport`, `ColourManager`, `FontManager`, `GraphicsImporter`. **None** of the shape primitives (`Dot`, `Line`, `Square`, `Rectangle`, `Triangle`, `Circle`, `Ellipse`) or `Knob`/`Switch`/`TabList`/`Tab`/`Container`/`Window`/`Label` ever existed as code. So the taxonomy is an **abandoned plan, not abandoned code**, and the survivors are exactly the ones that had a consumer — later renamed function-first and split by role per the single-functionality granularity principle (`Button` → `ButtonText`/`ButtonIcon`; see e.g. [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)).

`Knob` and `Switch` are **deferred, not abandoned** — expected "at some point… built as they are needed," likely first for the output component. The input-control type is chosen to match the underlying data and the mental model users already carry for it: harmonic volume gets a slider, as additive synths do; oscillator output gain gets a rotary knob. That "control shape follows data" principle is now recorded in [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.

**ABANDONED: `LookAndFeel`-based slider painting — sliders self-paint today.** The old repo had `BoxSliderLookAndFeel`/`SlopedBoxSliderLookAndFeel`; this repo deleted both and the whole `LookAndFeels/` folder (`a0bcf0e`). The trigger is documented first-person in the old vault: the harmonic sliders' absolute↔relative *slope* morph was implemented inside the `LookAndFeel`'s `drawLinearSlider()`, making the visual mapping a property of the draw path, and a five-week bug (dragging snapped between discrete values, worse the higher the harmonic) resisted every fix until the developer concluded the scaling had to move out of the editor draw path into the component's own logic. That conclusion is why sliders in this folder self-paint and resolve their slope in component logic rather than a shared `LookAndFeel` — the full arc lives in the slider component docs; noted here as the folder-structural event (a deleted top-level subfolder).

**The folder's reason for being — the skin goal — has been fixed since day two.** The 2025 vault describes an "Appearance object… a skin which can be modified by the user in real time," covering colours-by-role plus small style parameters (knob size, button rounding); `GraphicsImporter` (`ae72bbf`, 2025-10-27) is that idea's first implementation, one day after the project started. Everything the [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) history describes is a continuation of that fixed goal, not a 2026 invention.

**Settled-for-now, not final.** The developer expects to keep learning JUCE "basically the whole demo period," is "prepared to hit a strong blocking point" that forces a redesign/refactor, and holds the current widget architecture open to revision — the vision-first / demo-is-the-checkpoint posture ([`docs/plugin-vision.md`](docs/plugin-vision.md) §1) governs this folder's whole shape as much as it does the config system's.

## Open questions / friction with Plugin-vision

- **Effects Patcher (node/cable graph canvas) doesn't obviously fit the current split.** Plugin-vision describes a future patcher UI built from freeform, draggable nodes connected by cables — a different interaction paradigm from today's discrete widgets and their compositions. It isn't decided whether patcher nodes/cables can be modeled as ordinary new Components + Units within the existing three-way split, or whether that graph-canvas paradigm eventually needs a fourth top-level category. Left open rather than answered here: the patcher sits far down Plugin-vision's dev priority stack, and no design work has happened on it yet.

## Reference

- **`src/Graphics/Components/`** — primitive, single-purpose widgets: `PanelComponent`, `HeaderComponent`, [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md), [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md), `TextLabelDraggableComponent`, [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md), [`BoxSliderVerticalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md), [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md), [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md), [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md).
- **`src/Graphics/Configs/`** — style/layout data for every widget above, plus the infrastructure that vends it: `ConfigFactory.h/.cpp` (singleton store), [`ConfigKeys.h`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) (key enums). `Configs/Components/` mirrors `Components/` one-to-one; `Configs/Units/` mirrors `Units/`; `Configs/Shared/` holds configs not owned by exactly one component (e.g. [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md)).
- **`src/Graphics/Units/`** — composites built from multiple Components/Units: [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md), `TuningComponent`.

## Source files

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- `src/Core/Managers/GlobalScaleManager.h`
- `src/Core/Managers/GlobalScaleManager.cpp`
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.

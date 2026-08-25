# Components — module doc

## Related docs
- [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — the top-level reasoning for why `Components/`, `Configs/`, `Units/` are split at all; read that first, this file goes one level deeper into `Components/` specifically.
- The folder's box-model contract, extracted 2026-08-20: [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md).
- The folder's base-class spine (added 2026-07-05/06, now the architectural root of everything here): [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md), [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md), [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md), [`docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md`](docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" — the mechanical spec of how self-resolution, the bool convention, and `PanelComponent` subclassing work today.
- [`docs/conventions.md`](docs/conventions.md) → "Subclassing `PanelComponent`" — the concrete rules (`getContentTop()`, call `PanelComponent::resized()` last) referenced in the open question below.
- Sibling module docs: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md), [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md).

## Role
`src/Graphics/Components/` holds the primitive, single-purpose widgets — the smallest units of the graphics library that draw and behave on their own, as opposed to `Units/`, which composes several of these together.

## Design reasoning

**The folder is organized around a base-class spine.** Every widget here derives `BaseComponent` — directly, or via [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md); the slider and viewport families sit on sibling bases outside that hierarchy because of a JUCE diamond constraint. The reasoning, the composition-vs-base reversal that produced it, and the folder-mirrors-inheritance rule live in [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and `docs/conventions.md` → "Component family / base-class structure", and are not restated per file. The practical consequence: shared interaction and colour bookkeeping lives once, on `BaseInteractiveComponent`/[`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md), and only each widget's own `paint()` content is per-file.

**Colour is resolved fresh in `paint()`, never cached on mouse events.** Interactive widgets hold only a `pressed`/`hovering` flag pair; a private `resolveColor(ConfigKeys::StateColorType)` helper turns those into a colour on every `paint()` call. Mouse handlers set flags and call `repaint()`, nothing more. This is what makes a skin or command-triggered repaint pick up changed [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) values correctly **regardless of the widget's current hover state** — caching the resolved colour on the mouse event instead leaves a hovered widget showing its old palette until the pointer moves.

**Every component resolves its own config from a key, in its own constructor — this was tried the other way first, and reverted for a reason.** For a short period, a parent component resolved a child's config and handed it down already-resolved, instead of the child resolving its own key. This was dropped quickly: it reintroduced the exact bloat problem the key system was built to solve at the `Graphics/` level (see `src/Graphics/_module.md`) — one config responsible for producing another, producing another, until a single construction site became a large block of code with no clear way to tell which hardcoded value belonged to which child. Keeping each component's key-resolution local to itself — short, and reached only by reference — is what fixed that, for now. **This is flagged as a live risk, not a closed question**: the same shape of problem may reappear as components pick up more functionality and constructors accumulate more to resolve.

**Near-identical components are kept as separate files on purpose, and share a base only for behaviour proven identical.** [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)/[`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) and [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md)/[`BoxSliderVerticalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) stay fully separate types, so a programmer opening the file for the widget on screen finds exactly its own drawing code.

The mouse and colour bookkeeping is the part that *is* shared: `resolveColor()` was confirmed byte-for-byte identical across the interactive widgets and lifted onto the bases in the 2026-07-05 consolidation. So "what you see is what you edit" applies to each widget's `paint()` content — icon-drawing versus text-drawing — not to its interaction plumbing.

This is the single-functionality granularity principle (see the `_module.md` one level up, and `conventions.md`'s primary-function-first naming rule): **split by what the widget is, share by behaviour that is provably the same.**

**Inheritance and composition are different axes here, not competing choices.** Every widget — [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md), its [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) subclass, and every `Units/` composite — derives `BaseComponent`. Inheritance is how a widget acquires that shared spine, and how `PanelComponent` exposes an extension point (`getContentTop()`, plus the call-`resized()`-last rule). Composition is how a Unit assembles several such widgets. A widget both *is* a `BaseComponent` and *composes* `BaseComponent`s, so subclassing `PanelComponent` follows a settled convention rather than sitting in tension with `Units/`.

**Duplicated code is fine to diverge in specifics; the public interface across the pair is what should stay in sync.** `BoxSliderHorizontalComponent` and `BoxSliderVerticalComponent` differ in one real way today: horizontal leaves its value range to the caller ("horizontal sliders vary — zoom, slope, ..."), vertical hardcodes `setRange(0.0, 1.0, ...)` because nothing built so far has needed a vertical slider representing anything but a normalized quantity. That's an accepted, currently-correct asymmetry, not a bug — but the stated priority going forward is that the two components' *interfaces* (constructor shape, public methods, config field set) should stay aligned as siblings even as internal specifics like this one reasonably differ, rather than the pair silently drifting apart the way `ButtonTextComponent`/`ButtonIconComponent` are allowed to.

## History & evolution

This folder's own reasoning is largely covered by [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md)
(the abandoned `BaseUIComponent` taxonomy and the percentage-layout era) and by
[`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md)
(the base hierarchy in detail). What belongs at folder level is the structural sequence:

**Widgets were subclassed from `PanelComponent` from 2025 onward, because JUCE is inheritance-native.**
Reuse then started arriving by composition as `Units/` grew, and the mixed period became — in the
developer's words — "a bit of a mixed mess": no rule said which mechanism applied when.

**The 2026-07-05 consolidation settled it** by unifying every widget onto one base hierarchy.
Composition-only reuse was formally proposed at that point and **rejected**, because three cross-cutting
needs each require a single home; the argument is recorded in `BaseComponent.md`. The same pass lifted the
byte-for-byte-identical `resolveColor()` plumbing off the individual widgets and onto
`BaseInteractiveComponent`/`BaseInteractiveSliderComponent`.

**The colour-resolution model changed a day earlier, on 2026-07-04** (`docs_old/plans/2026-07-04_state-color-config-refactor.md`
Phase 3.2 — that plan is finished and has since moved to `docs_old/`). `ButtonTextComponent`, `ButtonIconComponent`, [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md)
and [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md)
dropped their cached `current*` colour members for the flag-pair-plus-`resolveColor()` shape that
[`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)
already used — the change that makes live re-skinning correct under hover, described above.

**On 2026-07-06 the flat folder was split into subfolders** mirroring the inheritance branches
(`General/`, `Interactive/`, `InteractiveSlider/`, `Viewport/`), with the base classes left at the root —
four of them at the time, five since the extraction below. That split is also the origin of a documentation
lesson: it silently broke 22 links in this doc tree and left the mirror flat for roughly three weeks, since
nothing in the build surfaces a stale doc path.

**On 2026-08-20 the box model was extracted to [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md)**,
a fifth root-level class and the first one here that is not a `juce::Component` at all. The three base
classes had each re-declared the four box-model getters, because the JUCE diamond constraint (a `Slider`
or `Viewport` subclass cannot also derive a `Component`-rooted base) rules out one shared ancestor —
so the maths had no single home, and `layoutRow()` could not accept a slider or a viewport as a row
member. `LayoutParticipant` sidesteps the diamond by not deriving `juce::Component`, reaching the two
`Component` methods the maths needs through a virtual `asComponent()` hop. Nothing about the box model
itself changed; what changed is which classes can participate in it. The rejected alternatives, and why
the class carries implementation rather than being a pure interface, are in its own doc.

## Open questions / friction with Plugin-vision

> **Read the input/behaviour hardcodes across this folder as one deferred item, not several.** Hardcoded
> font sizes (below), [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md)'s
> `scrollAmount` and mouse-wheel-to-horizontal remap, and the missing Ctrl-modifier support on
> [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md)
> are each individually tolerable today, on purpose. The plan is to let them accumulate until enough is
> known about the project's accessibility and input-device needs, then design one consistent set of
> behavioural rules and apply it everywhere in a single pass. Each doc still flags its own specific gap so
> it isn't lost — but **"fix this file" is not the expected next action for any of them in isolation.**

- **Label/icon font size was hardcoded across five widgets. Four were fixed 2026-07-26; the fifth
  remains.** This was the concrete motivating case for `docs/conventions.md`'s **"Standardized behavioral
  config fields"** convention, and it was closed the way that convention prescribes — the same field
  name, getter shape and semantics added to every affected config in **one pass**, rather than one file
  at a time.
  - **✅ Fixed.** `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig` and
    `TextLabelDraggableConfig` each gained an `int textHeight` field, positioned directly after `font`
    to match [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md)
    and [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md),
    which already did this correctly and were the reference examples generalized outward from. All four
    `paint()` methods now read `config.getTextHeight()`. The authored values are the literals that were
    there before (`14` for the three, `18` for the draggable label), so nothing rendered changed —
    26/26 screenshot baselines stayed at 0.00%.
  - **✅ Fixed separately, and differently — [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md)
    had the inverse problem.** [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md)
    already carried `textHeight`, but `paint()` never used it for font size — it sized the title from
    `getHeaderHeight()`, leaving the field to affect only the `drawText()` box. Adding a field could not
    fix that, so it was ruled on rather than swept up: the field became a **ratio** (`textHeightRatio`,
    a `float` multiplying the header's own height), authored at `1.0` to reproduce the existing
    rendering. **A header's font is derived from a dimension its config already owns, which a button's is
    not** — so it is a genuinely different concept and keeps a different name, rather than one name
    meaning pixels in four places and a fraction in a fifth. See `HeaderConfig.md`.
- **No settled pattern for "drag to change a value": `BoxSliderHorizontalComponent` wraps `juce::Slider`, `TextLabelDraggableComponent` reimplements drag from scratch.** Both are "drag the mouse to change a bound value" widgets, but `BoxSliderHorizontalComponent` subclasses `juce::Slider` and reuses its value-range/drag machinery (overriding `mouseDown`/`mouseDrag` only to read modifier keys live), while `TextLabelDraggableComponent` subclasses plain `juce::Component` and reimplements the entire drag gesture itself (`dragStartY`/`dragStartValue` bookkeeping, manual `RangedAudioParameter` calls). **Confirmed as unintentional**: the two were written at different phases with no shared pattern ever established for this category of widget, not a considered split based on their different needs (e.g. decimal-place value display, default-value double-click reset). Worth deciding on one approach — or documenting when each applies — the next time a new drag-to-edit widget is added.

## A second not-a-Component contract (2026-08-25)

[`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) is no longer alone in its
shape. [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) is a contract carrying behaviour, deriving no
`juce::Component`, reached through a virtual accessor, that families rooted in different JUCE classes
opt into independently — and it exists for the same reason: the widgets that raise the parameter popup
descend from `juce::Slider` and `juce::Component` and cannot share a branch.

**Neither takes a `Base` prefix.** `Base` marks shared scaffolding *under* `BaseComponent`; these are
contracts, and the distinction is now load-bearing rather than incidental, because there are two of
them to be consistent about.

Both are abstract bases rather than pure interfaces, and for the same reason: helpers built on the
getters belong in one place, or each family reimplements them and they drift.

## Keyboard focus arrived here, and late (2026-08-25)

Until [`docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md`](docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md) there was **no component in the plugin that
accepted a keystroke** — nothing called `setWantsKeyboardFocus`, and this folder's own deferred list
carried keyboard focus as a future item. The first field to want it is therefore the one that set the
precedent every later focusable component copies, and three parts of that precedent are worth having
here rather than only in one component's doc:

- **Focus is per-component.** A component that needs keys asks for them and takes focus itself. The
  rejected alternative was an editor-level key listener routing keystrokes to whoever should have
  them, which fights the framework and breaks the "whoever has focus handles keys" rule the planned
  keyboard-navigation design is built on.
- **Focus is returned by hiding, not by destruction.** The component captures whatever held focus when
  it became visible and hands it back when it becomes invisible. Doing it from a destructor was
  rejected: the component being reached for may be the one currently being torn down.
- **Key capture inside a DAW is best-effort.** Hosts may swallow keystrokes for their own shortcuts
  before the plugin sees them. This is now a live, user-visible failure mode rather than a note about
  the future.

**Nothing places a focusable component yet**, so none of the above has been exercised against a real
window — the automated suites cannot grant focus, because a headless render has no peer. That gap is
stated in the component's own doc and is the first thing its first consumer has to check.

## Reference

**Base classes** (directly in `Components/`, no config of their own): [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md), `BaseInteractiveComponent`, `BaseInteractiveSliderComponent`, [`BaseViewportComponent`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md), [`docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md`](docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md) — see their own docs. Alongside them sits [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md), which is **not** a base class in the same sense: it derives no `juce::Component`, and the three `Base*` classes that carry the box model implement it rather than inherit from each other.

**Concrete widgets**, grouped into subfolders that mirror the inheritance branch (`General/`, `Interactive/`, `InteractiveSlider/`, `Viewport/`): `PanelComponent`, `HeaderComponent`, `TextLabelStaticComponent` (General); `ButtonTextComponent`, `ButtonIconComponent`, `TextLabelDraggableComponent`, `MenuDropdownComponent`, `MenuItemComponent` (Interactive); `BoxSliderHorizontalComponent`, `BoxSliderVerticalComponent` (InteractiveSlider); `ViewportHorizontalComponent` (Viewport). Each pairs 1:1 with a config type in `src/Graphics/Configs/Components/`.

## Source files

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/BaseTextEditorComponent.h`](src/Graphics/Components/BaseTextEditorComponent.h)
- [`src/Graphics/Components/TextEditor/TextEntryComponent.h`](src/Graphics/Components/TextEditor/TextEntryComponent.h)
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Components/ParameterEditable.cpp`](src/Graphics/Components/ParameterEditable.cpp)
- [`src/Graphics/Components/BaseViewportComponent.cpp`](src/Graphics/Components/BaseViewportComponent.cpp)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Components/LayoutParticipant.cpp`](src/Graphics/Components/LayoutParticipant.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)

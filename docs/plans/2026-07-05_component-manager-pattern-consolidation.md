# Component & Manager Pattern Consolidation

Grilled 2026-07-05 (full-document session, all four chapters resolved in one pass). This revision
replaces the original draft's Chapter 1 (which had proposed composition) — grilling surfaced a
better-grounded reason to go the other way, and that reversal reshaped everything downstream of it.
Read the "What changed during grilling" note below once, then treat everything after it as the
settled, implementation-ready architecture.

**What changed during grilling.** The original draft asked "should `PanelComponent` retire
subclassing in favor of composition?" and recommended composition. Mid-interview the developer
pushed back with a concrete reason: several cross-cutting needs are coming regardless of the
`PanelComponent`/`Units` question specifically — per-instance keyboard-focus/accessibility
identification, a uniform "is this resizable" query, and default-size-from-config for `Units` — and
all three need exactly *one* place to live, which argues for a shared base class, not composition.
That reasoning held up under further questioning and is what this plan now builds around. Two
new families of open questions fell out of following it to a concrete shape: how far a shared base
class can reach given JUCE's own inheritance constraints (resolved: two sibling base classes, not
one, because C++ can't cleanly multiple-inherit two different `Component`-rooted branches — see
`docs/lessons.md` 2026-07-05), and how much of the not-yet-designed `resizable`/distribution-algorithm
work to fold in now (resolved: attempt it this sprint, but explicitly allowed to carry into the next
plan as that plan's leading item).

**New conventions this session settled** (already written into `docs/conventions.md`, summarized
here for convenience — don't treat this plan as the source of truth for them, `conventions.md` is):
- **Component family / base-class structure** — the `Base<Distinction><Type>` naming pattern, the
  `BaseComponent`/`BaseInteractiveComponent`/`BaseInteractiveSliderComponent` hierarchy, and the
  "folder mirrors inheritance, within `Components/` only" rule.
- **A base class exposes a query; it doesn't act on its own** — `isResizable()` is consulted by a
  parent's own layout code, not auto-applied by the base class itself. Same shape expected for
  `floating` later.
- **Prefer a shared value-object method over a shared base class when two families can't share
  one** — `StateColorConfig::getColor()` is the concrete example.
- **A Manager owns and vends; it never parses a file itself** — the `ColorManager`/`GraphicsImporter`
  split, now also named as the general rule `UserSettingsManager` was breaking.

---

## Status

**Fully grilled, ready for implementation.** Nothing below is still an open design question within
this plan's scope — remaining open items are explicitly named future work (see "Known issues /
what's next").

- **Last completed**: Chapter 5 (2026-07-06) — `BoxSliderVerticalComponent`/
  `BoxSliderHorizontalComponent` now derive `BaseInteractiveSliderComponent` (inserted between them
  and `juce::Slider`, not instead of it). Each `mouseDown` now chains to
  `BaseInteractiveSliderComponent::mouseDown(e)` instead of `juce::Slider::mouseDown(e)` directly;
  `mouseDrag` needed no change. Each `paint()` switched from manually resolving `.getBase()` on raw
  `StateColorConfig` lookups to `resolveColor(config.getXxxKey())`, gaining the same opt-in
  hover/select behavior `TextLabelDraggableComponent` got in Chapter 4. Confirmed `HarmonicEditor.cpp`
  compiles unchanged against the new base, as the plan expected.
  **Found and fixed one real gap along the way** (mechanical, not a new design question): unlike
  `BaseComponent`/`BaseViewportComponent`, `BaseInteractiveSliderComponent` never actually declared
  the `isResizable()` pure virtual — a Chapter-1 oversight. Added
  `[[nodiscard]] virtual bool isResizable() const = 0;` to `BaseInteractiveSliderComponent.h`, then
  both box sliders override it from their existing config field, same as every other migrated
  component.
  **Verified**: `python scripts/run_screenshot_tests.py --details` built `Addictive_Tests` cleanly
  with no new warnings and all 24 existing screenshot baselines pass at 0.00% differing.
- **Next**: Chapter 6 (`isResizable()` rollout confirmation + first attempt at the space-distribution
  mechanism — explicitly allowed to land partial).
- **Drift/blockers**: None.

---

## Files to be touched

**New files:**
- `src/Graphics/Components/BaseComponent.h`/`.cpp`
- `src/Graphics/Components/BaseInteractiveComponent.h`/`.cpp`
- `src/Graphics/Components/BaseInteractiveSliderComponent.h`/`.cpp`
- `src/Graphics/Components/BaseViewportComponent.h`/`.cpp` — **not originally scoped**; added during
  Chapter 3 when `ViewportHorizontalComponent : public BaseComponent` turned out to hit the exact
  same `juce::Component`-diamond problem `BaseInteractiveSliderComponent` was built to avoid, just via
  `juce::Viewport` instead of `juce::Slider` (confirmed directly against `juce_Viewport.h:53`; see
  `docs/lessons.md`). A third standalone sibling base, decided with the developer rather than guessed.
- `src/Core/Importers/UserSettingsImporter.h`/`.cpp`

**Moved (folder reorganization, `Components/` only — see conventions.md):**
- → `src/Graphics/Components/General/`: `PanelComponent`, `HeaderComponent`,
  `TextLabelStaticComponent`
- → `src/Graphics/Components/Interactive/`: `ButtonTextComponent`, `ButtonIconComponent`,
  `MenuItemComponent`, `MenuDropdownComponent`, `TextLabelDraggableComponent`
- → `src/Graphics/Components/InteractiveSlider/`: `BoxSliderVerticalComponent`,
  `BoxSliderHorizontalComponent`
- → `src/Graphics/Components/Viewport/`: `ViewportHorizontalComponent` — moved here in Chapter 3,
  not Chapter 2, once `BaseViewportComponent` was decided (originally landed in `General/` per this
  plan's original Chapter 2 text, which assumed it would end up a plain `BaseComponent` descendant).
- `src/Core/Settings/UserSettingsManager.h`/`.cpp` → `src/Core/Managers/UserSettingsManager.h`/`.cpp`
  (and trimmed, see Chapter 6)

**Modified in place (base class swap + logic changes):**
- `src/Graphics/Configs/Shared/StateColorConfig.h` — new `getColor(std::optional<State>)` method.
- All 11 files listed above under "Moved" — base class declaration changes.
- `src/Generators/OvertoneGenerator/OvertoneComponent.h`/`.cpp` — no structural change (still
  subclasses `PanelComponent`), but confirm it still compiles against the new hierarchy.
- `src/Tests/UnitTests/UserSettingsManagerTests.cpp` — call site update (Importer, not Manager).
- **Every file that `#include`s a moved header** — mechanical include-path fixups, not enumerated
  here individually (`PluginEditor.cpp`, `HarmonicEditor.cpp`/`.h`, `TuningComponent.h`,
  `PresetBrowserComponent.h`, `ScreenshotTestRunner.cpp`, and the moved files' own siblings). A
  project-wide search for each old include path is the mechanical way to catch all of these.

**Not touched by this plan (deliberately deferred — see Known issues):**
- `src/Graphics/Units/` and `BaseUnit` — carved out entirely, immediate follow-up plan.
- The layout space-distribution algorithm — attempted in Chapter 5 below, explicitly allowed to be
  incomplete; whatever's left becomes the next plan's leading item regardless.
- `docs/structure.md` — updated at each restpoint as files actually move/get created, per the normal
  workflow, not edited speculatively now.

---

## 1. The new base-class hierarchy

**Verified against the pinned `lib/JUCE` source (JUCE 8) before implementation started.** Every claim
this chapter's design rests on was checked directly, not assumed: `Slider`/`Component`'s non-virtual
inheritance (`juce_Slider.h:108`, `juce_Component.h:44` — confirming the multiple-inheritance
diamond in `docs/lessons.md`'s 2026-07-05 entry is real, not theoretical); `mouseDown`/`mouseUp`/
`mouseEnter`/`mouseExit` are declared `virtual` at `juce_MouseListener.h:80-137` and overridden down
the chain (`juce_Component.h:1730-1787`), confirming `override final` on `BaseInteractiveComponent`
and further `override` on `BaseInteractiveSliderComponent`'s descendants is legal; `Slider`'s
`paint`/`mouseDown`/`mouseUp`/`mouseDrag`/`mouseEnter`/`mouseExit` are still tagged `/** @internal */`
at `juce_Slider.h:990-1020`, matching B.10's citation; `enableUnboundedMouseMovement`
(`juce_MouseInputSource.h:225`) and its use in `Slider`'s own drag handler (`juce_Slider.cpp:848`)
are confirmed exactly as B.4 cites; `Slider` overrides `createAccessibilityHandler()`
(`juce_Slider.h:1024`), confirming the box sliders keep real JUCE-native accessibility independent of
whatever `BaseComponent` eventually does; `PanelConfig::isResizable()` exists exactly as Chapter 3
assumes (`PanelConfig.h:75`); and the project builds against C++20 (`CMakeLists.txt:5`), so
`std::optional`/`override`/`final` need no toolchain check.

Three new classes, all in `src/Graphics/Components/` directly (base classes live at the `Components/`
root per the folder-mirrors-inheritance rule):

```cpp
// BaseComponent.h
class BaseComponent : public juce::Component
{
public:
    // Forwards to the concrete component's own config field (every config already has
    // isResizable() via the existing `resizable` flag). A parent's own resized() consults this —
    // the base class never uses it to touch its own bounds. See conventions.md.
    [[nodiscard]] virtual bool isResizable() const = 0;

    // Keyboard-focus/accessibility identification: deliberately NOT implemented yet. Working
    // assumption is JUCE's own accessibility API (setWantsKeyboardFocus + an AccessibilityHandler
    // each component names), per plugin-vision.md §14 — but flagged open in
    // future-architecture-snapshot.md rather than locked, since inheritance makes this cheap to
    // revisit later without a wider refactor.
};
```

```cpp
// BaseInteractiveComponent.h
class BaseInteractiveComponent : public BaseComponent
{
public:
    std::function<void()> onClick;

    void mouseDown(const juce::MouseEvent&) override final { pressed = true; repaint(); }
    void mouseUp(const juce::MouseEvent&) override final
    {
        pressed = false;
        if (onClick) onClick();
        repaint();
    }
    void mouseEnter(const juce::MouseEvent&) override final { hovering = true; repaint(); }
    void mouseExit(const juce::MouseEvent&)  override final { hovering = false; repaint(); }

protected:
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const
    {
        if (pressed)  return StateColorConfig::State::Select;
        if (hovering) return StateColorConfig::State::Hover;
        return std::nullopt;
    }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const
    {
        return ConfigFactory::getInstance().getStateColorConfig(key).getColor(currentState());
    }

private:
    bool hovering = false;
    bool pressed = false;
};
```

```cpp
// BaseInteractiveSliderComponent.h
class BaseInteractiveSliderComponent : public juce::Slider
{
public:
    void mouseDown(const juce::MouseEvent& e) override { juce::Slider::mouseDown(e); pressed = true; repaint(); }
    void mouseUp(const juce::MouseEvent& e)   override { juce::Slider::mouseUp(e);   pressed = false; repaint(); }
    void mouseEnter(const juce::MouseEvent& e) override final { juce::Slider::mouseEnter(e); hovering = true; repaint(); }
    void mouseExit(const juce::MouseEvent& e)  override final { juce::Slider::mouseExit(e);  hovering = false; repaint(); }

protected:
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const
    {
        if (pressed)  return StateColorConfig::State::Select;
        if (hovering) return StateColorConfig::State::Hover;
        return std::nullopt;
    }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const
    {
        return ConfigFactory::getInstance().getStateColorConfig(key).getColor(currentState());
    }

private:
    bool hovering = false;
    bool pressed = false;
};
```

Note `mouseDown`/`mouseUp` on `BaseInteractiveSliderComponent` are **not** `final` (unlike
`BaseInteractiveComponent`'s) — `BoxSliderVertical`/`HorizontalComponent` still need to override
both to add their own drag-start-capture/value-update logic, chaining to the base first (see
Chapter 5) — mirroring exactly how they already chain to `juce::Slider::mouseDown` today, just with
one more link in the chain. `BaseInteractiveComponent`'s four handlers *are* `final` because none of
its four concrete descendants need to add anything beyond what's already there (confirmed directly:
`mouseDown`/`mouseEnter`/`mouseExit` are already byte-for-byte identical across all four, and
`mouseUp`'s only variation — `onClick()` vs. `MenuDropdownComponent`'s `toggle()` — collapses once
`onClick` moves onto the base, per Chapter 3).

- [x] Create `BaseComponent.h`/`.cpp` as sketched above.
- [x] Create `BaseInteractiveComponent.h`/`.cpp` as sketched above (needs
  `Graphics/Configs/ConfigFactory.h`, `Graphics/Configs/Shared/StateColorConfig.h`,
  `Graphics/Configs/ConfigKeys.h`).
- [x] Create `BaseInteractiveSliderComponent.h`/`.cpp` similarly.
- [x] Add `StateColorConfig::getColor(std::optional<State> state) const -> juce::Colour` to
  `StateColorConfig.h`, folding in the `ColorManager::getInstance().get(...)` wrapping that today's
  four duplicated `resolveColor()` implementations do by hand. Existing `getBase()`/`getHover()`/
  `getSelect()` getters can stay (still useful for non-interactive callers that want a raw
  `ColorManager::Type` without going through an interaction state) — `getColor()` is additive, not
  a replacement for them.

---

## 2. Folder reorganization

Mechanical, but real: `Components/` splits into a `General/`/`Interactive/`/`InteractiveSlider/`
layout mirroring the new inheritance tree (per the folder-mirrors-inheritance convention just
recorded in `conventions.md`). Do this **before** Chapters 3–5 touch each file's base class, so the
base-class-swap diffs land on files already at their final path rather than being tangled with a
simultaneous move.

- [x] Create `src/Graphics/Components/General/`, `Interactive/`, `InteractiveSlider/`.
- [x] Move the 11 files listed in "Files to be touched" into their matching subfolder (`git mv`, so
  history follows).
- [x] Sweep every `#include "Graphics/Components/<Name>.h"` across `src/` and update to the new
  subfolder path. Do this file-by-file rather than a blind find/replace — a few of these files
  `#include` each other (e.g. `PanelComponent.h` includes `ButtonTextComponent.h` and
  `HeaderComponent.h`, which will now cross the `General/`→`Interactive/` folder boundary).

---

## 3. Migrate `PanelComponent` and its siblings onto `BaseComponent`

`PanelComponent`, `HeaderComponent`, `TextLabelStaticComponent`, and `ViewportHorizontalComponent`
don't need hover/press-driven color resolution — they're the components confirmed *not* to be part
of the interactive family — so they derive from plain `BaseComponent`, gaining only the
`isResizable()` contract.

**Deviation found during implementation**: `ViewportHorizontalComponent` derives `juce::Viewport`,
not `juce::Component` directly — and `juce::Viewport : public Component` non-virtually
(`juce_Viewport.h:53`), so it hits the identical multiple-inheritance diamond `BaseInteractiveSliderComponent`
was built to avoid for `juce::Slider`. Raised with the developer rather than assumed; resolved by
adding a third standalone sibling base, `BaseViewportComponent : public juce::Viewport` (own
`isResizable()` contract, no shared behavior with `BaseComponent`'s other descendants), and giving it
its own `Components/Viewport/` folder per the folder-mirrors-inheritance convention (a family of one
still gets its own folder, matching every other branch). `docs/conventions.md` and `docs/structure.md`
updated to record this as a known branch, not just a one-off exception.

- [x] `PanelComponent : public BaseComponent` (was `public juce::Component`). Override
  `isResizable()` to return `config.isResizable()` (already a field on `PanelConfig`).
  `OvertoneComponent`'s existing subclass relationship to `PanelComponent` is unaffected (confirmed:
  it derives `PanelComponent` + `juce::AudioProcessorValueTreeState::Listener`, no Component-diamond risk).
- [x] `HeaderComponent`, `TextLabelStaticComponent` — same pattern (plain `BaseComponent`).
  `ViewportHorizontalComponent : public BaseViewportComponent` instead (see deviation above), still
  each overriding `isResizable()` from their own already-existing config field.

---

## 4. Migrate the four `resolveColor()` components + `TextLabelDraggableComponent`

This is the chapter that actually deletes the duplication the original plan set out to fix — and,
as a side effect, gives `TextLabelDraggableComponent` the hover feedback
`future-architecture-snapshot.md` already flagged as "a planned addition, not a deliberate
omission."

- [x] `ButtonTextComponent`, `ButtonIconComponent`, `MenuItemComponent` : public
  `BaseInteractiveComponent` (was `public juce::Component`). Delete each one's own `resolveColor()`,
  `currentState()`, private `State` enum, `hovering`/`pressed` fields, `onClick` member, and all four
  mouse-event overrides — all now inherited. Constructors keep assigning `onClick` externally exactly
  as callers do today (the member itself just now lives one class up).
- [x] `MenuDropdownComponent` — same, **plus**: replace its `mouseUp` override (which called
  `toggle()`) with wiring `onClick = [this]{ toggle(); };` in the constructor instead, so it also
  drops its own mouse-event overrides entirely.
- [x] `TextLabelDraggableComponent : public BaseInteractiveComponent` (was `public juce::Component`).

  **Resolved by grilling session (2026-07-06)**, replacing the "decide during implementation" note
  this bullet originally carried: `mouseDown`/`mouseUp`/`mouseEnter`/`mouseExit` stay untouched —
  this component does **not** override any of them, leaving `BaseInteractiveComponent`'s `final`
  versions to run as inherited (matching that class's own doc comment, which already described this
  design: "tracks its own dragging state separately rather than overriding these"). Concretely:
  - Drop the `dragStartY` member entirely. `mouseDrag` reads `e.getMouseDownPosition().y` instead
    (confirmed to exist at `juce_MouseEvent.h:220`) — no `mouseDown` override needed to capture it.
  - Add a local `bool dragging = false;` member. `mouseDrag`'s first call in a fresh gesture
    (`if (!dragging)`) captures `dragStartValue = parameter.getValue()` and calls
    `parameter.beginChangeGesture()`, then sets `dragging = true`. Every subsequent call in the same
    gesture just does the value-update math.
  - Wire `onClick = [this]{ parameter.endChangeGesture(); dragging = false; };` in the constructor —
    reusing the base's final `mouseUp` (which calls `onClick` unconditionally) as the "gesture ended"
    hook, the same trick this chapter already uses for `MenuDropdownComponent::toggle()`.
  - `mouseDoubleClick` is untouched by the base either way, so it keeps overriding it directly
    (reset-to-default logic unchanged).
  - **The Select-state mapping needs no new code.** The base's private `pressed` is already `true`
    for the entire mouseDown→mouseUp span — exactly the drag duration — since its final `mouseDown`/
    `mouseUp` still run automatically. This satisfies "map actively-dragged onto `Select`" for free.
  - Fold in, in the same rewritten `mouseDrag`: call `event.source.enableUnboundedMouseMovement(true)`
    on the first-call branch (disable it inside the `onClick` end-of-gesture callback) — fixes the
    confirmed, reachable bug where a full-range drag needs 2,000px of physical mouse travel (B.4) —
    and read `ModifierKeys::getCurrentModifiersRealtime().isCtrlDown()` for finer sensitivity,
    matching the box sliders' existing Ctrl-quarter-speed convention (a confirmed gap against
    `conventions.md`'s modifier-key rule, not a deliberate exception).
  - Its `paint()` switches from manually calling `ColorManager::getInstance().get(background.getBase())`
    etc. to `resolveColor(config.getBackgroundKey())` etc., so it actually benefits from hover/select
    if a config ever populates those roles (falls back to base exactly as today if not).
  - No edit needed to `BaseInteractiveComponent.h`'s doc comment — confirmed it already describes
    this design accurately. All of the above, plus the `ButtonText`/`ButtonIcon`/`MenuItem`/
    `MenuDropdown` migrations above, land in **one commit** (agreed during grilling — the bug fixes
    ride on the same rewritten `mouseDrag` body the base-class swap itself has to touch anyway).

---

## 5. Migrate the box sliders onto `BaseInteractiveSliderComponent`

This is a smaller change than it might first look: `BaseInteractiveSliderComponent` is inserted
**between** `juce::Slider` and the two box slider classes, not instead of `juce::Slider` — so
`HarmonicEditor.cpp`'s existing wiring (`onValueChange` with its sloped-value transform,
`onDragStart`/`onDragEnd` for scroll-pause, `getValue()`/`setValue()`, `setDoubleClickReturnValue()`)
keeps working completely unchanged, since all of that is still inherited `Slider` API further up the
same chain. Nothing about `HarmonicEditor.cpp` needs to change.

- [x] `BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent` : public
  `BaseInteractiveSliderComponent` (was `public juce::Slider`). Each keeps its own `mouseDown`/
  `mouseDrag` overrides (the actual drag-value math is unique per axis, and isn't part of what's
  being shared here), but `mouseDown` now chains to `BaseInteractiveSliderComponent::mouseDown(e)`
  instead of `juce::Slider::mouseDown(e)` directly (which itself still chains to
  `juce::Slider::mouseDown(e)` — see Chapter 1). Neither needs a `mouseDrag` change beyond this.
- [x] Each `paint()` switches from manually resolving `.getBase()` on each `StateColorConfig` to
  `resolveColor(config.getXxxKey())`, gaining the same opt-in hover/select behavior
  `TextLabelDraggableComponent` gets in Chapter 4.
- [x] Confirm `HarmonicEditor.cpp` compiles unchanged against the new base — this is a verification
  step, not expected to need edits. **Confirmed** — rebuilt clean with zero edits to that file.
- [x] **Found during implementation (mechanical fix, not a new design question)**:
  `BaseInteractiveSliderComponent` never actually declared the `isResizable()` pure virtual, unlike
  `BaseComponent`/`BaseViewportComponent` — a plain Chapter-1 oversight. Added
  `[[nodiscard]] virtual bool isResizable() const = 0;` to `BaseInteractiveSliderComponent.h`; both
  box sliders now override it from their existing config field like every other migrated component.

---

## 6. `isResizable()` rollout and a first attempt at the space-distribution mechanism

The query itself (`isResizable()` forwarding to each config) is being built now across every
migrated component in Chapters 3–5. What actually *consumes* the query — a parent redistributing
space among mixed resizable/non-resizable siblings — is a real layout-algorithm design question with
no concrete multi-sibling case in the codebase yet to design it against. Per the grilling session:
attempt it this sprint, but it's explicitly allowed to land partial — whatever's left becomes the
**next plan's leading item** regardless of how far this gets.

- [ ] Confirm every migrated component's config already exposes `isResizable()` (most already do via
  the existing `resizable` flag — `conventions.md`'s "Standardized behavioral config fields" section).
  Add it wherever a touched config is missing it.
- [ ] Attempt a first-cut shared layout-distribution helper (e.g. a free function or small static
  utility a parent's `resized()` can call, given an ordered list of children + which are resizable,
  to split remaining space) — no fixed shape prescribed here; this is genuinely open, per the
  grilling session's own conclusion that no real case exists yet to design it against.
- [ ] Whatever isn't finished here gets written up in this plan's own Known Issues below before this
  plan closes, so the next plan starts from a concrete "here's what exists, here's what's missing"
  rather than from zero.

---

## 7. `UserSettingsManager` / `UserSettingsImporter` split

- [ ] Create `src/Core/Importers/UserSettingsImporter.h`/`.cpp` — static method(s) only, mirroring
  `GraphicsImporter`'s shape:
  ```cpp
  class UserSettingsImporter
  {
  public:
      static bool load(const juce::File& file);   // parses JSON, on success calls
                                                    // UserSettingsManager::getInstance().setSettings(...)
  };
  ```
  `UserSettings` is small enough (currently one field, `oversamplingFactor`) that the Importer builds
  one local `UserSettings` value from the parsed JSON and hands it to the Manager in a single call,
  rather than per-field setters the way `GraphicsImporter` calls `ColorManager::set()` once per color
  (that per-key shape suits `ColorManager`'s many-entries map; `UserSettings` is one small struct, so
  one `setSettings()` call is the simpler match).
- [ ] Trim `UserSettingsManager` down to `getInstance()`, `getSettings()`, and a new
  `setSettings(const UserSettings&)` — delete its `load()` method and its `juce::JSON`/file-reading
  body entirely (that logic moves to the new Importer, verbatim in spirit).
- [ ] Move `UserSettingsManager.h`/`.cpp` to `src/Core/Managers/`. `UserSettings.h` stays in
  `src/Core/Settings/`.
- [ ] Update `src/Tests/UnitTests/UserSettingsManagerTests.cpp` (and any other call site) to call
  `UserSettingsImporter::load(file)` directly instead of `UserSettingsManager::getInstance().load(file)`.

---

## Known issues / what's next

- **The space-distribution algorithm (Chapter 6) may land partial.** Whatever's left when this plan
  closes becomes the leading item of the next plan, regardless of how far Chapter 6 gets — this was
  agreed going in, not a sign anything went wrong.
- **`Units`/`BaseUnit` migration is deliberately out of scope**, carved out entirely during grilling.
  Flagged as an **immediate follow-up plan** once this one closes: `BaseUnit : public BaseComponent`
  needs designing (default-size-from-config being its main job, per `TuningConfig`/
  `PresetBrowserConfig`'s already-inconsistent partial precedent — `PresetBrowserConfig` has `width`
  but no `height`; `TuningConfig` has neither), and `TuningComponent`/`PresetBrowserComponent` need
  migrating onto it, including deciding whether `Graphics/Units/` gets its own internal
  folder-mirrors-inheritance treatment or stays flat.
- **Keyboard-focus/accessibility identification on `BaseComponent`** is deferred and explicitly
  flagged as an open question in `docs/overviews/2026-07-04_future-architecture-snapshot.md` (not
  locked as "definitely JUCE's own accessibility API," just the working default) — revisit once any
  concrete keyboard-navigation work actually starts.
- **`BaseInteractiveSliderComponent` still overrides `juce::Slider` methods tagged `@internal`** (a
  pre-existing condition inherited from today's box sliders, per the research appendix's B.10) — not
  fixed by this plan, but now centralized on one class instead of duplicated across two, which makes
  it cheaper to fix later if ever wanted.
- **`MenuDropdownComponent`'s `OutsideClickWatcher` vs. `juce::CallOutBox`** — confirmed not a bug,
  no change made. Worth reaching for `CallOutBox` the next time a *new* dismiss-on-outside-click popup
  is built (the Effects Patcher's node-search menu is the likely next case).
- **Deliberately excluded, as in the original draft**: the dynamic-slot-collection pattern
  (OSC tab/modulator cards/patcher nodes) and the audio-thread real-time-safety findings
  (`OvertoneEngine::noteOn()`'s 1,024 string-keyed lookups, the unenforced `maxNotes` cap,
  `HarmonicEditor`'s `SafePointer` gap) — different categories of work, left for their own sessions.

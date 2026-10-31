# mod-2: Dynamic modulator strip

Makes the rack hold whatever the patch needs: an empty Init, a '+' card, removable cards and eight LFOs.

Design: `docs/plugin-vision.md` §4.5 "Dynamic modulators".

## Status

- **Finished** 2026-10-31; no active plan.
- Last completed: chapter 6.
- Next: nothing.
- Drift: `PanelComponent::getHeader()` became public so the rack can reroute a card's close button.
- Benchmark against the baseline:

| Case | CPU | Worst block | Baseline | Change |
|---|---|---|---|---|
| 1 voice, C2 held | 0.28% | 0.99% | 0.34% | -16.6% |
| 8 voices, C2-C3 chord held | 1.27% | 2.40% | 1.33% | -4.7% |
| 32 voices, C1-G3 chromatic held | 5.74% | 9.45% | 5.79% | -0.8% |
| 32 voices, fast run of 64 notes | 0.36% | 1.24% | 0.39% | -9.0% |
| 32 voices held, 8x oversampling | 5.65% | 8.65% | 5.91% | -4.5% |

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationTargets.h` | LFO targets. |
| `src/Modulation/ModulationRouter.h/.cpp` | LFO bindings, source gating. |
| `src/Core/Parameters/ParameterConfigs.h`, `ParameterRegistry.cpp` | Eight LFO rates. |
| `src/Core/Parameters/DomainStateConfigs.h` | LFO entries in a loop, the order entry. |
| `src/Core/Parameters/DomainStateRegistry.h/.cpp` | `hasEntryIn()`. |
| `src/Core/Presets/GlobalPresetTarget.h/.cpp`, `ScopePresetTarget.h/.cpp` | `onLoaded`. |
| `src/Modulation/Lfo/LfoOscillator.h/.cpp`, `LfoComponent.h/.cpp` | An instance number. |
| `src/Modulation/ModWheel/ModWheelComponent.h` | Comment no longer says always present. |
| `src/Modulation/ModulatorRoster.h/.cpp` | **New.** Which modulators the patch holds. |
| `src/Modulation/ModulatorRackComponent.h/.cpp` | **New.** The cards. |
| `src/Modulation/ModulatorAddCardComponent.h/.cpp` | **New.** The '+' card. |
| `src/Modulation/ModulationUiState.h/.cpp` | Present list, removal. |
| `src/Modulation/ModulationBarComponent.h/.cpp` | Rebuilds, scrolls. |
| `src/Modulation/Matrix/ModMatrixComponent.cpp`, `ModMatrixStripComponent.cpp`, `ModTargetPath.cpp` | Present list, LFO path. |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | Public dummy painter. |
| `src/Graphics/Components/Interactive/MenuNode.h`, `MenuListComponent.cpp` | Dimmed rows. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Close buttons, bar viewport. |
| `src/PluginProcessor.h/.cpp`, `src/PluginEditor.h/.cpp` | Own and wire all of it. |
| `src/Manual/ManualAnchors.h`, `res/manual/modulation.md`, `res/manual/mod-wheel.md`, `res/manual/lfo.md` | Add and remove documented. |
| `src/Tests/UnitTests/ModulationRouterTests.cpp`, `ModulationGestureTests.cpp`, `MenuNodeTests.cpp`, `EditorLayoutTests.cpp`, `LayoutLintTests.cpp`, `ManualCoverageTests.cpp`, `InitPresetTests.cpp` | Cases below; no new test file, the suite is at its cap of 59. |
| `docs/structure.md`, `docs/conventions.md`, `docs/human-documentation/` | Kept in sync. |

## Chapter 1: Eight LFOs

The LFO is the one pool mod-1 did not build, and everything after this treats all modulators alike.

- [x] Add to `ModulationTargets`:

```cpp
/** Where LFO 2 onward's numbers start; LFO 1 keeps its frozen block-5 pair. */
static constexpr int lfoTargetBase = 4096;

/** The stride between two LFOs. */
static constexpr int lfoTargetStride = 16;

enum LfoTargetOffset { lfoRateOffset = 0, lfoTimebaseOffset };

/** LFO `instance`'s value at `offset`: Lfo1_Rate + offset for instance 0, computed above that. */
[[nodiscard]] static constexpr ModTarget lfoTarget(int instance, int offset) noexcept;
```

- [x] Add `static juce::String lfoRateID(int instance)` to `ParameterConfigs.h`, returning `"lfo" + juce::String(instance + 1) + "Rate"`, so instance 0 is the existing ID.
- [x] In `ParameterRegistry.cpp`, wrap the LFO rate in a loop over `Constants::modulatorInstanceCap`, named `"LFO <n> Rate"`.
- [x] Add to `DomainStateConfigs.h` seven functions of the same shape: `lfoCurveID`, `lfoTimebaseID`, `lfoTriggerID`, `lfoDivisionID`, `lfoGridXID`, `lfoGridYID`, `lfoSnapID`, keeping the `lfo1*ID` statics that tests read.
- [x] Replace the seven LFO declarations at `DomainStateConfigs.h:979-991` with a loop over `modulatorInstanceCap` after the array, carrying the same kinds, ranges, defaults and `countsAsEdit` values.
- [x] Bind `lfoTarget(instance, lfoRateOffset)` and `lfoTarget(instance, lfoTimebaseOffset)` in the router for every instance, the entry's display name being `"LFO <n> Timebase"`.
- [x] `LfoOscillator`'s constructor becomes `LfoOscillator(ModulationRouter& router, DomainStateRegistry& domainState, int instance = 0)` and resolves through those functions.
- [x] `LfoComponent`'s constructor becomes `LfoComponent(ConfigKeys::LfoType key, int instance, ParameterRegistry& registry, DomainStateRegistry& domainState, DomainStateWatcher& watcher, FloatingLayerComponent& floatingLayer, ModulationUiState* modulation = nullptr)`.
- [x] It keeps `const int instance`, resolves every entry through the new functions, wires the rate to `lfoTarget(instance, lfoRateOffset)`, and titles the header, the navigation title and the pop-out `"LFO <n>"`.
- [x] In `PluginProcessor.h`, replace `lfoOscillator` with `std::array<std::unique_ptr<LfoOscillator>, Constants::modulatorInstanceCap> lfoOscillators;`, built and registered in the constructor body.
- [x] `getLfoOscillator()` becomes `getLfoOscillator(int instance = 0) const noexcept`.
- [x] In `ModTargetPath.cpp`, make the LFO 1 branch and a new branch for numbers from `lfoTargetBase` below `effectTargetBase` answer `{ { "Modulation" }, { lfo }, { stripParent(name, lfo) } }`, and bound the envelope branch at `lfoTargetBase`.
- [x] Test first in `ModulationRouterTests`: LFO 3's rate read reaches its own parameter, and two LFOs at different rates reach different values after the same render.
- [x] Commit.

## Chapter 2: The roster

Which modulators a patch holds has to be saved, headless and testable, and the audio thread has to skip the rest.

- [x] Add to `DomainStateConfigs.h`, declared under `ParameterScope::Modulation`:

```cpp
/** Which modulators the patch holds, as ModulationSourceId values in creation order; the amp envelope is never listed. */
static inline juce::String modulatorOrderID = "modulatorOrder";

/** Every LFO, every envelope and the wheel. */
static constexpr int modulatorOrderCapacity = 2 * Constants::modulatorInstanceCap + 1;
```

```cpp
{ ParameterScope::Modulation, modulatorOrderID, Kind::Int, modulatorOrderCapacity, 1, 0.0f, 31.0f, alwaysZero, 0 },
```

- [x] Add to `DomainStateRegistry`, using `findEntryNode()`:

```cpp
/** Whether `parentState` carries `handle`'s entry, which is how a state from before that entry existed is told apart. */
[[nodiscard]] bool hasEntryIn(const juce::ValueTree& parentState, Handle handle) const;
```

- [x] Run `python scripts/new_file.py` for `ModulatorRoster` in `src/Modulation/`, with this declaration:

```cpp
/**
    Which modulators the patch holds: the one writer of the order entry, and the one place a modulator is added or removed.

    Threading: message thread only, except seedLegacyOrder(), which runs wherever a load runs.

    Ownership & lifetime: holds all three references, which must outlive it.
*/
class ModulatorRoster
{
public:
    enum class Type { Lfo, Envelope, ModWheel };

    ModulatorRoster(ModulationRouter& router, ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** The modulators held, in creation order. */
    [[nodiscard]] std::vector<ModulationSourceId> getOrder() const;

    /** Whether `source` is held; the amp envelope always is. */
    [[nodiscard]] bool contains(ModulationSourceId source) const;

    /** How many of `type` are held. */
    [[nodiscard]] int countOf(Type type) const;

    /** Whether another `type` fits under its cap. */
    [[nodiscard]] bool canAdd(Type type) const;

    /** Adds `type` at its lowest free number with default settings; None at its cap. */
    ModulationSourceId add(Type type);

    /** Removes `source` and every assignment from it or onto its own values; the amp envelope is refused. */
    void remove(ModulationSourceId source);

    /** How many assignments remove() would take with it. */
    [[nodiscard]] int assignmentCount(ModulationSourceId source) const;

    /** Removes every assignment from, or onto the values of, a modulator not held. */
    void dropOrphans();

    /** Lists LFO 1 and the wheel when `state` was saved before the order entry existed. */
    void seedLegacyOrder(const juce::ValueTree& state);

    /** The order entry, for a surface watching it. */
    [[nodiscard]] DomainStateRegistry::Handle getOrderHandle() const noexcept { return orderEntry; }

    /** What `source` is called on a card. */
    [[nodiscard]] static juce::String nameOf(ModulationSourceId source);

    /** Which type `source` is; only meaningful for a listable source. */
    [[nodiscard]] static Type typeOf(ModulationSourceId source);

private:
    /** Every value `source` owns as a modulation target. */
    [[nodiscard]] static std::vector<ModTarget> ownTargets(ModulationSourceId source);

    /** Returns `source`'s parameters and entries to their defaults, leaving the wheel's own position alone. */
    void resetInstance(ModulationSourceId source);

    /** Removes every assignment from `source` and onto ownTargets(`source`). */
    void clearAssignments(ModulationSourceId source);

    ModulationRouter& router;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle orderEntry;
};
```

- [x] `add()` writes the element first and the count last, and `remove()` drops the count first then closes the gap, the order `appendAssignment()` and `removeAssignmentRaw()` use.
- [x] `clearAssignments()` repeats `removeAssignment()` on the first assignment from `source` until none remain, since its cascade can move indices, then calls `removeAllAssignmentsOn()` for each own target.
- [x] `resetInstance()` sets each owned parameter with `setValueNotifyingHost(getDefaultValue())` and calls `resetToDefault()` on each owned entry; the wheel owns only `modWheelCurveID`.
- [x] `nameOf()` answers `"LFO <n>"`, `"Env <n>"` or `"Mod Wheel"`.
- [x] Add `ModulatorRoster modulatorRoster;` directly below `modulationRouter` in `PluginProcessor.h`, and `ModulatorRoster& getModulatorRoster();`.
- [x] Add a constructor parameter `std::function<void(const juce::ValueTree&)> onLoaded = {}` to `ScopePresetTarget` and `GlobalPresetTarget`, called in `apply()` directly after the domain-state read.
- [x] Pass `[this](const juce::ValueTree& state) { modulatorRoster.seedLegacyOrder(state); }` to `globalPresetTarget`.
- [x] Pass a lambda calling `seedLegacyOrder(state)` then `dropOrphans()` to `modulationPresetTarget` at `PluginEditor.cpp:383`.
- [x] In `ModulationRouter`, resolve the order entry in the constructor and add this member, so a modulator nothing uses costs nothing:

```cpp
// Which sources advanceChunk() runs: every listed modulator and every assignment's source, true until the first rebuild.
std::array<bool, sourceSlotCount> sourceActive;
```

- [x] Fill `sourceActive` with true in the constructor, include the order entry's version in `beginBlock()`'s gate, and rebuild the array at the end of `refreshAssignments()` from both lists.
- [x] `advanceChunk()` skips an inactive slot; note events still reach every source.
- [x] Give any `ModulationRouterTests` fixture whose unassigned fake must advance an entry in the order list.
- [x] Test first in `ModulationRouterTests`: `add` takes the lowest free number and resets it, the cap refuses, `remove` takes assignments from it and onto its values, an unlisted unassigned source is not advanced, and a listed one is.
- [x] Test first in `InitPresetTests`: Init's order is empty, a state with no order entry loads LFO 1 and the wheel, and a dock preset without LFO 2 removes LFO 2's assignments and keeps the Amp Env's.
- [x] Commit.

## Chapter 3: Surfaces follow the roster

The bar, the matrix and the focus all assumed a fixed list.

- [x] `getSources()` becomes the full declared table: Amp Env, LFO 1..8, Mod Wheel, Env 1..8, built once in a loop, and its comment drops "static for this build".
- [x] Add to `ModulationUiState`:

```cpp
/** Lets getPresentSources() follow the patch; without one, every declared modulator counts as present. */
void setRoster(const ModulatorRoster* roster) noexcept;

/** The Amp Env, then every held modulator in creation order. */
[[nodiscard]] std::vector<SourceDescription> getPresentSources() const;

/** `source` left the patch: disarms it and moves focus to the Amp Env if either rested on it. */
void sourceRemoved(ModulationSourceId source);
```

- [x] Use `getPresentSources()` at `ModMatrixComponent.cpp:115`, `ModMatrixStripComponent.cpp:191` and in the bar.
- [x] Change `ModulationBarComponent` to hold its chips in a sideways viewport, since 18 chips at 84 px exceed the dock, with these members:

```cpp
/** Rebuilds the chips from the state's present list. */
void rebuild();

ModulationUiState& state;
std::unique_ptr<ViewportHorizontalComponent> viewport;
std::unique_ptr<juce::Component> chipRow;
```

- [x] The viewport fills `getContentBounds()`, takes `setScrollBarsShown(false, false, false, true)`, and `chipRow` is `jmax(getRequiredWidth(), viewport width)` wide.
- [x] `resized()` lays chips out in `chipRow`'s coordinates, and the header's "built once" note goes.
- [x] Add `ModulationBarViewportHorizontal` to `ConfigKeys`, registered as `ViewportHorizontalConfig(150.0f)`.
- [x] In `EditorLayoutTests`, remove the width half of the "chips fit the strip" case at lines 262-268 and keep the height half.
- [x] Test first in `ModulationGestureTests`: `sourceRemoved` disarms and refocuses, and `rebuild()` follows a roster with one LFO added.
- [x] Commit.

## Chapter 4: A dimmed menu row

The '+' menu has to show a type at its cap without letting it be chosen.

- [x] Add to `MenuNode`:

```cpp
/** Whether this entry can be chosen; a disabled one draws dimmed and ignores the pointer and the keyboard. */
bool enabled = true;
```

- [x] In `MenuListComponent`'s leaf branch, call `row->setEnabled(node.enabled)` and `row->setAlpha(node.enabled ? 1.0f : disabledRowAlpha)`, with file-scope `constexpr float disabledRowAlpha = 0.4f;`.
- [x] Return false from `chooseHighlighted()` for a disabled node.
- [x] Test first in `MenuNodeTests`: `chooseHighlighted()` on a disabled leaf dispatches nothing.
- [x] Commit.

## Chapter 5: The rack

This is what the user sees: cards that come and go, and the '+' card.

### Layout spec

All values are at the default window size; the rack scrolls sideways, so the minimum window only shortens what is visible.

| Element | Box | Margin | Padding | Font and size |
|---|---|---|---|---|
| Rack row | content of the rack's viewport, `Constants::modulatorRackInset - outline` from its edge | none | none | none |
| Cards | LFO 320×204, Env 357×204, Wheel 204×204, in creation order | none | their own | their own |
| Card gap | `Constants::modulatorRackInset` (5) | none | none | none |
| '+' card | 44×204 after the last card, one gap away, fully clickable | none | none | none |
| '+' square | 24×24 centred in the card (`getDummySquareSize()`), 1 px outline | none | 10 either side of the square | none |
| '+' glyph | arms of 6 from `getDummyPlusSize() / 2` | none | none | none |
| Menu | the picker's list, anchored on the square | shared | shared | shared |
| Close button | 20×20 at the header's right, pop-out left of it on the LFO | none | none | "X", `CloseButton` |

- [x] Add `static constexpr int modulatorAddCardWidth = 44;` to `Constants.h`.
- [x] In `ConfigFactory.cpp`, pass `CloseButton` as the first argument of `LfoHeader`, `ModWheelHeader` and `EnvelopeHeader`.
- [x] Add to `InsertSlotComponent`, moving `paintDummy()`'s drawing into it:

```cpp
/** Draws the empty state's square and "+" in `square`, for any surface that adds something. */
static void paintDummySquare(juce::Graphics& g, juce::Rectangle<int> square, const InsertSlotConfig& config);
```

- [x] Run `python scripts/new_file.py` for `ModulatorAddCardComponent` in `src/Modulation/`, with this declaration:

```cpp
/**
    The rack's last card: a painted "+" square that opens the list of modulator types.

    It takes the insert slot's dummy and picker keys, because it is that same pattern on another surface.
*/
class ModulatorAddCardComponent  : public BaseComponent
{
public:
    /** @param roster answers what can be added and does the adding; must outlive this. */
    explicit ModulatorAddCardComponent(ModulatorRoster& roster);

    /** Fires with what add() returned, once a type is chosen. */
    std::function<void(ModulationSourceId)> onAdded;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

    /** Opens the menu. */
    bool activate() override;

private:
    /** Opens the menu on the square, or hides it when it is open. */
    void openMenu();

    /** The square, centred in this card. */
    [[nodiscard]] juce::Rectangle<int> getSquareBounds() const;

    ModulatorRoster& roster;
    const InsertSlotConfig& config;
    std::unique_ptr<MenuListComponent> menu;
};
```

- [x] Its constructor sets `Role::Leaf`, `setTitle("Add Modulator")`, `ManualAnchor::set(*this, ManualAnchors::modulatorAdd)`, and takes `ConfigKeys::InsertSlotComponent`'s config.
- [x] Its menu's nodes are `LFO`, `Envelope` and `Mod Wheel`, with ids `lfo`, `env`, `wheel` and `enabled` from `canAdd()`.
- [x] Run `python scripts/new_file.py` for `ModulatorRackComponent` in `src/Modulation/`, with this declaration:

```cpp
/**
    The row of modulator cards inside the rack's viewport, rebuilt from the roster.

    Cards are built and destroyed on the order entry's watch rather than where a change is made, so a card's
    own close button can remove it without destroying itself mid-click, and a preset load takes the same path.
*/
class ModulatorRackComponent  : public BaseComponent
{
public:
    /** All six references must outlive this; the `floatingLayer` is declared before this for that reason. */
    ModulatorRackComponent(ModulatorRoster& roster, ParameterRegistry& registry, DomainStateRegistry& domainState,
                           DomainStateWatcher& watcher, FloatingLayerComponent& floatingLayer,
                           ModulationUiState& modulation);

    /** Drops this component's watch, which the watcher holds as a bare pointer. */
    ~ModulatorRackComponent() override;

    /** Tiles the cards and the '+' card from the inset. */
    void resized() override;

    /** The row's width, including the inset after the '+' card. */
    [[nodiscard]] int getRequiredWidth() const;

    /** The rack's inset, set by the editor because it depends on the rack panel's outline. */
    void setInset(int newInset);

    /** Makes the cards match the roster, firing onRosterChanged when anything moved. */
    void sync();

    /** The card showing `source`, or nullptr. */
    [[nodiscard]] PanelComponent* findCard(ModulationSourceId source) const;

    /** Fires after sync() changed the cards. */
    std::function<void()> onRosterChanged;

    /** Fires after a card the user just added exists, so the owner can scroll to it. */
    std::function<void(ModulationSourceId)> onCardAdded;

private:
    struct Card
    {
        ModulationSourceId source = ModulationSourceId::None;
        std::unique_ptr<PanelComponent> panel;
    };

    /** Builds `source`'s card and routes its close button to requestRemove(). */
    [[nodiscard]] std::unique_ptr<PanelComponent> makeCard(ModulationSourceId source);

    /** Removes `source`, asking first when it has assignments. */
    void requestRemove(ModulationSourceId source);

    ModulatorRoster& roster;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    FloatingLayerComponent& floatingLayer;
    ModulationUiState& modulation;

    std::vector<Card> cards;
    std::unique_ptr<ModulatorAddCardComponent> addCard;
    std::unique_ptr<ConfirmPopupComponent> removeConfirm;
    ModulationSourceId pendingAdded = ModulationSourceId::None;
    int inset = 0;
};
```

- [x] `makeCard()` builds `LfoComponent(ConfigKeys::Lfo, instance, ...)`, `AhdsrComponent(ConfigKeys::Envelope, AhdsrBinding::envelope(instance), ...)` or `ModWheelComponent(ConfigKeys::ModWheel, ...)`, and sets `getHeader()->onClose`, which is load-bearing because the default deletes the panel.
- [x] `sync()` calls `modulation.sourceRemoved()` for each card it destroys, reorders `cards` to match `getOrder()`, calls `resized()`, and fires `onCardAdded` when `pendingAdded` now has a card.
- [x] `requestRemove()` builds the popup with `ConfigKeys::ConfirmPopup`, message `"Remove " + name + " and its assignments?"` and confirm label `"Remove"`, shown with `showOver(*this)`, and removes at once when `assignmentCount()` is 0.
- [x] `resized()` walks `x` with `setTopLeftPosition(x, inset)` and `getBoundsInParent().getRight() + Constants::modulatorRackInset`, as `layoutModulatorDock()` does today.
- [x] Register the watch with divisor 1, and call `sync()` once in the constructor.
- [x] In `PluginEditor`, change `modulatorRackContent` to `std::unique_ptr<ModulatorRackComponent>` declared where `lfoCard` is, and remove `lfoCard`, `modWheelCard` and `envelopeCard`.
- [x] Build it after `floatingLayer`, moving the `setViewedComponent()` call at `PluginEditor.cpp:94` to directly after it, and call `modulationUiState->setRoster(&p.getModulatorRoster())` before the bar is built.
- [x] Set `onRosterChanged` to `modulationBar->rebuild()` then `layoutModulatorDock()`, and `onCardAdded` to scroll the viewport so the new card's right edge shows.
- [x] In `layoutModulatorDock()`, replace the card positioning with `setInset(inset)` and a size of `juce::jmax(modulatorRackContent->getRequiredWidth(), modulatorRackViewport->getWidth())` by the viewport's height.
- [x] Add `inline const juce::String modulatorAdd { "modulation.add" };` to `ManualAnchors.h`.
- [x] Add `## Add Modulator {#modulation.add}` to `res/manual/modulation.md`, and a removal sentence to the Beginner text of `lfo.md`, `mod-wheel.md` and `envelope.md`.
- [x] In `ManualCoverageTests` and `LayoutLintTests`, add one of each type to the roster before building the editor, so the cards are in the live tree.
- [x] Test first in `ModulationGestureTests`: `sync()` builds a card for an added modulator, destroys it after removal, and a card's close with assignments opens the popup rather than removing.
- [x] Commit.

## Chapter 6: Closing out

The docs and the audio cost are checked last, against the finished system.

- [x] Update `ModWheelComponent.h`'s comment, which still says "Always present", and the editor's rack comments.
- [x] Add to `docs/conventions.md`: a modulator is added and removed only through `ModulatorRoster`.
- [x] Update `docs/structure.md` for the three new pairs, and append design notes to `docs/human-documentation/` for each.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Run all unit tests behind the rule 6 banner, `LayoutLintTests` included.
- [x] Run `python scripts/run_null_tests.py tests/audio/modulation_tests.json --index 1` and `--index 3` behind the rule 6 banner, the two cases with baselines, which must render unchanged through the legacy seed.
- [x] Run `python scripts/run_benchmark.py --compare` behind the rule 6 banner, and write its table into this plan's Status.
- [x] Tick this plan's boxes, set Status to finished, and commit.

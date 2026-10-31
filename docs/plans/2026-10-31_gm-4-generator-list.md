# gm-4: Generator list

⛔ Do not start until gm-3 is finished; order: gm-1 to gm-12.

Makes the OSC tab a scrolling list of generators with a '+' slot, an inline picker, and removal.

Design: `docs/plugin-vision.md` §4.1 and §4.2 "Demo slice".

## Status

- **Finished** 2026-10-31.
- Last completed: chapter 4.
- Next: nothing in this plan.
- Drift: Amp Env is 22 tall with a 4 gap to match Mute's size, the '+' slot uses `ConfirmPopupButton`, children take a trailing `generator = 0`, insert previews gained a `generator` argument, and `MusicalScaleComponent` stays shared by every generator.
- Screenshot: `OvertoneComponent` baseline approved for the new title and Amp Env; at its 221 px test height the level group overlaps the toggles, as it did before, while the shipping height is the fixed 400.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/OvertoneComponent.h/.cpp` | Takes `int generator`, header menu entry. |
| `src/Generate/Overtone/TuningPanelComponent.h/.cpp`, `Units/*`, `Inserts/HarmonicChainState.h/.cpp` | Take `int generator`. |
| `src/Graphics/Units/TuningComponent.h/.cpp`, `OutputSectionComponent.h/.cpp` | Take `int generator`; output module gains Amp Env. |
| `src/Generate/GeneratorListComponent.h/.cpp` | New: stacks generators and the '+' slot. |
| `src/Generate/GeneratorAddSlotComponent.h/.cpp` | New: '+' and the inline picker. |
| `src/Core/Presets/ScopePresetTarget.h/.cpp` | Id mapping, so one preset loads into any generator. |
| `src/PluginEditor.h/.cpp` | Replaces `testGenerator`. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Keys. |
| `res/manual/` | Add Generator, Remove Generator, Amp Env. |
| `src/Tests/UnitTests/PresetSerializerTests.cpp`, `EditorLayoutTests.cpp`, `ManualCoverageTests.cpp` | Follow. |

## Layout spec

Sizes at 1300 × 700, tab area 321 tall; the viewport scrolls and the scroll bar stays an overlay.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Generator | width as today, authored height as today | 5 top and bottom, 5 between | panel | header font | "Overtone 1" |
| '+' slot | full generator width × 48 | 5 above | 4 | 12 | "+" centred |
| Picker | one row 24 tall replacing '+' | none | 4 | 12 | "Overtone" |
| Amp Env toggle | module width less 8 × 18, third toggle row | 2 above | 4 | as Mute | "Amp Env" |

- Budget at the minimum size: one generator holds `generatorMinHeight` and the viewport scrolls, so the list needs no extra room.
- Output module budget: the 18 + 2 for Amp Env comes from the slack gap between its group and toggles, which must stay at least 4 at `generatorMinHeight`; if it does not, the group's knob drops 4 px.

## Chapter 1: Index everything

Each control must edit its own generator.

- [x] Add a leading `int generator` to the `OvertoneComponent` constructor and pass it to each child that reads a name; the single `Oscillator1`-era reads are in `TuningComponent.cpp`, `OutputSectionComponent.cpp`, `HarmonicEditor.cpp`, `EffectsStripComponent.cpp`, `WaveformComputedViewComponent.cpp`, `InsertSlotComponent.cpp`, `HarmonicGlobalsComponent.cpp`, `HarmonicChainState.cpp` and `OvertoneComponent.cpp`.
- [x] Route every `ModTarget::Osc1_*` and insert-target read in those files through `ModulationTargets::generatorTarget(generator, ...)`.
- [x] Change `OvertoneComponent`'s header title to `"Overtone " + String(generator + 1)`.
- [x] Add the Amp Env toggle to `OutputSectionComponent` as a domain-state toggle on `oscAmpEnvID`, modulatable-only like Mute: add `ModTarget::Osc1_OutputAmpEnv = 37` and bind it.

## Chapter 2: Presets

A generator preset is the generator's and must load into any slot.

```cpp
// ScopePresetTarget constructor, a new trailing argument
/** Maps a live id to the id stored in a file, identity when empty, so generator N saves under generator 1's names. */
std::function<juce::String(const juce::String& liveId)> toStoredId = {}
```

- [x] Write the test first in `PresetSerializerTests`: a preset captured from generator 3 applies to generator 1 and restores every value.
- [x] Apply `toStoredId` at each place `capture()` and `apply()` write or read an id.
- [x] Add `ParameterConfigs::firstGeneratorID(const juce::String& id)` as `generatorID()`'s inverse, and construct one target per generator with folder "Overtone".

## Chapter 3: List and picker

```cpp
// src/Generate/GeneratorListComponent.h
/** Every held generator stacked, then the '+' slot when another fits. Message thread. */
class GeneratorListComponent final : public BaseComponent
{
public:
    /** Builds a generator per slot, shows the held ones; every reference must outlive this. */
    GeneratorListComponent(ConfigKeys::GeneratorListType key, AddictiveAudioProcessor& processor,
                           DomainStateWatcher& watcher, FloatingLayerComponent* floatingLayer, ModulationUiState* modulation);

    /** Removes the roster watch. */
    ~GeneratorListComponent() override;

    /** The height the held generators and the '+' slot need. */
    [[nodiscard]] int getRequiredHeight() const;

    /** The component of `generator`, or nullptr when not held. */
    [[nodiscard]] OvertoneComponent* generatorFor(int generator) const;

    /** Called when the required height changes. */
    std::function<void()> onContentChanged;

    /** Runs the dimmed confirm for `generator`'s removal, naming how many assignments go. */
    std::function<void(int generator)> onRemoveRequested;

    void resized() override;

private:
    /** Watcher callback on the roster: shows and hides generators. */
    void syncWithRoster();
};

// src/Generate/GeneratorAddSlotComponent.h
/** The '+' slot; a click swaps it for one row per type, and choosing or Escape swaps it back. */
class GeneratorAddSlotComponent final : public BaseComponent
{
public:
    explicit GeneratorAddSlotComponent(ConfigKeys::GeneratorAddSlotType key);

    /** Called with the chosen type. */
    std::function<void(GeneratorRoster::Type)> onTypeChosen;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    bool picking = false;
};
```

- [x] Add config keys `GeneratorList` and `GeneratorAddSlot` and register them per the config conventions.
- [x] Build all eight `OvertoneComponent`s up front, so adding one allocates nothing new on a slow path, and hide those not held.
- [x] Add "Remove Generator" to the header's preset menu, disabled when `canRemove()` is false, running the dock's `ConfirmPopupComponent` flow with the assignment count.
- [x] Replace `testGenerator` in `PluginEditor` with the list, sizing `generatePanel` from `getRequiredHeight()`, and rename the screenshot and test references.
- [x] Keep keyboard navigation working by listing held generators then the '+' slot in `getNavigationChildren()`.
- [x] Add a Generator folder per generator to the Mod Matrix target menu through `ModMatrixTargetMenu`, listing held generators only.

## Chapter 4: Close

Screens are verified by eye: not testable beyond the preset test above.

- [x] Add manual entries for '+', removal and Amp Env, with `ManualAnchors`, and run `ManualCoverageTests`.
- [x] Run `LayoutLintTests` and every unit test.
- [x] Run the screenshot suite once, open the images and check them against `docs/design-standard.md`.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py` and `check_doc_links.py`, and commit `feat(generate): a list of generators`.

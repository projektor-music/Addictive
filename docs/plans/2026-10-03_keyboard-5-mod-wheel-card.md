# Keyboard strip 5 of 6 — the mod wheel card

The mod wheel becomes a modulation source with its own always-present card beside the LFO, holding a remap graph and a live marker.

## Status

- **Finished.** Plan 6 is now active.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 6.
- **Drift:** plan 3 found `DomainStateRegistryTests` counts every domain-state entry, so a checkbox now updates it; written against `master` at `6cfdf9a`, assuming plans 1–4 as written.
- **Decisions already taken, so nothing below is open:** a shared (voiceless) source whose value is the remap curve evaluated at the wheel's position; the curve is a `ParameterScope::Modulation` curve entry starting as the LFO's two-point rising ramp, which is the identity line; the card is 209×209 with only a header and the graph (no grid, no snapping, no control strip) and cannot be removed; it sits right of the LFO card with the rack inset between them; the chip comes from the existing source table, so it is armed and assigned like the LFO's; the source gets its own accent key `ModulatorAccent_ModWheel`, pointing at `Color_1` until the developer picks its colour by eye; the card reuses the LFO card's panel and header colours, since the rack's cards share one interior.
- **Tests:** `ModulationRouterTests` gains a case for the source; chapter 2 is not testable (drawing, rule 2).

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Modulation/ModulationTargets.h` | 1 | `ModulationSourceId::ModWheel`. |
| `src/Modulation/ModulationRouter.h` | 1 | `sourceSlotCount` 3 → 4. |
| `src/Core/Parameters/DomainStateConfigs.h` | 1 | The curve entry. |
| `src/Modulation/ModWheel/ModWheelSource.h` / `.cpp` | 1 | New. |
| `src/PluginProcessor.h` / `.cpp` | 1 | Owns and registers the source. |
| `src/Modulation/ModulationUiState.cpp` | 1 | The source's row. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp`, `ConfigRegistry.cpp` | 1, 2 | Accent; `ModWheel` family, panel, header, editor style. |
| `src/Graphics/Components/CurveEditorComponent.h` | 2 | `getPlotBounds()` moves to protected. |
| `src/Modulation/ModWheel/ModWheelConfig.h`, `ModWheelComponent.h` / `.cpp`, `ModWheelCurveEditorComponent.h` / `.cpp` | 2 | New. |
| `src/PluginEditor.h` / `.cpp` | 2 | Builds and places the card. |
| `src/Tests/UnitTests/ModulationRouterTests.cpp`, `ConfigFactoryTests.cpp` | 1, 2 | New cases. |
| `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/src/Modulation/ModWheel/…` | 1, 2 | New folder, files and term. |

## 1. The source

### Ids and entry

- `ModulationSourceId` gains `ModWheel = 3`; `ModulationRouter::sourceSlotCount` becomes 4.
- `DomainStateConfigs.h`, after the LFO's entries:

```cpp
    /** The mod wheel's remap curve: wheel position in, modulation out, as (point, lane) like the LFO's. */
    static inline juce::String modWheelCurveID = "modWheelCurve";
```

  declared as `{ ParameterScope::Modulation, modWheelCurveID, Kind::Float, lfo1CurveMaxPoints, curveLaneCount, 0.0f, 1.0f, risingRamp, lfo1CurveDefaultPoints }`.
- `ConfigKeys::StateColorType` gains `ModulatorAccent_ModWheel` ("The mod wheel's type accent, read the same way") after `ModulatorAccent_Lfo`; `ConfigFactory.cpp` gives it `StateColorConfig(ColorManager::Color_1)` beside the other two.
- `ModulationUiState::getSources()` gains `{ ModulationSourceId::ModWheel, "Mod Wheel", ConfigKeys::ModulatorAccent_ModWheel }` last.

### `src/Modulation/ModWheel/ModWheelSource.h`

```cpp
/**
    The mod wheel as a modulation source: the wheel's position passed through the card's remap curve.

    Shared rather than per-voice, because a wheel has one position. The curve is re-read only when its
    entry's version moves, the same way the LFO re-reads its own.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class ModWheelSource  : public ModulationSource
{
public:
    /** Resolves the wheel parameter and the curve entry; both registries must outlive this. */
    ModWheelSource(ParameterRegistry& registry, DomainStateRegistry& domainState);

    void prepare(double sampleRate) override;
    void reset() override;
    void noteOn(int voice) override;
    void noteOff(int voice) override;

    /** Re-reads the curve if it changed, then evaluates it at the wheel's current position. */
    void advance(int samples, const ModulationContext& context) override;

    /** The remapped wheel, 0..1, the same for every voice. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always false: a wheel has one position. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return false; }

private:
    /** Re-reads the curve if and only if its entry's version has moved. */
    void refreshCurveIfChanged() noexcept;

    DomainStateRegistry& domainState;
    std::atomic<float>* wheel = nullptr;
    DomainStateRegistry::Handle curveEntry;
    DrawableCurve curve;
    std::uint32_t lastCurveVersion = 0;
    bool hasLoadedCurve = false;
    float value = 0.0f;
};
```

- `wheel` comes from `registry.getRawParameterPointer(ParameterConfigs::modWheelID)`; `curveEntry` from `domainState.resolve(DomainStateConfigs::modWheelCurveID)`; the constructor calls `refreshCurveIfChanged()`.
- `refreshCurveIfChanged()` is `LfoOscillator::refreshCurveIfChanged()`'s body over these members.
- `advance()`: `refreshCurveIfChanged(); value = curve.valueAt(juce::jlimit(0.0f, 1.0f, wheel->load()));`.
- `prepare()` and `reset()` set `value` to the curve at the current wheel; `noteOn()` and `noteOff()` do nothing.

### `PluginProcessor`

A member `ModWheelSource modWheelSource;` declared after `lfoOscillator`, constructed `(registry, domainState)`, and `modulationRouter.addSource(ModulationSourceId::ModWheel, modWheelSource);` after the LFO's line.

### Checkboxes

- [x] Add to `ModulationRouterTests` first, "the mod wheel source follows its curve": on a fresh processor's registries, a `ModWheelSource` after `prepare(44100.0)` with the wheel param at 0.5 reads 0.5 after `advance(32, {})`; after writing a flat curve at 1.0 into `modWheelCurveID` it reads 1.0; `isPerVoice()` is false.
- [x] Add the id, the slot count, the entry, the accent, the source, its registration and its row.
- [x] Add a resolve check per new entry to `DomainStateRegistryTests`' "every ID the shipping layout declares resolves" case and raise its count by 1.
- [x] Run the unit suite until green.
- [x] Add `src/Modulation/ModWheel/` and the source to `docs/structure.md`; write `ModWheelSource.md` with "## Why it is shared" — "A wheel has one position, so every voice reads the same value."; add *Mod wheel card* to `docs/glossary.md`: "The always-present modulator card for the mod wheel, holding the remap graph its value passes through."
- [x] Commit `feat(modulation): the mod wheel as a modulation source`.

## 2. The card

### `CurveEditorComponent.h`

`getPlotBounds()` and its doc block move from `private:` to `protected:`, unchanged.

### Config

- `ConfigKeys`: new enum `ModWheelType { ModWheel, // The mod wheel's card in the modulator rack };`; `PanelType` gains `ModWheelPanel`; `HeaderType` gains `ModWheelHeader`; `CurveEditorType` gains `ModWheelCurveEditor`; `EdgeType` gains `ModWheelCurveEditor_Padding`; `StateColorType` gains `ModWheelCurveEditor_Marker` ("The mod wheel graph's live marker").
- `ConfigFactory.cpp`:
  - `headerConfigs.emplace(ModWheelHeader, HeaderConfig(std::nullopt, std::nullopt, std::nullopt, std::nullopt, "Mod Wheel", LfoHeader_Text, LfoHeader_OutlineMain, ModulatorAccent_ModWheel, false, 1.0f, 5, 18));`
  - `panelConfigs.emplace(ModWheelPanel, PanelConfig(ModWheelHeader, LfoPanel_Background, LfoPanel_OutlineMain, LfoPanel_OutlineAccent, LfoPanel_Selected, LfoPanel_BackgroundHover, 1.0f, 209, 209, LfoCard_Padding));`
  - `curveEditorConfigs.emplace(ModWheelCurveEditor, …)` with `LfoCurveEditor`'s arguments except `ModWheelCurveEditor_Padding` for its padding; that edge copies `LfoCurveEditor_Padding`'s value.
  - `stateColorConfigs.emplace(ModWheelCurveEditor_Marker, StateColorConfig(ColorManager::Text_header));`
  - `modWheelConfigs.emplace(ModWheel, ModWheelConfig(ModWheelPanel, ModWheelCurveEditor, ModWheelCurveEditor_Marker, 6.0f, 209, 209));`
- `getModWheelConfig(ConfigKeys::ModWheelType)` / `setModWheelConfig(...)` / `std::map<ConfigKeys::ModWheelType, ModWheelConfig> modWheelConfigs;`, registry `addFamily("ModWheel", …)` after `MenuItem`.

### `src/Modulation/ModWheel/ModWheelConfig.h`

Same shape as `KeyboardStripConfig`:

```cpp
/** Layout and style for a ModWheelComponent: its panel, its graph, the marker and its fixed size. */
class ModWheelConfig
{
public:
    /**
        @param panelKey       Key for the card's panel and header.
        @param editorKey      Key for the remap graph's style.
        @param markerKey      Key for the live marker's colour.
        @param markerDiameter The marker's diameter in pixels.
        @param fixedWidth     The card's width; std::nullopt flexes.
        @param fixedHeight    The card's height; std::nullopt flexes.
    */
    ModWheelConfig(ConfigKeys::PanelType panelKey, ConfigKeys::CurveEditorType editorKey,
                   ConfigKeys::StateColorType markerKey, float markerDiameter,
                   std::optional<int> fixedWidth, std::optional<int> fixedHeight);

    // getPanelKey(), getEditorKey(), getMarkerKey(), getMarkerDiameter(), getFixedWidth(), getFixedHeight().

    bool operator==(const ModWheelConfig&) const = default;

    [[nodiscard]] static const FieldTable<ModWheelConfig>& describeFields();

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::CurveEditorType editorKey;
    ConfigKeys::StateColorType markerKey;
    float markerDiameter;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
```

### `src/Modulation/ModWheel/ModWheelCurveEditorComponent.h`

```cpp
/** The mod wheel's remap graph: a plain curve editor that also draws where the wheel currently sits on the curve. */
class ModWheelCurveEditorComponent  : public CurveEditorComponent
{
public:
    /** As CurveEditorComponent's constructor with no grid; `markerKey` colours the marker. */
    ModWheelCurveEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                                 DomainStateWatcher& watcher, DomainStateRegistry::Handle curveEntry,
                                 ConfigKeys::StateColorType markerKey, float markerDiameter);

    /** Moves the marker to wheel position `position`, 0..1, repainting only when it moved. */
    void setMarkerPosition(float position);

    /** The curve, then a filled circle at (position, curve value at position) over it. */
    void paint(juce::Graphics& g) override;

private:
    ConfigKeys::StateColorType markerKey;
    float markerDiameter;
    float markerPosition = 0.0f;
};
```

The marker's centre is `plot.getX() + positionToFraction(p) * plot.getWidth()`, `plot.getY() + valueToFraction(getCurve().valueAt(p)) * plot.getHeight()`, with `plot = getPlotBounds().toFloat()`.

### `src/Modulation/ModWheel/ModWheelComponent.h`

```cpp
/**
    The mod wheel's card in the modulator rack: a header and the remap graph, with a marker following the wheel.

    Always present, like the anchor envelope. Polls the wheel parameter, so the marker follows the strip,
    host automation and a hardware wheel alike.
*/
class ModWheelComponent  : public PanelComponent,
                           private juce::Timer
{
public:
    /** All three references must outlive this. */
    ModWheelComponent(ConfigKeys::ModWheelType key, ParameterRegistry& registry,
                      DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** How often the wheel is re-read. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    const ModWheelConfig& config;
    std::atomic<float>* wheel = nullptr;
    std::unique_ptr<ModWheelCurveEditorComponent> editor;
};
```

- `resized()` gives the editor `getContentBounds()` with its top raised to `getContentTop()`, as `LfoComponent::resized()` does.
- `timerCallback()` calls `editor->setMarkerPosition(wheel->load())`.

### `PluginEditor`

- `#include "Modulation/ModWheel/ModWheelComponent.h"`; `std::unique_ptr<ModWheelComponent> modWheelCard;` declared after `lfoCard`.
- Built after `lfoCard` with `(ConfigKeys::ModWheel, p.getParameterRegistry(), p.getDomainStateRegistry(), domainStateWatcher)` and added to `modulatorRack` the way `lfoCard` is.
- `layoutModulatorDock()` ends with `modWheelCard->setTopLeftPosition(lfoCard->getRight() + Constants::modulatorRackInset, Constants::modulatorRackInset);`.

### Checkboxes

- [x] Add a "ModWheelConfig" round trip to `ConfigFactoryTests` flipping `markerDiameter`, first.
- [x] Move `getPlotBounds()`, then add the keys, entries, family and the three classes.
- [x] Place the card in the editor.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Add the files to `docs/structure.md`; write `ModWheelComponent.md` with "## Why a full card rather than a chip" — "The mod wheel comes with a remap graph, which needs a card to live on; velocity will get one the same way."; and one line each in `ModWheelConfig.md` and `ModWheelCurveEditorComponent.md`.
- [x] Commit `feat(modulation): the mod wheel card with its remap graph`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 6 and mark it active.

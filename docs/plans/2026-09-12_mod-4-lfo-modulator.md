# Modulation set, plan 4 — The drawable LFO

The demo's second modulator: a drawn curve, three trigger modes, four timebases, and a card that
pops out.

---

## Status

- **Position in the set:** plan 4 of 6, active; plans 1 to 3 are finished.
- **Last completed:** Chapter 6 — the plan is finished.
- **Next:** nothing; every chapter is done.
- **Drift:** plan 1 made `TextLabelDraggableComponent` bind a **borrowed** `EditableParameter&`, so a
  rebind is a rebuild: the field is destroyed and remade over the other adapter rather than pointed at
  it. `CurveEditorConfig` also carries the two child keys its grid strip's controls are built from, so
  the LFO's editor needs no keys of its own.
- **From plan 3:** `ModulationSource` is implemented by nothing yet, so this plan writes the first one.
  `TempoSource` now carries `getPpqPosition()` and `isTransportPlaying()`, and `setFixedTransport()`
  latches for the offline runner. A consumer that drives the engine without the processor must call
  `ModulationRouter::beginBlock()` itself. Binding `Lfo1_Rate` and `Lfo1_Timebase` means adding them to
  the router's binding table, which today deliberately skips both.
  Re-validate the rest against `src/` before starting.
- **Drift (found while implementing):** `conventions.md` settled that a scope of shared functions and
  constants is a class with a deleted constructor, so chapter 1's file-scope names became
  `LfoTiming::divisionQuarters`, `LfoTiming::divisionNames` and `LfoTiming::cyclesPerSecond`.
- **Drift (found while implementing):** `LfoTiming::cycleQuarters()` was added beside
  `cyclesPerSecond()`, because the transport phase needs a cycle's length in quarters rather than in
  seconds.

- **Drift (found while implementing):** `ParameterFormats` had no `hertz()` factory, so chapter 2 added one beside `percent()`.

- **Drift (found while implementing):** `DomainStateRegistryTests`' entry-count case counts every declaration, so the seven new entries had to be listed there in the same commit.

- **Drift (found while implementing):** The phases are `std::atomic<float>` rather than plain floats, because the card's playhead reads them off the message thread while the render writes them.

- **Drift (found while implementing):** `LfoOscillator` carries a `hasLoadedCurve` flag beside the version, since a fresh entry legitimately sits at version 0 and would otherwise read as already loaded.

- **Drift (found while implementing):** The `LfoType` enumerator is `Lfo` rather than `LfoComponent`, matching `AhdsrType`'s shape and keeping the class name usable unqualified beside it.

- **Drift (found while implementing):** `DomainStateEditableParameter` gained an optional text formatter, which is how the division field reads "1/8" rather than "4".

- **Drift (found while implementing):** The card's pop-out title comes from its own header config rather than a second constant on `LfoConfig`.

- **Drift (found while implementing):** `lfoCard` is declared AFTER `floatingLayer` in `PluginEditor`, because it closes its pop-out from its own destructor and members die in reverse declaration order.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Modulation/Lfo/LfoTiming.h` | New — the frozen beat-division table and the two enums. |
| `src/Modulation/Lfo/LfoOscillator.h/.cpp` | New — the DSP, a `ModulationSource`. |
| `src/Modulation/Lfo/LfoComponent.h/.cpp` | New — the card. |
| `src/Modulation/Lfo/LfoConfig.h` | New — the card's config. |
| `src/Core/Parameters/ParameterConfigs.h` | The rate parameter. |
| `src/Core/Parameters/ParameterRegistry.cpp` | The rate parameter registered. |
| `src/Core/Parameters/DomainStateConfigs.h` | Six LFO entries declared. |
| `src/Graphics/Configs/ConfigKeys.h` | `LfoType`, the card's colour keys, the two type accents. |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | The config family and the keys registered. |
| `src/Core/Util/Constants.h` | The card's dock offset. |
| `src/PluginProcessor.h/.cpp` | Owns the LFO and registers it as a source. |
| `src/PluginEditor.h/.cpp` | The card into the rack. |
| `src/Tests/UnitTests/LfoOscillatorTests.cpp` | New. |
| `docs/**` | Updated. |

---

## Chapter 1 — Timing vocabulary

The two enums and the division table, frozen because they are stored as numbers.

- [x] Create `src/Modulation/Lfo/LfoTiming.h`:

```cpp
/**
    What a rate is counted in.

    Orthogonal to LfoTrigger, and deliberately named so the two cannot be confused: this decides how
    long a cycle is, while LfoTrigger decides where its phase starts. Stored as a number, so the
    order is frozen and new entries append -- Keytrack and Note Length are the expected next two.
*/
enum class LfoTimebase : int
{
    Hertz       = 0,    // The rate parameter, read directly in Hz
    Beat        = 1,    // The selected division, straight
    BeatDotted  = 2,    // The selected division, one and a half times as long
    BeatTriplet = 3     // The selected division, two thirds as long
};

/**
    Where a cycle's phase starts.

    Stored as a number, so the order is frozen.
*/
enum class LfoTrigger : int
{
    Note      = 0,      // Each voice owns its phase, restarted at that voice's note-on
    Free      = 1,      // One shared phase running from the render's start, read by every voice
    Transport = 2       // Phase derived from the host's bar position, so the cycle is locked to the timeline
};

/**
    The beat divisions a synced rate may take, longest first, as their length in quarter notes.

    A frozen table rather than a computed series, because the stored value is an index into it: adding
    a division in the middle would repoint every saved patch. Appending is safe.
*/
static constexpr std::array<float, 7> lfoDivisionQuarters { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f };

/** The label each division shows, in the same order. */
static constexpr std::array<const char*, 7> lfoDivisionNames { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16" };
```

- [x] Add the one function that turns the three settings into a cycle length, pure and static so it is testable without a host:

```cpp
/**
    How many cycles pass per second, given the timebase, the rate and the tempo.

    The one place the four timebases differ, so a dotted rate cannot end up computed two ways. Returns
    a positive value for every input: a zero or negative tempo falls back to TempoSource::fallbackBpm,
    since a division divided by a stopped tempo is not a rate.

    @param timebase which of the four counts the rate.
    @param rateHz   the rate parameter, used only by Hertz.
    @param division an index into lfoDivisionQuarters, clamped.
    @param bpm      the host's tempo.
*/
[[nodiscard]] float lfoCyclesPerSecond(LfoTimebase timebase, float rateHz, int division, double bpm) noexcept;
```

- [x] Implement it as: `Hertz` returns `rateHz`; the three beat flavours convert quarters to seconds through the tempo and apply 1.0, 1.5 or 2.0/3.0 to the division's length.
- [x] Commit.

---

## Chapter 2 — Parameters and domain state

The rate is continuous and bounded; everything else about the LFO is structural.

- [x] Add to `ParameterConfigs.h`, following the `oscVolume` block's shape:

```cpp
    static inline juce::String lfo1RateID = "lfo1Rate";
    static inline float lfo1RateMinHz     = 0.01f;
    static inline float lfo1RateMaxHz     = 40.0f;
    static inline float lfo1RateCentreHz  = 2.0f;
    static inline float lfo1RateDefaultHz = 4.0f;
```

- [x] Register it in `ParameterRegistry.cpp` as a skewed `juce::AudioParameterFloat` under `ParameterScope::Modulation`, displayed "Rate" with unit `Hz`.
- [x] Add the six domain-state entries to `DomainStateConfigs.h`, all scoped to `Modulation`:

```cpp
    static inline juce::String lfo1CurveID    = "lfo1Curve";
    static inline juce::String lfo1TimebaseID = "lfo1Timebase";
    static inline juce::String lfo1TriggerID  = "lfo1Trigger";
    static inline juce::String lfo1DivisionID = "lfo1Division";
    static inline juce::String lfo1GridXID    = "lfo1GridX";
    static inline juce::String lfo1GridYID    = "lfo1GridY";
    static inline juce::String lfo1SnapID     = "lfo1Snap";

    /** How many points the LFO's curve may hold, which is the shared type's whole capacity. */
    static constexpr int lfo1CurveMaxPoints = curveMaxPoints;

    /** The grid a fresh LFO starts on: sixteen steps across the phase, eight up the value. */
    static constexpr int lfo1GridXDefault = 16;
    static constexpr int lfo1GridYDefault = 8;

    /** The division a fresh LFO starts on, an index into lfoDivisionQuarters -- 1/4. */
    static constexpr int lfo1DivisionDefault = 4;
```

- [x] Declare them, with a default generator producing a two-point falling ramp so a fresh LFO is audible rather than flat:

```cpp
        // A falling ramp rather than a flat line, for the same reason AhdsrEnvelope's Settings default
        // to an audible envelope: a modulator that does nothing on first assignment reads as broken.
        const DefaultGenerator fallingRamp = [](const int element, const int lane)
        {
            if (lane == curveXLane)     return element == 0 ? 0.0f : 1.0f;
            if (lane == curveYLane)     return element == 0 ? 1.0f : 0.0f;
            return insertCurveDefaultShape;
        };
```

- [x] Add the seven declarations, the curve one with `lfo1CurveMaxPoints` elements, `curveLaneCount` lanes and a default active count of 2.
- [x] Declare `lfo1GridX` and `lfo1GridY` as `Kind::Int` ranged 1..64, and `lfo1Snap` as `Kind::Bool` defaulting true.
- [x] Declare `lfo1Timebase`, `lfo1Trigger` and `lfo1Division` as `Kind::Enum` with their own maxima.
- [x] Run `python scripts/run_unit_tests.py --filter DomainStateRegistryTests`, `--filter InitPresetTests` and `--filter ParameterRegistryTests`.
- [x] Commit.

---

## Chapter 3 — `LfoOscillator`

The DSP, knowing nothing about cards or configs.

- [x] Create `src/Modulation/Lfo/LfoOscillator.h/.cpp`:

```cpp
/**
    One drawable LFO, as a modulation source.

    **It holds a phase per voice AND one shared phase, always.** The trigger mode selects which a
    voice reads rather than which exists, which is what collapses three modes into one small state:
    Note reads the voice's own phase, Free reads the shared one, and Transport recomputes the shared
    one from the bar position instead of advancing it.

    **Determinism is a hard requirement rather than a nicety**, exactly as it is for AhdsrEnvelope.
    Nothing here reads a clock or a random source, reset() returns every phase to zero, and the free
    phase is an accumulator rather than a function of wall time -- so a render started from reset()
    reproduces sample for sample.

    The curve is reloaded from domain state only when that entry's version counter moves, which is one
    atomic load per advance rather than ninety-six.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.

    Call order: prepare() before anything else, then reset() at the start of a render that must
    reproduce.
*/
class LfoOscillator  : public ModulationSource
{
public:
    /**
        Binds the parameter and the five entries this LFO reads.

        @param registry    supplies the rate parameter's atomic. Not retained beyond construction.
        @param domainState holds the curve, the timebase, the trigger and the division. Must outlive this.
    */
    LfoOscillator(ParameterRegistry& registry, DomainStateRegistry& domainState);

    void prepare(double sampleRate) override;
    void reset() override;
    void noteOn(int voice) override;
    void noteOff(int voice) override;
    void advance(int samples, const ModulationContext& context) override;

    /** The curve's value at this voice's phase, 0..1 as drawn. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** True only in Note trigger mode, which is the one mode where voices differ. */
    [[nodiscard]] bool isPerVoice() const noexcept override;

    /** The phase a voice is currently at, 0..1, for the card's playhead. Callable from any thread. */
    [[nodiscard]] float getPhase(int voice) const noexcept;

private:
    /** Re-reads the curve if and only if the entry's version counter has moved since the last check. */
    void refreshCurveIfChanged() noexcept;

    DomainStateRegistry& domainState;

    const std::atomic<float>* rateParam = nullptr;

    DomainStateRegistry::Handle curveEntry;
    DomainStateRegistry::Handle timebaseEntry;
    DomainStateRegistry::Handle triggerEntry;
    DomainStateRegistry::Handle divisionEntry;

    DrawableCurve curve;
    std::uint32_t lastCurveVersion = 0;

    double sampleRate = 44100.0;

    // Both always live. The trigger mode picks which one a voice reads, so switching modes mid-note
    // never has to build state that was not being kept.
    std::array<float, Constants::maxVoices> voicePhases {};
    float sharedPhase = 0.0f;
};
```

- [x] Implement `advance()` as: refresh the curve, read the three settings, compute `lfoCyclesPerSecond`, then either advance the shared phase by `cycles * samples / sampleRate` or, in `Transport`, set it from `context.ppqPosition` divided by the cycle's length in quarters.
- [x] Advance every voice phase by the same increment, wrapping with `std::fmod` rather than a loop, so a very high rate cannot spin.
- [x] Leave `Transport` falling back to the shared accumulator while `context.isPlaying` is false, so a stopped transport keeps moving instead of freezing.
- [x] Write `LfoOscillatorTests.cpp` covering: a full cycle at 1 Hz takes exactly one second of samples; `reset()` reproduces a value sequence exactly; two voices triggered a chunk apart hold different phases in `Note` and identical ones in `Free`; `Transport` at ppq 2.0 on a 1/4 division sits at phase 0; the same render is identical at chunk sizes 1 and 32.
- [x] Add an allocation assertion over `advance`, `noteOn` and `valueFor`.
- [x] Run `python scripts/run_unit_tests.py --filter LfoOscillatorTests`.
- [x] Commit.

---

## Chapter 4 — `LfoComponent`, the card

The face carries the editor and one control row; the pop-out is the same editor, larger.

- [x] Add the two type accents to `ConfigKeys::StateColorType`: `ModulatorAccent_AmpEnv` and `ModulatorAccent_Lfo`.
- [x] Add `enum LfoType { LfoComponent };` to `ConfigKeys.h`, plus the card's own colour keys following the `Ahdsr*` block's naming.
- [x] Create `src/Modulation/Lfo/LfoConfig.h` in the shape of `AhdsrConfig`, carrying the card's fixed size, its colour keys, and the split between the editor and the control row.
- [x] Author the card at **320 × 214**, matching the anchor card's height so the dock's arithmetic is unchanged.
- [x] Create `src/Modulation/Lfo/LfoComponent.h/.cpp`:

```cpp
/**
    The LFO's card: a curve editor filling the face, one control row beneath it, and a pop-out button.

    **The pop-out hosts the same editor component rather than a second one.** Both bind the same curve
    entry, so there is no syncing to get wrong -- the shape the effects patcher's compact face and
    floating window are specified to use, applied to the first device that needs it.

    Its interior uses the modulator cards' shared colour and its outline uses the LFO's type accent,
    which is what identifies the type wherever it is referenced. It does NOT share the modulation
    panel's chrome roles: that sharing is the anchor envelope's protection cue, and a card that can be
    reached and edited like any other must not borrow it.

    Layout: the grid strip and the plotting area belong to the editor, so they appear in the pop-out
    without this class arranging them twice.
*/
class LfoComponent  : public PanelComponent
{
public:
    /**
        Builds the editor, the control row and the pop-out button.

        @param key          which Lfo style to draw with.
        @param registry     supplies the rate parameter. Not retained beyond construction.
        @param domainState  holds the curve, the grid and the three settings. Must outlive this.
        @param watcher      polls the entries so an edit elsewhere redraws. Must outlive this.
        @param floatingLayer where the pop-out opens. Must outlive this.
    */
    LfoComponent(ConfigKeys::LfoType key, ParameterRegistry& registry,
                 DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                 FloatingLayerComponent& floatingLayer);

    ~LfoComponent() override;

    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

private:
    /** Opens the pop-out, or brings the open one forward. What the header button fires. */
    void togglePopOut();

    /** Rebinds the rate slot to the Hz parameter or the division entry, whichever the timebase selects. */
    void refreshRateBinding();

    const LfoConfig& config;

    FloatingLayerComponent& floatingLayer;
    FloatingLayerComponent::WindowId popOut = 0;

    std::unique_ptr<CurveEditorComponent> editor;
    std::unique_ptr<MenuDropdownComponent> triggerMenu;
    std::unique_ptr<MenuDropdownComponent> timebaseMenu;
    std::unique_ptr<TextLabelDraggableComponent> rateField;
    std::unique_ptr<ButtonIconComponent> popOutButton;
};
```

- [x] Build the editor with a `CurveEditorComponent::GridBinding` naming the three grid entries, so the strip and the snapping appear.
- [x] Hold both adapters for the card's life and REBUILD `rateField` over the one the timebase names -- an `ApvtsEditableParameter` over `lfo1Rate` for `Hertz`, a `DomainStateEditableParameter` over `lfo1Division` otherwise -- since the widget borrows its editable rather than owning one and cannot be repointed in place.
- [x] Give the division's editable a text formatter that returns `lfoDivisionNames`' entry, so the field reads "1/8" rather than "4".
- [x] Watch the timebase entry so the rebind happens without the menu knowing about the field.
- [x] Open the pop-out as a second `CurveEditorComponent` over the same handles, and close it in the destructor.
- [x] Commit.

---

## Chapter 5 — Into the dock

The rack finally holds something.

- [x] Add to `Constants.h`, beside the anchor card's two offsets:

```cpp
    /** Inset of the first rack card from the modulator rack's left edge, in pixels. */
    static constexpr int rackCardOffsetX = 8;
```

- [x] Construct `LfoOscillator` in `AddictiveAudioProcessor`, after both registries and before the router, and register it with `modulationRouter.addSource(ModulationSourceId::Lfo1, lfoOscillator)`.
- [x] Expose it from the processor so the editor can read its phase for the card's playhead.
- [x] Add `std::unique_ptr<LfoComponent> lfoCard;` to `PluginEditor`, constructed after `modulatorRack` and parented to it.
- [x] Position it in `layoutModulatorDock()` at `rackCardOffsetX` from the rack's left edge and `ahdsrCardOffsetY` from its top.
- [x] Extend `EditorLayoutTests` so the rack is asserted wide enough for one card at the reference size, in the shape `ModulatorDockLayoutTests` already uses for the anchor card.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 6 — Documentation

- [x] Write `docs/human-documentation/src/Modulation/Lfo/LfoTiming.md`, recording why the division table is frozen and why timebase and trigger are orthogonal rather than one mode list.
- [x] Write `.../LfoOscillator.md`, recording that both phase kinds are always held so a mode switch never has to build missing state, and that the curve reloads on a version counter rather than per chunk.
- [x] Write `.../LfoComponent.md` and `.../LfoConfig.md`, recording that the card does not share the panel's chrome roles and why.
- [x] Update `docs/structure.md` with `src/Modulation/Lfo/`.
- [x] Append to `docs/conventions.md`: a modulator card's interior uses the shared card colour and its outline carries the type accent, and the anchor envelope's chrome sharing is scoped to its own card.
- [x] Add `docs/glossary.md` entries for **timebase**, **trigger mode** and **type accent**.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [x] Commit.

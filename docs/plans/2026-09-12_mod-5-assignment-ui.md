# Modulation set, plan 5 — The assignment strip and the assign gesture

The set runs 1 drawable curve → 2 substrate → 3 consumer rewiring → 4 LFO modulator →
**5 assignment UI** → 6 popup and null coverage. Plans 1 to 4 are finished.

The compact bar, arming, the armed drag, the Shift drag, and what a modulated control looks like.

---

## Status

- **Position in the set:** plan 5 of 6, finished; plan 6 is next.
- **Last completed:** Chapter 7 — the plan is finished.
- **Next:** nothing; every chapter is done.
- **Drift:** plan 1 made `TextLabelDraggableComponent` bind a **borrowed** `EditableParameter&`, so an
  owner building one now holds the adapter itself, declared before the field. Re-validate the rest
  against `src/` before starting.
- **Drift (from plan 4, 2026-09-13):** the LFO exists. Its config key enumerator is
  `ConfigKeys::Lfo` (not `LfoComponent`), its timing vocabulary is scoped as `LfoTiming::`, and
  `ModulatorAccent_AmpEnv` / `ModulatorAccent_Lfo` are declared and registered. `LfoComponent`'s rate
  field is REBUILT when the timebase crosses the Hertz boundary, so a mixin implemented on it must
  survive that rebuild rather than being wired once. The router still does not bind `Lfo1_Rate` or
  `Lfo1_Timebase`, and `LfoOscillator` still reads both directly -- binding them is this plan's job
  and the source has to be rewired onto the router in the same step, or the target will resolve to
  something nothing consults.

- **Drift (found while implementing):** the plan's `ModulationUiState` sketch had no source list, so
  the bar had nothing to build chips from; it gained `SourceDescription`, `getSources()` and
  `findSource()`, and `focusedAssignmentFor()` so three widget families do not each repeat the same
  two router calls.
- **Drift (found while implementing):** `ModulationRouter` gained `AssignmentInfo`, `getAssignment()`
  and `publishedNormalised()` — a widget could not draw a depth or a marker without them, and the
  range they need lives on the router.
- **Drift (found while implementing):** `ModulationUiState` also holds the `DomainStateWatcher`, so
  `wireModulation()` keeps the plan's two-argument shape instead of every call site passing a second
  reference; the router gained `baseNormalised()` so the overlay needs no per-widget virtual for the
  unmodulated value; and `Modulatable` gained `getModulationDragPixels()`, a virtual with
  `Constants::modulationDragPixels` as its default, which is how "the control's own native mapping"
  is expressed for a family that has one and for a toggle button that has none.
- **Drift (found while implementing):** `BaseInteractiveComponent`'s four mouse handlers are final,
  so the two families under it could not "call the three handlers from their mouse methods" as
  chapter 3 states; the base gained a protected `pressBegan()` virtual mirroring its existing
  `clicked()`, and `handleModulationMouseUp()` lost its event parameter because the value field's
  release hook is a plain `onClick` with no `MouseEvent` in it.
- **Drift (found while implementing):** the state reaches its owners as a nullable
  `ModulationUiState*` threaded through the constructor chain, the way `FloatingLayerComponent*`
  already is. The router now binds `Lfo1_Rate` and `Lfo1_Timebase`, and `LfoOscillator` reads both
  through a `ModulatedRead` rather than directly -- so the LFO's own rate is modulatable, at one
  chunk of latency. `AhdsrComponent`'s three TENSION targets have no controls on the card, so they
  stay bound and unwired like the insert parameters.
- **Drift (found while implementing):** `ModulationGestureTests.cpp` was created in chapter 4 rather
  than chapter 6, because chapter 4's wiring case needs it; chapter 6 extends the same file. The
  wiring case occupies one insert block first, since an EMPTY slot has no children and would let the
  case pass by finding nothing.
- **Drift (found while implementing):** the chip's WIDTH lives on the bar's config rather than the
  chip's, because a chip's width is a property of the row it tiles; its height is the chip's own. The
  editor's click-outside exit is an `addMouseListener(this, true)` catch-all that walks the press's
  component chain, since the editor's own `mouseDown` otherwise fires only on bare background.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Modulation/ModulationUiState.h/.cpp` | New — armed and focused source, per plugin instance. |
| `src/Modulation/Modulatable.h/.cpp` | New — the widget mixin. |
| `src/Modulation/ModulationBarComponent.h/.cpp` | New — the compact bar. |
| `src/Modulation/ModulationChipComponent.h/.cpp` | New — one title-only card. |
| `src/Modulation/ModulationBarConfig.h`, `ModulationChipConfig.h` | New. |
| `src/Core/Parameters/DomainStateWatcher.h/.cpp` | Gains a plain tick callback. |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h/.cpp` | Implements the mixin, draws the arc. |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp` | Implements the mixin, draws the track. |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h/.cpp` | Implements the mixin, draws the tint. |
| `src/Graphics/Units/TuningComponent.cpp`, `OutputSectionComponent.cpp` | Wire their targets. |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp`, `InsertSlotComponent.cpp` | Wire their targets. |
| `src/Modulation/Ahdsr/AhdsrComponent.cpp`, `Lfo/LfoComponent.cpp` | Wire their targets. |
| `src/PluginEditor.h/.cpp` | Owns the state and the bar; Escape disarms. |
| `src/Tests/UnitTests/ModulationGestureTests.cpp` | New. |
| `docs/**` | Updated. |

---

## Chapter 1 — `ModulationUiState` and the watcher's tick

One per plugin instance, because a singleton would share armed state between two instances in one host.

- [x] Create `src/Modulation/ModulationUiState.h/.cpp`:

```cpp
/**
    What the interface knows about modulation that the router does not: which modulator is armed,
    which holds focus, and what colour each one draws in.

    **Owned by the editor, never a singleton.** Two plugin instances in one host would otherwise share
    an armed modulator and a router pointer, which is a defect rather than a limitation -- and the
    Manager singletons this project does use (colours, fonts, settings) are all genuinely global,
    while this is per instance.

    **Focus and arming are different things.** Arming is a mode the user enters and leaves; focus is
    simply the modulator every on-control display is currently showing, and it survives disarming.
    Arming sets focus; nothing sets arming but the user.

    Threading: message thread only.
*/
class ModulationUiState
{
public:
    /** What a surface implements to hear that the armed or focused modulator changed. */
    struct Listener
    {
        virtual ~Listener();
        virtual void modulationFocusChanged() = 0;
    };

    /** @param router the router assignments are made against. Must outlive this. */
    explicit ModulationUiState(ModulationRouter& router);

    [[nodiscard]] ModulationRouter& getRouter() const noexcept { return router; }

    /** The armed modulator, or None. While armed, a plain drag on a control assigns instead of adjusting. */
    [[nodiscard]] ModulationSourceId getArmed() const noexcept { return armed; }

    /** The modulator every on-control display shows. Never None once anything has been armed. */
    [[nodiscard]] ModulationSourceId getFocused() const noexcept { return focused; }

    /** Arms `source` and focuses it. Arming the already-armed one disarms, so a chip click toggles. */
    void arm(ModulationSourceId source);

    /** Leaves armed mode, keeping focus. What Escape and a click on a non-modulatable area do. */
    void disarm();

    /** Focuses `source` without arming it. */
    void setFocused(ModulationSourceId source);

    /** The accent colour `source` draws in, everywhere it is referenced. */
    [[nodiscard]] juce::Colour getAccent(ModulationSourceId source) const;

    void addListener(Listener* listener);
    void removeListener(Listener* listener);
};
```

- [x] Add the plain tick to `DomainStateWatcher`, since the live marker follows a published float rather than an entry:

```cpp
    /**
        Calls `onTick` on the shared timer, with no entry behind it.

        Exists for a consumer whose source of change is not a registry entry -- the on-control
        modulation marker follows a value the audio thread publishes, which has no version counter.
        It rides the one poller rather than starting a second timer, which is the rule this class
        exists to keep.

        @param owner       identifies the registrant for unwatchAll(); typically `this`.
        @param rateDivisor 1 checks every tick (~60 Hz); 4 every fourth.
        @param onTick      called on the message thread. An empty function registers nothing.
    */
    void watchTick(const void* owner, int rateDivisor, ChangedCallback onTick);
```

- [x] Add a `DomainStateWatcherTests` case: a tick registrant fires without any entry changing, and `unwatchAll` stops it.
- [x] Run `python scripts/run_unit_tests.py --filter DomainStateWatcherTests`.
- [x] Commit.

---

## Chapter 2 — The `Modulatable` mixin

The gesture and the display live in one place, for the reason `ParameterEditable`'s own header records.

- [x] Create `src/Modulation/Modulatable.h/.cpp`, and state in its class comment that it sits in `Modulation/` rather than `Graphics/` because `Modulation/` is shared infrastructure that every plugin carries, so a widget may depend on it the way it already depends on `Core/`.

```cpp
/**
    What a control implements to be a modulation target: one gesture, one display, one wiring call.

    The same shape as ParameterEditable and for the same stated reason -- each widget wiring the arc
    and the armed drag itself is the smallest diff today and one more copy of the duplication those
    widgets already carry.

    **A widget that is never wired behaves exactly as it does today.** wireModulation() is opt-in, and
    until it is called every handler here declines, so adding the mixin to a family changes nothing on
    its own.

    The three gestures, in the order mouseDown resolves them:

    - **Armed drag** -- a modulator is armed, so a plain drag assigns it and sets the depth.
    - **Shift drag** -- adjusts the FOCUSED modulator's own entry on this control, and does nothing
      when it has none. Shift never creates and never removes.
    - **Alt**, held during either, makes the assignment bipolar.

    Plain drags, Ctrl-fine and the right-click popup are untouched.

    Threading: message thread only.
*/
class Modulatable
{
public:
    Modulatable();
    virtual ~Modulatable();

    /**
        Makes this widget a modulation target.

        @param state  the editor's modulation state. Must outlive this widget.
        @param target which value this widget edits.
    */
    void wireModulation(ModulationUiState& state, ModTarget target);

    /** This widget as a component, so the overlay can be measured. Every implementer returns `this`. */
    [[nodiscard]] virtual juce::Component* asModulatableComponent() = 0;

protected:
    /**
        Call from mouseDown, after handleParameterPopupClick.

        @returns true when the press began a modulation gesture and the caller must not also start a
                 value drag.
    */
    bool handleModulationMouseDown(const juce::MouseEvent& e);

    /** Call from mouseDrag. @returns true when the drag was a modulation gesture. */
    bool handleModulationMouseDrag(const juce::MouseEvent& e);

    /** Call from mouseUp. Ends the gesture. */
    void handleModulationMouseUp(const juce::MouseEvent& e);

    /** Call last from paint. Draws nothing when unwired or when the focused modulator has no entry here. */
    void paintModulation(juce::Graphics& g);

    /**
        Draws this family's own excursion display.

        Called only when there is something to draw, so an implementer needs no emptiness check.

        @param g        the context, already clipped to this widget.
        @param accent   the focused modulator's type accent.
        @param baseNorm the unmodulated value, 0..1.
        @param reachNorm the value the modulation reaches, 0..1, which may sit either side of baseNorm.
        @param liveNorm the current modulated value, 0..1, for the marker.
    */
    virtual void paintModulationOverlay(juce::Graphics& g, juce::Colour accent,
                                        float baseNorm, float reachNorm, float liveNorm) = 0;
};
```

- [x] Implement the drag as the control's own native mapping: the delta from the press point is converted by the widget's existing drag arithmetic into a normalised delta, and that delta is the depth.
- [x] Make an Alt-held gesture write `bipolar = true`, and let releasing Alt mid-drag flip it back, read live through `getCurrentModifiersRealtime()`.
- [x] Register a `watchTick` in `wireModulation` at a rate divisor of 1, repainting only while the focused modulator has an entry on this target.
- [x] Commit.

---

## Chapter 3 — The three widget families

Each family draws its own shape; none of them owns the gesture.

- [x] Make `KnobComponent` derive `Modulatable`, call the three handlers from its mouse methods, and implement the overlay as an arc segment on its existing value track between `baseNorm` and `reachNorm`, with a dot at `liveNorm`.
- [x] Make `TextLabelDraggableComponent` derive `Modulatable` and implement the overlay as a two-pixel track beneath the text, spanning the same two values, with the marker riding it.
- [x] Make `ButtonTextComponent` derive `Modulatable` and implement the overlay as an outline in the accent colour, brightened while `liveNorm` is above 0.5, which is the quantisation boundary the router uses.
- [x] Call `handleModulationMouseDown` after `handleParameterPopupClick` in each, so right-click keeps raising the popup.
- [x] Leave `BoxSliderVerticalComponent` and `BoxSliderHorizontalComponent` untouched: the harmonic bars are permanently not targets, and no other target uses either family.
- [x] Commit.

---

## Chapter 4 — Wiring the targets

Every owner names its own controls' targets, so nothing has to be looked up by string at runtime.

- [x] Wire `TuningComponent`'s five fields to `Osc1_Octave`, `Osc1_Semitone`, `Osc1_Cent`, `Osc1_CoarsePitch` and `Osc1_FrequencyOffset`.
- [x] Wire `HarmonicGlobalsComponent`'s three fields to `Osc1_HarmonicPhase`, `Osc1_HarmonicRandomize` and `Osc1_HarmonicCount`.
- [x] Wire `OutputSectionComponent`'s knob to `Osc1_OutputVolume`, its mute toggle to `Osc1_OutputMute` and its invert toggle to `Osc1_OutputPolarity`, and leave its value label bound to the same target as its knob.
- [x] Wire `AhdsrComponent`'s eight knobs to the eight `AmpEnv_*` targets, and their paired value labels to the same eight.
- [x] Wire `InsertSlotComponent`'s three depth fields per block through `insertDepthVolumeTarget`, `insertDepthPhaseTarget` and `insertDepthRatioTarget`.
- [x] ~~Wire each insert's five parameter controls through `insertParamTarget(block, index)`.~~ **Nothing to wire:** no insert slot draws a control for those five parameters yet, so the targets stay bound and unwired.
- [x] Wire `LfoComponent`'s rate field to `Lfo1_Rate`. **Timebase menu left unwired:** `MenuDropdownComponent` is a fourth widget family and chapter 3 covers three; `Lfo1_Timebase` is bound and the router reads it, so a control can be wired to it later without anything else moving.
- [x] Leave the insert slots' target toggles and the grid controls unwired, since neither is a declared target.
- [x] Add a `ModulationGestureTests` case asserting every declared `ModTarget` is wired by exactly one widget, walking the editor's children, so a target added without a control fails a test.
- [x] Commit.

---

## Chapter 5 — The compact bar

The always-present grab handle, in the 28 px already reserved for it.

- [x] Create `ModulationChipComponent`: a title-only card drawing its source's name, filled with that source's type accent, and reading pressed while armed.
- [x] Create `ModulationBarComponent`: a row of chips built from the registered sources, laid out left to right at the config's chip width and gap.
- [x] Make a chip click call `ModulationUiState::arm`, which toggles, so clicking the armed chip disarms.
- [x] Do not scroll or focus the wide rack from a chip click: nothing scrolls yet, and the coupling is a user setting whose default is deliberately not being invented here.
- [x] Add `std::unique_ptr<ModulationUiState> modulationUiState;` and `std::unique_ptr<ModulationBarComponent> modulationBar;` to `PluginEditor`.
- [x] Position the bar in `layoutModulatorDock()` across the strip already reserved at `Constants::modulatorAssignBarHeight`, replacing the comment that says it is laid out and left empty.
- [x] Give `PluginEditor` a `keyPressed` override that disarms on Escape, and make it want keyboard focus.
- [x] Make a mouse-down anywhere in the editor that is not a `Modulatable` disarm, which is the vision's stated exit.
- [x] Extend `EditorLayoutTests` so the bar's height is asserted against `modulatorAssignBarHeight` rather than the strip being asserted empty.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 6 — Gesture tests

The gesture rules are decidable without a mouse, so they are tested rather than eyeballed.

- [x] Write `ModulationGestureTests.cpp` covering:
  - [x] An armed drag on an unassigned control creates one assignment with the drag's signed depth.
  - [x] An armed drag on a control the armed modulator already drives adjusts that entry and adds none.
  - [x] An armed drag on a control another modulator drives leaves the other entry untouched.
  - [x] A Shift drag with no entry for the focused modulator changes nothing, whether or not another modulator is present.
  - [x] A Shift drag with an entry adjusts its depth and never its bipolarity unless Alt is held.
  - [x] Alt during either gesture writes a bipolar assignment.
  - [x] Arming sets focus, and disarming leaves focus where it was.
  - [x] Arming the armed chip disarms.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 7 — Documentation

- [x] Write `docs/human-documentation/src/Modulation/Modulatable.md`, recording the opt-in wiring and why the mixin is not a per-widget implementation.
- [x] Write `.../ModulationUiState.md`, recording why it is per instance rather than a singleton, and why focus and arming are separate.
- [x] Write `.../ModulationBarComponent.md` and `.../ModulationChipComponent.md`.
- [x] Update `docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md` with the entry-less tick and why it is not a second timer.
- [x] Update `docs/structure.md`.
- [x] Replace the "Shift → modulation-related interactions (exact behavior TBD)" bullet in `docs/conventions.md` with the settled rule: Shift+drag adjusts the focused modulator's own entry on that control and does nothing when it has none, so Shift never creates and never removes.
- [x] Record in the same entry that Alt keeps its snap-inversion meaning inside a curve editor and its bipolar meaning on a parameter control, because the surfaces differ — the reasoning the Shift+wheel entry already uses.
- [x] Add `docs/glossary.md` entries for **armed modulator**, **modulation focus** and **armed drag**.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [x] Commit.

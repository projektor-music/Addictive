# Effects Polish 7 — Modulation Display

Gives the assignment bar's chips a background bar, keeps the parameter popup open while it is worked in, and redraws on-control modulation so a negative depth is visible.

## Status

- **Finished 2026-10-18.**
- Order: fxp-1-canvas-fixes → fxp-2-nodes-and-endpoints → fxp-3-visualizers → fxp-4-editor-windows → fxp-5-standard-header → fxp-6-window-detach → **fxp-7-modulation-display**.
- Last completed: chapter 4.
- Next: none; the effects-polish set is finished.
- Drift: none; the OvertoneComponent and EffectsCanvas screenshots changed only in their knob arcs and were approved.
- Unit tests pass except `UserSettingsManager`'s standalone keyboard default, which depends on this machine's saved settings.

## Settled decisions

- A rounded background bar fills the assignment bar's padded row, 4 px below the strip's top and 4 px above its bottom (2026-10-17 question round).
- Each chip's bottom edge rises 3 px while its top stays, so the bar shows below every chip and in the gaps (TODO 2026-10-17, later testing).
- The parameter popup closes only on a press outside it; pressing anything inside it, a modulator row included, works that control instead (TODO 2026-10-17, later testing).
- A press outside still commits the typed value first, and a refused value keeps the popup open, as clicking away did before.
- Every knob's value arc is grey (`Text_alt`), the amp envelope's included, so the accent always means modulation (2026-10-17 question round).
- A focused modulator's band draws in its accent at 50 % opacity and the live position in white, stacked over the grey value, on knobs and draggable fields alike (TODO 2026-10-17, later testing).
- A modulated latching button's outline is white while the modulation turns it on and accent at 50 % while it is off (2026-10-17 question round).
- The box sliders keep their colours, since none of them is a modulation target.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationBarConfig.h` | Background, outline, width and rounding fields. |
| `src/Modulation/ModulationBarComponent.h` / `.cpp` | `paint()`. |
| `src/Graphics/Units/ParameterPopupComponent.h` / `.cpp` | Outside-click watcher; focus loss no longer closes. |
| `src/Graphics/Components/ParameterEditable.cpp` | Comment only. |
| `src/Modulation/Modulatable.h` / `.cpp` | `bandOpacity`, the marker colour argument. |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` | New overlay colours. |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` / `.cpp` | New overlay colours. |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` | New overlay colours. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Keys and entries below. |
| `src/Tests/UnitTests/ParameterPopupModulationTests.cpp` | One test. |
| `res/manual/modulation.md`, `parameter-popup.md` | Sentences below. |
| `docs/conventions.md`, `docs/human-documentation/src/...` | Chapter 4. |

---

## Chapter 1 — A background bar behind the chips

The chips floated on the dock's own background with nothing marking the row they belong to.

Not testable: a drawing and a size, verified by eye.

### Declaration — `ModulationBarConfig`, constructor and fields

```cpp
/**
    @param chipKey         Key shared by every chip the bar builds.
    @param backgroundKey   Key for the background bar's fill.
    @param outlineKey      Key for the background bar's outline.
    @param chipWidth       Pixel width of one chip.
    @param chipGap         Pixels between two chips.
    @param outlineWidth    The background bar's outline stroke width in pixels.
    @param outlineRounding The background bar's corner radius in pixels.
    @param paddingKey      Key for the inset between the bar's bounds and the row of chips, which is also where the background bar is drawn, or std::nullopt for none.
*/
ModulationBarConfig(ConfigKeys::ModulationChipType chipKey,
                    ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                    int chipWidth, int chipGap, float outlineWidth, float outlineRounding,
                    std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

[[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
[[nodiscard]] ConfigKeys::StateColorType getOutlineKey() const { return outlineKey; }
[[nodiscard]] float getOutlineWidth() const { return outlineWidth; }
[[nodiscard]] float getOutlineRounding() const { return outlineRounding; }

// private, in this order
ConfigKeys::ModulationChipType chipKey;
ConfigKeys::StateColorType backgroundKey;
ConfigKeys::StateColorType outlineKey;
int chipWidth;
int chipGap;
float outlineWidth;
float outlineRounding;
std::optional<ConfigKeys::EdgeType> paddingKey;
```

### Declaration — `ModulationBarComponent` (public), added

```cpp
/** Fills the padded row with the background bar and strokes its outline; the chips draw over it. */
void paint(juce::Graphics& g) override;
```

- [x] Rewrite `ModulationBarConfig`'s constructor, getters, members and `describeFields()` to the declaration above, `describeFields()` listing all eight in member order with `FieldBounds::nonNegative()` on the four numbers.
- [x] `ConfigKeys::StateColorType`: add `ModulationBar_Background` ("Fill of the assignment bar's background bar") and `ModulationBar_Outline` ("Outline of the assignment bar's background bar") beside `ModulationChip_Text`.
- [x] Register `ModulationBar_Background` as `StateColorConfig(ColorManager::Background_1)` and `ModulationBar_Outline` as `StateColorConfig(ColorManager::Foreground_3)`.
- [x] The `ModulationBar` entry becomes `ModulationBarConfig(ModulationChip, ModulationBar_Background, ModulationBar_Outline, 84, 6, 1.0f, 3.0f, ModulationBar_Padding)`.
- [x] `ModulationChip_Margin` becomes `EdgeConfig(0, 0, 3, 0)`, which lifts each chip's bottom 3 px inside its unchanged 20 px slot.
- [x] `paint()`: `area = getContentBounds().toFloat()`; fill `area` rounded by `getOutlineRounding()` in the background colour, then stroke `area.reduced(getOutlineWidth() * 0.5f)` with the same rounding in the outline colour, both resolved through `ConfigFactory` and `ColorManager` as `PanelComponent::paint()` does.
- [x] Commit.

## Chapter 2 — The parameter popup closes only on an outside press

The value field's focus loss closed the popup, so pressing a modulator row's depth field, polarity toggle or remove button inside it closed it too.

Testable under rule 1 (a reported bug): which presses count as inside.

### Declaration — `ParameterPopupComponent` (public), added

```cpp
/** Whether a press on `pressed` lands in a parameter popup or any of its children, a popup raised from inside one included; false for nullptr. */
[[nodiscard]] static bool isInsideAnyPopup(const juce::Component* pressed) noexcept;

/** Starts watching for outside presses once parented, a message-loop turn later so the opening press is not one, and stops when unparented. */
void parentHierarchyChanged() override;
```

### Declaration — `ParameterPopupComponent` (private), added

```cpp
/** Commits and dismisses the popup when a press lands outside every parameter popup. */
class OutsideClickWatcher  : private juce::MouseListener
{
public:
    /** Stores `owner` by reference; the watcher is its member, so it cannot outlive it. */
    explicit OutsideClickWatcher(ParameterPopupComponent& owner);

    /** Stops listening if still active, so no global listener outlives this object. */
    ~OutsideClickWatcher() override;

    /** Begins listening to every press on the desktop. Idempotent. */
    void start();

    /** Stops listening. Idempotent. */
    void stop();

private:
    void mouseDown(const juce::MouseEvent& event) override;

    ParameterPopupComponent& owner;
    bool listening = false;

    JUCE_DECLARE_NON_COPYABLE(OutsideClickWatcher)
};

OutsideClickWatcher outsideClickWatcher { *this };
```

- [x] Test first, in `ParameterPopupModulationTests`: "a press inside the popup or on a modulator row is not an outside press" — with one `AmpEnv` assignment on `listedTarget`, `isInsideAnyPopup()` is true for the popup, for its `ModulationRowComponent` child and for that row's first child, and false for a free-standing `juce::Component` and for nullptr.
- [x] `isInsideAnyPopup()`: `pressed != nullptr && (dynamic_cast<const ParameterPopupComponent*>(pressed) != nullptr || pressed->findParentComponentOfClass<ParameterPopupComponent>() != nullptr)`.
- [x] `OutsideClickWatcher` mirrors `MenuListComponent::OutsideClickWatcher`'s `start()`, `stop()` and destructor; its `mouseDown()` returns when `isInsideAnyPopup(event.originalComponent)`, else calls `owner.commit()` and, when that succeeds and `owner.onDismiss` is set, `owner.onDismiss()`.
- [x] `parentHierarchyChanged()`: when parented, `juce::MessageManager::callAsync` with a `SafePointer` to this popup that calls `outsideClickWatcher.start()` if the popup is still parented; when unparented, `outsideClickWatcher.stop()` at once.
- [x] The value field's `onFocusLost` calls `commit()` alone, and its comment becomes "Focus moving elsewhere commits without closing; only a press outside the popup closes it."
- [x] The constructor's "Enter commits, Escape cancels, clicking away commits" comment stays; the class doc adds "It closes on a press outside it, never on one inside it."
- [x] `ParameterEditable::raiseParameterPopup()`'s "a click elsewhere has already moved it" comment becomes "a press outside leaves it wherever that press put it."
- [x] Commit.

## Chapter 3 — Grey value, accent band, white position

A negative band lay inside the accent value arc in the same accent, so it could not be seen.

Not testable: colours, verified by eye.

### Declaration — `Modulatable`, added (public) and changed (protected)

```cpp
/** The opacity every family draws the focused modulator's accent band at. */
static constexpr float bandOpacity = 0.5f;

/**
    Draws this family's own excursion display.

    (the existing contract paragraphs, unchanged)

    @param g         the context, already clipped to this widget.
    @param accent    the focused modulator's type accent, for the band at bandOpacity.
    @param marker    the live position's colour, the palette's white.
    @param fromNorm  one end of the band the modulation covers, 0..1.
    @param toNorm    the other end, 0..1, which may sit either side of fromNorm.
    @param liveNorm  the current modulated value, 0..1, for the marker.
*/
virtual void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                    float fromNorm, float toNorm, float liveNorm) = 0;
```

- [x] `Modulatable::paintModulation()` passes `ColorManager::getInstance().get(ColorManager::White)` as `marker`, including `Core/Managers/ColorManager.h` in `Modulatable.cpp`.
- [x] `KnobComponent`, `TextLabelDraggableComponent` and `ButtonTextComponent` take the new signature in header and body.
- [x] `KnobComponent.cpp`: delete `modulationArcOpacity`; the band uses `accent.withAlpha(Modulatable::bandOpacity)` and the live dot uses `marker`.
- [x] `TextLabelDraggableComponent.cpp`: delete `modulationTrackOpacity`; the track uses `accent.withAlpha(Modulatable::bandOpacity)` and the square marker uses `marker`.
- [x] `ButtonTextComponent.cpp`: delete `modulationRestOpacity`; the outline is `marker` when `liveNorm > booleanBoundary`, else `accent.withAlpha(Modulatable::bandOpacity)`.
- [x] `AhdsrKnob_ValueDisplay` and `OutputKnob_ValueDisplay` become `StateColorConfig(ColorManager::Text_alt)`.
- [x] Rewrite any sentence in the three widgets' headers or bodies that calls the value arc or the marker accent, one sentence each.
- [x] Commit.

## Chapter 4 — Manual, docs and verification

- [x] `res/manual/modulation.md`, the Modulation section's Advanced band: "A control's own value draws in grey; the focused modulator's range shows over it in that modulator's colour, and a white mark shows where the modulation is right now."
- [x] `res/manual/parameter-popup.md`, the Parameter Popup section's Advanced band: "The popup stays open while you work inside it, and closes when you click anywhere outside it."
- [x] `docs/conventions.md`, a new subsection "Modulation display colours (settled 2026-10-17)": every knob's value arc is grey so the accent always means modulation; the focused band is accent at 50 %; the live position is white; a modulated button's outline is white when on and accent at 50 % when off.
- [x] Append one sentence per decision above to the mirrored docs of `ModulationBarComponent`, `ModulationBarConfig`, `ParameterPopupComponent`, `Modulatable`, `KnobComponent`, `TextLabelDraggableComponent` and `ButtonTextComponent` under `docs/human-documentation/src/`, without reading them.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes, including the new test.
- [x] `python scripts/run_screenshot_tests.py` once; approve every key whose only change is the grey knob arcs or the chip bar.
- [x] Commit, tick, and set Status to finished.

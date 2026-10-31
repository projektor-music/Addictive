# gm-6: Cable strip

⛔ Do not start until gm-5 is finished; order: gm-1 to gm-12.

Adds the OSC tab's cables from generators to the fixed slots M1 to M8.

Design: `docs/plugin-vision.md` §4.2 "Cable strip on the OSC tab".

## Status

- **Finished** 2026-10-31.
- Last completed: chapter 3.
- Next: nothing in this plan.
- Drift: the strip starts 10 px over the generators' right edge and paints and owns the output nodes itself, so `OvertoneComponent` reports a centre rather than handling a drag; the keyboard arm lands on the strip through `OvertoneComponent::onArmCable`; a moved cable dropped on nothing is removed.
- Screenshot: every key passes, and none of them renders the strip.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Routing/GeneratorCables.h/.cpp` | New: the one writer of the cable entry. |
| `src/Generate/Routing/RoutingStripComponent.h/.cpp` | New: slots, cables and gestures. |
| `src/Generate/Routing/RoutingStripConfig.h` | New. |
| `src/Effects/Canvas/CableLayerComponent.h/.cpp`, `src/Graphics/Util/CablePath.h` | Bezier moved to one shared function. |
| `src/Generate/GeneratorListComponent.h/.cpp` | Reports output-node positions. |
| `src/Generate/Overtone/OvertoneComponent.h/.cpp` | The output node. |
| `src/PluginEditor.h/.cpp` | Lays out list, strip and scroll bar. |
| `src/Generate/GeneratorRoster.cpp` | Default cable on add; clear on remove. |
| `src/Graphics/Configs/*` | Keys. |
| `res/manual/` | Routing Cables, Matrix Slot. |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | Cable state. |

## Layout spec

Sizes at 1300 × 700, tab area 321 tall.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Generator column | tab width less 97 | 5 left | as today | | |
| Output node | 10 × 10 circle on the generator's right edge, vertically at the output module's centre | | | | |
| Bridge | 44 wide, full height | 0 | | | cables only |
| Slot box | 32 wide × 24 tall, outlined like Audio Out | 8 between slots | 4 | 11 mono | "M1" |
| Connection dots | 4 × 4, stacked in a 6 wide column left of the slot, one per cable | 1 between | | | |
| Scroll bar | overlay, right 8 px of the tab | | | | |

- Sum across: 5 margin + 1203 generator + 44 bridge + 6 dots + 32 slot + 2 gap + 8 bar = 1300, and the generator's lost 87 px come from the harmonic editor and waveform, the row's flexible members.
- Sum down: 8 × 24 + 7 × 8 = 276 of 321, centred with 22 above and 23 below.
- Budget at the minimum tab height of 200: slots stay 24 and gaps fall to 1, giving 199; below that the slot height is the floor, so `minTabAreaHeight` holds.
- Budget at the minimum width: `layoutRow()`'s scale step applies to the strip as a fixed-width child.

## Chapter 1: State

```cpp
// src/Generate/Routing/GeneratorCables.h
/** The cables from generators to matrix slots: the one writer of mix_generator_cables. Message thread. */
class GeneratorCables
{
public:
    explicit GeneratorCables(DomainStateRegistry& domainState);

    /** Whether `generator` feeds `slot`. */
    [[nodiscard]] bool isConnected(int generator, int slot) const;

    void connect(int generator, int slot);
    void disconnect(int generator, int slot);

    /** Every slot `generator` feeds, ascending. */
    [[nodiscard]] std::vector<int> slotsOf(int generator) const;

    /** Every generator feeding `slot`, ascending. */
    [[nodiscard]] std::vector<int> generatorsOn(int slot) const;

    /** `generator` back to its one default cable. */
    void resetToDefault(int generator);

    /** Removes every cable of `generator`. */
    void clear(int generator);

    [[nodiscard]] DomainStateRegistry::Handle getHandle() const noexcept { return entry; }

private:
    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle entry;
};
```

- [x] Write the tests first in `MixerEngineTests`, rule 1 state: connect is idempotent, default N → MN, `clear` silences, and a removed generator's slot comes back at its default on re-add.
- [x] Implement it, and call it from `GeneratorRoster::add` and `remove`.

## Chapter 2: Strip

The slots stay still, and the cables follow the scroll.

```cpp
// src/Generate/Routing/RoutingStripComponent.h
/**
    The slots M1 to M8 and every cable, in the fixed area right of the scrolling generators.

    Cables are clipped to this component and the bridge; a cable from a scrolled-off generator runs out of the top or bottom edge.
    Message thread.
*/
class RoutingStripComponent final : public BaseComponent
{
public:
    /** Every reference must outlive this. */
    RoutingStripComponent(ConfigKeys::RoutingStripType key, GeneratorCables& cables, DomainStateWatcher& watcher);

    /** Removes the cable watch. */
    ~RoutingStripComponent() override;

    /** Asks for `generator`'s output node in this component's space; nullopt when not held. */
    std::function<std::optional<juce::Point<float>>(int generator)> nodePosition;

    /** Called with a clicked slot. */
    std::function<void(int slot)> onSlotClicked;

    /** Redraws after a scroll, a size or a roster change. */
    void refreshCables();

    /** The cable under the point, as (generator, slot). */
    [[nodiscard]] std::optional<std::pair<int, int>> cableAt(juce::Point<float> point) const;

    /** Which node a drag starts from or ends on: an output node or a slot. */
    [[nodiscard]] std::optional<int> slotAt(juce::Point<float> point) const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
};
```

- [x] Move `CableLayerComponent::cablePath` into `CablePath::between()` and use it in both places.
- [x] Take the Effects tab's gestures from `EffectsCanvasComponent`: drag from a node to draw, drag a cable's end to move it, Alt-hover highlights and Alt-click deletes.
- [x] Draw the strip above the viewport so cables cross the bridge, using `hitTest()` to pass clicks on a generator through.
- [x] Have the output node start a drag through `OvertoneComponent`'s `outputNodeBounds()`, and wire `ViewportVerticalComponent::onVisibleAreaChanged` to `refreshCables()`.
- [x] Have `onSlotClicked` select the Mix tab; gm-7 adds the row glow.
- [x] Give keyboard navigation Ctrl+L on a generator to arm a cable, arrow keys to pick a slot, Enter to connect, and Delete on a focused slot to drop its cables, matching the canvas keys.

## Chapter 3: Close

Geometry and gestures are verified by eye: not testable beyond chapter 1.

- [x] Add manual entries with `ManualAnchors`, and run `ManualCoverageTests`.
- [x] Add the strip's scrollbar rule to `docs/design-standard.md`: the OSC tab's bar sits beyond its fixed routing strip.
- [x] Remove `OutputSectionComponent`'s header comment saying routing has no editor outside the Mix tab.
- [x] Mark I12's remaining text in vision §4.1 replaced, which was done on 2026-10-31.
- [x] Run `LayoutLintTests` and every unit test, run the screenshot suite once, and check the images against the design standard.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py` and `check_doc_links.py`, and commit `feat(generate): cables into the matrix slots`.

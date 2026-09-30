# Testing round three — 2026-09-23

Seven items from the third testing round in `TODO.txt`, each traced to the code that causes it.

## Status

- **Last completed:** every chapter and the closing-out, 2026-09-30; the plan is finished and only the
  manual checks below remain.
- **Next:** nothing; the developer's manual pass.
- **Drift:** `OvertoneEngine`'s readers are `ModulatedRead`, not `ModulationRouter::Reader`;
  `HarmonicGlobalsConfig` has no mirrored doc to update; the clip toggles are wired to their
  modulation targets like mute and invert; `DomainStateRegistryTests`' entry count rose to 23.
- **Results:** the null tests moved nothing (their two unapproved and one hand-flipped cases are
  unchanged), and the screenshot keys `OvertoneComponent` and `EffectsStripComponent` moved,
  awaiting the developer's approval.
- **Decisions taken, so nothing below is open:** a mode is labelled with the note it starts on and
  the scale menu is rebuilt when the key moves; the LFO's type doubles to 22px and the graph grows to
  87px by reclaiming padding rather than by the card growing; the randomization indicator is a fixed
  centre line with a rectangle around it, always drawn rather than shown only during a drag; and hard
  clip and soft clip are modulation targets, the way mute and polarity already are.
- **Settled earlier and not reopened here:** the LFO card and the anchor card keep their 209 height
  and the dock keeps its 270 stack.
- **The previous plan**, `2026-09-22_testing-round-fixes.md`, now sits in `docs_old/plans/`; only
  its manual checks for chapters 7 to 11 are outstanding.

## The defect behind three of these items

`LayoutParticipant::resolveTextHeight()` caps a config's authored text height at its content box's
height, so a label authoring 11px into an 11px band with a 2px margin renders at **7px**.

That is why the LFO's labels read as tiny and sit low in a band that looks half empty, and it is why
"multiply this by 1.25" cannot be done by changing the authored number alone. Chapters 3 and 4 each
fix the band before they change the number, so the authored value is what reaches the screen.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Graphics/Components/Interactive/MenuListComponent.cpp` | 1 | A leaf row closes the open submenu on hover. |
| `src/Core/MusicalScale/MusicalScale.h` / `.cpp` | 2 | `modeRootSemitone()`, and `modeName()` takes a key. |
| `src/Graphics/Units/MusicalScaleComponent.h` / `.cpp` | 2 | The scale menu is rebuilt when the key moves. |
| `src/Tests/UnitTests/MusicalScaleTests.cpp` | 2 | One case on a rotation's root. |
| `src/Graphics/Configs/ConfigFactory.cpp` | 2–7 | Every authored number this plan moves. |
| `src/Graphics/Configs/ConfigKeys.h` | 5, 6, 7 | The LFO's snap keys, the clip panel's keys, the phase line's key. |
| `src/Modulation/Lfo/LfoConfig.h` | 5 | `menuWidth` and `rateFieldWidth` are dropped. |
| `src/Modulation/Lfo/LfoComponent.cpp` | 5 | Three equal columns, and the arrow moves in off the right edge. |
| `src/Graphics/Components/CurveEditorComponent.h` / `.cpp` | 4, 5 | The strip rises above the padding, the snap column takes the slack, the toggle reads On/Off. |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` | 5 | `setLabel()`. |
| `src/Graphics/Configs/Units/OutputSectionConfig.h` | 6 | The clip panel's key, the pair's row height, its padding. |
| `src/Graphics/Units/OutputSectionComponent.h` / `.cpp` | 6 | Two toggles side by side, two more in a sub-panel below. |
| `src/Core/Parameters/DomainStateConfigs.h` | 6 | `oscHardClipID` and `oscSoftClipID`. |
| `src/Modulation/ModulationTargets.h` | 6 | Two targets in block 3. |
| `src/Modulation/ModulationRouter.cpp` | 6 | Both entries bound. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | 6 | The clip stage, after mute and polarity. |
| `src/Tests/UnitTests/OvertoneEngineOutputTests.cpp` | 6 | New; two cases on the clip curves. |
| `src/Tests/UnitTests/DomainStateRegistryTests.cpp` | 6 | Both new entries resolve. |
| `src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h` / `.cpp` | 7 | The envelope band becomes a centre line and a rectangle. |
| `src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h` | 7 | The phase line's key and width. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 5, 6, 7 | Every round-trip whose config gains or loses a field. |
| `docs/conventions.md` | 3, 5 | Two settled rules. |
| `docs/lessons.md` | 3 | The text-height cap. |
| `docs/human-documentation/src/...` | all | The mirrored doc of every file whose design reasoning moves. |

---

## Chapter 1 — A menu closes its submenu when the pointer moves to a leaf

`MenuListComponent::setNodes()` assigns `onHoverEnter` on folder rows only, so a submenu opened from
one folder stays open while the pointer sits on a leaf that has none of its own.

- [x] Assign `onHoverEnter` on the leaf branch of `setNodes()`, beside the existing `onClick`:

```cpp
            // A leaf has no submenu of its own, so pointing at one means the pointer has left every
            // folder -- and a chain left open under it claims rows the pointer is nowhere near.
            row->onHoverEnter = [this] { closeSubmenu(); };
```

- [x] Leave the folder branch exactly as it is: it already opens its own submenu, and `openSubmenu()`
  closes whichever one was open before it.
- [x] State in `setNodes()`'s header doc that hovering a leaf closes the open chain, so the open
  folder always agrees with where the pointer is.
- [x] Not testable: the gesture is a mouse-enter on a row inside a floating list, which a headless run
  has no pointer to raise.
- [x] Update `docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`.
- [x] Commit.

---

## Chapter 2 — A mode names the note it starts on

`MusicalScale::modeName()` answers "Mode 3" for every collection but the diatonic one, which names a
rotation without saying anything about it.

### The model

- [x] Add to `MusicalScale`'s public section, beside `modeName()`:

```cpp
    /**
        The semitone `mode` starts on, measured from `scale`'s own first degree.

        Rounded from the collection's cents, which is exact for every v1 collection and the nearest
        semitone for a microtonal one added later -- a note name has no finer resolution to report,
        so rounding here is the honest place for it.

        @param scale The collection the rotation belongs to.
        @param mode  The rotation index, wrapped the way modeName() wraps it.
    */
    [[nodiscard]] static int modeRootSemitone(Scale scale, int mode);
```

```cpp
int MusicalScale::modeRootSemitone(const Scale scale, const int mode)
{
    const auto collection = collectionFor(scale);

    if (collection.size <= 0 || collection.rotations <= 0)
        return 0;

    const int rotation = ((mode % collection.rotations) + collection.rotations) % collection.rotations;

    return (int) std::lround((double) collection.cents[(size_t) rotation] / 100.0);
}
```

- [x] Add `#include <cmath>` to `MusicalScale.cpp` if it is not already there.
- [x] Add a `key` parameter to `modeName()`, last, so the compiler names its two call sites:

```cpp
    /**
        `mode`'s display name, with the note it starts on given `key`.

        The note rather than a degree number, because a degree number is the mode index again and
        that is exactly the complaint this answers. It means a label depends on the key, so a caller
        showing these has to rebuild them when the key moves.

        @param scale The collection the rotation belongs to.
        @param mode  The rotation index, wrapped rather than rejected.
        @param key   The scale's key, 0..11, as keyName() numbers them.
    */
    [[nodiscard]] static juce::String modeName(Scale scale, int mode, int key);
```

- [x] Build the suffix once in `modeName()`, after `rotation` is wrapped and after the
  single-rotation early return — a collection with one rotation starts on the key by definition:

```cpp
    // keyName() wraps its own argument modulo twelve, so the sum needs no wrap of its own here.
    const juce::String root = " (Root: " + keyName(key + modeRootSemitone(scale, rotation)) + ")";
```

- [x] Append `root` to both naming branches: the diatonic names keep their dual labels, so Dorian
  reads "Dorian (Root: D)".

### The menu

- [x] Give `MusicalScaleComponent::buildScaleNodes()` a key parameter, keeping it static:

```cpp
    /**
        The scale menu's nodes, with every rotation named for the note it starts on given `key`.

        Takes the key rather than reading it, so the one caller that rebuilds these decides when that
        read happens -- a builder reading state would build from whatever the entry held at the
        moment it ran rather than from the value that triggered the rebuild.

        @param key The scale's key, 0..11.
    */
    [[nodiscard]] static std::vector<MenuNode> buildScaleNodes(int key);
```

- [x] Move `keyHandle`'s `resolve()` above the `scaleMenu` construction and build the menu with
  `buildScaleNodes(juce::roundToInt(domainState.get(keyHandle, 0)))`.
- [x] Add one member, declared beside the handles:

```cpp
    // The key the scale menu's labels were built for. Seeded to a value no key can hold, so the
    // first refresh always rebuilds rather than depending on what the constructor happened to read.
    int labelledKey = -1;
```

- [x] Rebuild at the top of `refreshFromState()`, before its existing `setSelectedId()` calls, since
  `setNodes()` clears the selection and those calls are what put it back:

```cpp
    const int key = juce::roundToInt(domainState.get(keyHandle, 0));

    // Rebuilt only when the key actually moved: setNodes() throws every row away, and doing that on
    // a 15 Hz poll would close an open menu under the pointer.
    if (key != labelledKey)
    {
        labelledKey = key;
        scaleMenu->setNodes(buildScaleNodes(key));
    }
```

- [x] Leave `scaleMenu->onSelect` untouched: `setNodes()` does not fire it, and no leaf id changes.
- [x] Leave `MusicalScaleMenuDropdown`'s column range at 130..220: "Major (Ionian) (Root: C#)" is
  the longest row it can now be asked for and it measures under that ceiling at 13px.
- [x] Add one `MusicalScaleTests` case — rule 1's "tuning math" — asserting that every rotation of
  every collection reports the root its own degree implies, and that the named note equals the key
  transposed by that many semitones.
- [x] Run `python scripts/run_unit_tests.py --filter MusicalScale`.
- [x] Update `docs/human-documentation/src/Core/MusicalScale/MusicalScale.md` and
  `src/Graphics/Units/MusicalScaleComponent.md`.
- [x] Commit.

---

## Chapter 3 — A label renders the height it authors

`HarmonicGlobalsTextLabelStatic` authors 11px into a 14px band with a 2px margin, so
`resolveTextHeight()` caps it at 10 — and every "make this bigger" is invisible until the band holds
the number.

- [x] Change `HarmonicGlobalsTextLabelStatic_Margin` in `ConfigFactory` from `EdgeConfig(2)` to
  `EdgeConfig(2, 0)`, keeping the horizontal inset and dropping the vertical one.
- [x] Raise `HarmonicGlobalsTextLabelStatic`'s text height from 11 to 14, which is 11 x 1.25 rounded
  up, commented: the band is 14 and carries no vertical margin, so 14 is what reaches the screen.
- [x] Leave `HarmonicGlobalsConfig`'s `labelHeight` at 14 — the band already held the larger number,
  and the slot has 44px of slack either way.
- [x] Raise `WaveformDisplayConfig`'s `labelHeight` in `ConfigFactory` from 11 to 14, which sizes the
  band and the font together; that label is measured against the panel's whole content box, so it was
  already rendering the number it authored.
- [x] Rewrite that entry's "The label is Small and 11px" comment to say 14px.
- [x] Append to `docs/conventions.md` under the box-model rules: a config's text height is a maximum
  capped by the content box, so a label's band must be at least its authored height plus its vertical
  margin or the authored number is silently not what renders.
- [x] Record the discovery in `docs/lessons.md` via `python scripts/manage_lessons.py`: a text height
  is a ceiling rather than a size, so raising one does nothing until its band grows too.
- [x] Not testable: whether 14px reads correctly beside an 18px field is verified by eye.
- [x] Update `docs/human-documentation/src/Graphics/Configs/Units/HarmonicGlobalsConfig.md` and
  `src/Generate/Overtone/Units/WaveformDisplayComponent.md`.
- [x] Commit.

---

## Chapter 4 — The LFO card's type doubles and its graph grows

The LFO's labels author 11px into an 11px band with a 2px margin, so they render at 7px, and 18px of
padding stacks between the card's header and the first of them.

### The numbers

The card stays 209 tall and the dock stays 270; every pixel below comes from padding this card was
already spending.

| Band | Now | After |
|---|---|---|
| Card padding, top and bottom | 8 | 4 |
| Editor padding, top and bottom | 10 | 2 |
| Label text, as rendered | 7 | 22 |
| Label band, each of the two | 11 | 22 |
| Grid strip | 33 | 44 |
| **Plot** | **85** | **87** |

- [x] Change `LfoCard_Padding` in `ConfigFactory` from `EdgeConfig(8)` to `EdgeConfig(4, 8, 4, 8)`,
  commented: the card's sides keep their inset and its vertical bands give theirs to the graph.
- [x] Change `LfoCurveEditor_Padding` from `EdgeConfig(10)` to `EdgeConfig(2, 10, 2, 10)`.
- [x] Leave `CurveEditor_Padding` at `EdgeConfig(10)`: the remap editor has no strip, and its handles
  need the band on every side.
- [x] Change `LfoTextLabelStatic_Margin` and `CurveEditorTextLabelStatic_Margin` from `EdgeConfig(2)`
  to `EdgeConfig(2, 0)`.
- [x] Raise both `LfoTextLabelStatic` and `CurveEditorTextLabelStatic` from 11 to 22.
- [x] Raise `LfoConfig`'s `labelHeight` in the `Lfo` entry from 11 to 22.
- [x] Raise `CurveEditorConfig`'s `labelHeight` in the `LfoCurveEditor` entry from 11 to 22, and its
  `gridStripHeight` from `22 + 11` to `22 + 22`.
- [x] Rewrite that entry's strip comment to say 44, and why: 22 of control row under 22 of label band,
  the same two bands the card's own bottom row is built from.

### The strip rises above the editor's padding

- [x] Replace `CurveEditorComponent::getGridStripBounds()`, so the strip takes the content box's X and
  width but the border box's Y:

```cpp
juce::Rectangle<int> CurveEditorComponent::getGridStripBounds() const
{
    const auto content = getContentBounds();
    const int height = juce::jmax(0, grid.has_value() ? config.getGridStripHeight() : 0);

    // The padding exists to stop a handle pinned to the plot's edge being drawn half outside, which
    // is a fact about the PLOT. Taking the strip from inside it spent that band twice and left these
    // labels sitting a full padding's depth below the card's header.
    return { content.getX(), getBorderBounds().getY(), content.getWidth(), height };
}
```

- [x] State on that function's header doc that the strip sits ABOVE the padding and the plot below it,
  so a reader knows the two are not carved from one rectangle.
- [x] Add the helper the plot needs, declared private:

```cpp
    /** The padding's top inset alone, which is what separates the grid strip from the plot. */
    [[nodiscard]] int topPaddingOf() const;
```

```cpp
int CurveEditorComponent::topPaddingOf() const
{
    return getContentBounds().getY() - getBorderBounds().getY();
}
```

- [x] Replace `getPlotBounds()`'s body so the plot starts below the strip's bottom plus that inset:

```cpp
juce::Rectangle<int> CurveEditorComponent::getPlotBounds() const
{
    auto content = getContentBounds();

    // setTop clamped at the content box's own bottom, so an editor squeezed shorter than its strip
    // loses the plot entirely rather than handing back a negative rectangle.
    content.setTop(juce::jlimit(content.getY(), content.getBottom(),
                                getGridStripBounds().getBottom() + topPaddingOf()));

    return content;
}
```

- [x] Run `python scripts/run_unit_tests.py --filter CurveEditor`, whose mapping cases read
  `getPlotBounds()` and are what catches the plot moving by the wrong amount.
- [x] Not otherwise testable: whether 22px type reads correctly on a 320px card is verified by eye.
- [x] Update `docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md`,
  `src/Modulation/Lfo/LfoConfig.md` and `src/Modulation/Lfo/LfoComponent.md`.
- [x] Commit.

---

## Chapter 5 — The LFO card's two rows are spaced and styled alike

The bottom row's three controls take authored widths and leave a 40px hole before the pop-out arrow,
they carry the shared curve-editor styling rather than the card's own, and the snap toggle says "Snap"
whether it is on or off.

### Three equal columns

- [x] Drop `menuWidth` and `rateFieldWidth` from `LfoConfig`, with both getters and both `@param`
  lines — nothing reads them once the row divides itself.
- [x] Keep `popOutButtonWidth`: the button is square and its width is its meaning, which is the one
  width in the row that is not the row's to decide.
- [x] State in `LfoConfig`'s class doc that the row's three controls take equal thirds of what the
  button leaves, so they line up with the grid strip's three columns above them.
- [x] Replace the bottom row's horizontal layout in `LfoComponent::resized()`:

```cpp
    // The arrow moved in off the right edge by one gap, so the row's last control is not flush
    // against the card's padding while everything else in the row is spaced.
    auto row = content;
    row.removeFromRight(rowGap);
    const auto buttonArea = row.removeFromRight(config.getPopOutButtonWidth());
    row.removeFromRight(rowGap);

    // Equal thirds of what is left, which lands each column on 88px at the reference width -- the
    // same 88 the grid strip's columns take, so the two rows line up down the card.
    const int columnWidth = juce::jmax(0, (row.getWidth() - 2 * rowGap) / 3);

    const auto triggerArea = row.removeFromLeft(columnWidth);
    row.removeFromLeft(rowGap);
    const auto timebaseArea = row.removeFromLeft(columnWidth);
    row.removeFromLeft(rowGap);
    const auto rateArea = row.removeFromLeft(columnWidth);
```

- [x] Apply the same removals to `labelRow`, taking the button's column and both gaps off its right
  first, so each label keeps the width of the control under it.
- [x] Give the strip's snap column the remainder rather than a third share, in
  `CurveEditorComponent::resized()`:

```cpp
    divisionsXField->setBounds(strip.removeFromLeft(width));
    strip.removeFromLeft(gridControlGap);
    divisionsYField->setBounds(strip.removeFromLeft(width));
    strip.removeFromLeft(gridControlGap);

    // The remainder rather than a third: "Grid Snap" is the longest of the three labels, and the two
    // division fields are the two that have to stay the same width as each other.
    snapToggle->setBounds(strip);
```

- [x] Do the same for `snapLabel` against the label band's own remainder.

### The card's own styling, and an On/Off toggle

- [x] Add `LfoSnapButton` to `ConfigKeys::ButtonTextType`, commented as the LFO grid strip's snap
  toggle, which takes the card's styling rather than the shared curve editor's.
- [x] Add `LfoSnapButton_Background` and `LfoSnapButton_Text` to `ConfigKeys::StateColorType`.
- [x] Declare both in `ConfigFactory`, with the Select entry a latching toggle needs:

```cpp
    stateColorConfigs.emplace(LfoSnapButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(LfoSnapButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
```

- [x] Add the style entry, matching the LFO dropdowns' font, outline and rounding so the card's four
  controls read as one family:

```cpp
    buttonTextConfigs.emplace(LfoSnapButton,
        ButtonTextConfig(LfoSnapButton_Background, LfoMenu_Outline, LfoSnapButton_Text,
                         FontManager::Main, 12, 1.0f, 3.0f, true,
                         std::nullopt, std::nullopt, LfoMenuDropdown_Margin));
```

- [x] Point the `LfoCurveEditor` entry's `divisionFieldKey` at `LfoTextLabelDraggable` and its
  `snapToggleKey` at `LfoSnapButton`, leaving the `RemapCurveEditor` entry on the shared keys.
- [x] Add `setLabel()` to `ButtonTextComponent`, beside `getLabel()`:

```cpp
    /**
        Replaces this button's text and repaints. Styling is unaffected.

        A label was fixed for the button's lifetime until the LFO's snap toggle needed to say what it
        is SHOWING rather than what it controls. A button whose text is state uses this; a button
        whose text is content still passes it once at construction and never calls this.

        @param newLabel The text to draw from now on.
    */
    void setLabel(const juce::String& newLabel);
```

```cpp
void ButtonTextComponent::setLabel(const juce::String& newLabel)
{
    label = newLabel.toStdString();

    repaint();
}
```

- [x] Rewrite `getLabel()`'s "Fixed for the button's lifetime" paragraph to say it is fixed unless
  `setLabel()` is called, keeping the rest of its reasoning intact.
- [x] Build the snap toggle with "Off" rather than "Snap" in `CurveEditorComponent`'s constructor.
- [x] Set its text wherever its state is set:

```cpp
void CurveEditorComponent::refreshSnapToggle()
{
    if (snapToggle == nullptr || ! grid.has_value())
        return;

    const bool on = domainState.get(grid->snapEnabled, 0) > 0.5f;

    // The button says what it IS and the label above it says what it controls, which is what a
    // toggle reading "Snap" in both states could not do.
    snapToggle->setLabel(on ? "On" : "Off");

    // dontSendNotification, or the write this is reporting would be written straight back.
    snapToggle->setToggleState(on, juce::dontSendNotification);
}
```

- [x] Call `refreshSnapToggle()` at the end of the toggle's own `onToggle`, after the `set()`, so the
  text follows a click rather than waiting for the next poll.
- [x] Change `snapLabel`'s text from "Snap" to "Grid Snap", so the three strip labels read "Grid X",
  "Grid Y" and "Grid Snap".
- [x] Append to `docs/conventions.md` under the widget rules: a latching toggle whose two states are
  not obvious from its styling alone names its state in its own text and its subject in its label.
- [x] Remove `LfoConfig`'s two dropped getters from its `ConfigFactoryTests` round-trip, which fails
  to compile until they go.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and
  `python scripts/run_unit_tests.py --filter CurveEditor`.
- [x] Not otherwise testable: whether the two rows line up is verified by eye.
- [x] Update `docs/human-documentation/src/Modulation/Lfo/LfoConfig.md`,
  `src/Modulation/Lfo/LfoComponent.md`, `src/Graphics/Components/CurveEditorComponent.md` and
  `src/Graphics/Components/Interactive/ButtonTextComponent.md`.
- [x] Commit.

---

## Chapter 6 — The output module gains hard and soft clip

The module's two toggles are stacked, and nothing between the oscillator's sum and the host bounds it,
so a patch louder than full scale leaves the plugin that way.

### The state and the targets

- [x] Add two entry ids to `DomainStateConfigs`, beside `oscPolarityID`:

```cpp
    /** Whether the oscillator's output is hard-clipped at full scale. Exclusive with the soft clip. */
    static inline juce::String oscHardClipID = "osc_hard_clip";

    /** Whether the oscillator's output is soft-clipped through a tanh curve. Exclusive with the hard one. */
    static inline juce::String oscSoftClipID = "osc_soft_clip";
```

- [x] Declare both in the entry table beside the two already there:

```cpp
            { ParameterScope::Oscillator1, oscHardClipID, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse },
            { ParameterScope::Oscillator1, oscSoftClipID, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse },
```

- [x] Add two targets to `ModulationTargets.h`'s block 3, taking the next two numbers:

```cpp
    Osc1_OutputHardClip = 35,
    Osc1_OutputSoftClip = 36,
```

- [x] Bind both in `ModulationRouter`'s constructor, beside the two existing output bindings.
- [x] Extend block 3's comment: all four of the output module's switches are targets, for the reason
  mute already is — gating the whole oscillator rhythmically is the wanted effect.
- [x] Add both ids to `DomainStateRegistryTests`'s resolve case, which is what catches a table entry
  added without an id or an id added without a table entry.

### The engine

- [x] Add two readers to `OvertoneEngine`'s private section, beside `outputMute` and `outputPolarity`,
  filled in the same `prepare()` block those two are filled in:

```cpp
    ModulationRouter::Reader outputHardClip;
    ModulationRouter::Reader outputSoftClip;
```

- [x] Add one pure static, public so it can be asserted without an engine:

```cpp
    /**
        `sample` shaped by whichever clip is engaged, or returned unchanged when neither is.

        Hard wins when both read engaged, which the module's own exclusion never produces and a pair
        of modulators can: two curves cannot both apply, and the harder of them is the one that still
        bounds the signal.

        @param sample the summed oscillator output, before the host sees it.
        @param hardOn whether hard clip is engaged.
        @param softOn whether soft clip is engaged.
    */
    [[nodiscard]] static double clipped(double sample, bool hardOn, bool softOn) noexcept;
```

```cpp
double OvertoneEngine::clipped(const double sample, const bool hardOn, const bool softOn) noexcept
{
    // Full scale rather than a configured ceiling: this is the output stage's own bound, and a
    // threshold below it would be a limiter -- a different control with a different name.
    if (hardOn)
        return juce::jlimit(-1.0, 1.0, sample);

    // tanh rather than a polynomial knee, because it is bounded everywhere and needs no branch at a
    // threshold -- the shape IS the curve, with nothing to keep in step above and below it.
    if (softOn)
        return std::tanh(sample);

    return sample;
}
```

- [x] Replace the output stage's return, so the clip is the last thing between the oscillator and the
  host:

```cpp
    const double polarised = output
                           * (outputPolarity.valueFor(ModulationRouter::voicelessIndex) >= 0.5f ? -1.0 : 1.0);

    // After polarity rather than before it: both curves are symmetric, so the order cannot change
    // the sound -- it is written this way round because the clip is the output stage's LAST word,
    // and a reader asking what leaves the oscillator should find it on the line that leaves.
    return clipped(polarised,
                   outputHardClip.valueFor(ModulationRouter::voicelessIndex) >= 0.5f,
                   outputSoftClip.valueFor(ModulationRouter::voicelessIndex) >= 0.5f);
```

- [x] Add `#include <cmath>` to `OvertoneEngine.cpp` if it is not already there.

### The module's face

- [x] Add `OutputClipPanel` to `ConfigKeys::PanelType`, commented as the lighter sub-panel behind the
  module's two clip toggles.
- [x] Add `OutputClipPanel_Background` and `OutputClipPanel_OutlineMain` to
  `ConfigKeys::StateColorType`, resolving in `ConfigFactory` to `ColorManager::Background_3` and
  `ColorManager::Transparent` — lighter than the module's own fill and with no border, so the pair
  reads as connected rather than as a second box.
- [x] Add `OutputClipPanel_Padding` to `ConfigKeys::EdgeType` as `EdgeConfig(4, 3)`.
- [x] Add the `PanelConfig` entry, headerless and flexible on both axes, sharing the module's own
  three interaction roles outright rather than declaring matching copies — the sub-panel is part of
  the module's chrome, which is the case the shared-role convention exists for:

```cpp
    // Its own background, because being LIGHTER than the module is the whole point of it; its own
    // outline, because Transparent is what makes the two toggles read as connected rather than
    // boxed. The other three are the module's own keys, shared outright: a sub-panel that drifted
    // from its parent's hover and selected colours would drift silently.
    panelConfigs.emplace(OutputClipPanel,
        PanelConfig(std::nullopt,
                    OutputClipPanel_Background, OutputClipPanel_OutlineMain,
                    OutputSectionPanel_OutlineAccent, OutputSectionPanel_Selected,
                    OutputSectionPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, OutputClipPanel_Padding));
```
- [x] Append three fields to `OutputSectionConfig`, last so no existing call site moves, with
  `getClipPanelKey()`, `getClipToggleHeight()` and `getClipPanelPaddingKey()`:

```cpp
    ConfigKeys::PanelType clipPanelKey;
    int clipToggleHeight;
    std::optional<ConfigKeys::EdgeType> clipPanelPaddingKey;
```

- [x] Document them as: the sub-panel the two clip toggles are drawn on, the pixel height of one of
  those toggles, and that sub-panel's own padding.
- [x] Pass `OutputClipPanel, 18, OutputClipPanel_Padding` in the `OutputSectionComponent` entry.
- [x] Leave `OutputSectionPanel` alone: it is fixed-width and FLEXIBLE-height, so it stretches to the
  generator row's cross axis and there is no authored height to raise.
- [x] Extend `OutputSectionConfig`'s "minimum comfortable height" paragraph by the new band —
  `clipToggleHeight * 2 + toggleSpacing` plus the sub-panel's own vertical padding — and state that
  the clip panel is taken off the bottom first, so it joins the toggles above the readout in the
  degradation order that paragraph already declares.
- [x] Add five members to `OutputSectionComponent`, declared after `invertToggle`:

```cpp
    // The two clip toggles and the panel they are drawn on. The panel is this module's child and both
    // toggles are the panel's, which is what makes the lighter fill read as connecting them.
    std::unique_ptr<PanelComponent> clipPanel;
    std::unique_ptr<ButtonTextComponent> hardClipToggle;
    std::unique_ptr<ButtonTextComponent> softClipToggle;

    DomainStateRegistry::Handle hardClipHandle;
    DomainStateRegistry::Handle softClipHandle;
```

- [x] Build the panel from `config.getClipPanelKey()` and both toggles from `config.getToggleKey()`
  with the texts "Hard Clip" and "Soft Clip", adding the toggles to `clipPanel` and `clipPanel` to
  this module.
- [x] Resolve both handles beside the two already resolved and assert them the same way.
- [x] Wire the exclusion into each toggle:

```cpp
    // Turning one on turns the other off, and turning one off leaves the other alone: the pair is
    // exclusive rather than a three-way switch, so both off stays a state the user can reach.
    hardClipToggle->onToggle = [this](const bool on)
    {
        domainState.set(hardClipHandle, 0, on ? 1.0f : 0.0f);

        if (on)
            domainState.set(softClipHandle, 0, 0.0f);
    };

    softClipToggle->onToggle = [this](const bool on)
    {
        domainState.set(softClipHandle, 0, on ? 1.0f : 0.0f);

        if (on)
            domainState.set(hardClipHandle, 0, 0.0f);
    };
```

- [x] Push both new states from `refreshTogglesFromState()` and watch both handles at the divisor the
  other two use, which is also what shows the exclusion when a modulator drives one of them.
- [x] Replace `resized()`'s toggle section:

```cpp
    // The clip panel comes off the bottom first, so it is the module's lowest band and the row above
    // it keeps its own height however tall the module turns out to be.
    const auto clipArea = content.removeFromBottom(config.getClipToggleHeight() * 2
                                                   + config.getToggleSpacing()
                                                   + clipPanel->getTotalPaddingHeight());

    content.removeFromBottom(config.getToggleSpacing());

    // One row for the two that were stacked: side by side they read as a pair of switches rather than
    // as a list, which leaves the stacked shape free to mean "these two are exclusive".
    auto switchRow = controlBand(content.removeFromBottom(config.getToggleHeight()));
    const auto muteArea = switchRow.removeFromLeft(switchRow.getWidth() / 2);
    const auto invertArea = switchRow;

    clipPanel->setBounds(controlBand(clipArea));

    // The panel's own content box, in the panel's own coordinates: its two children are its, not
    // this module's, so they are laid out against it rather than against the band above.
    auto clipContent = clipPanel->getContentBounds();

    const auto hardArea = clipContent.removeFromTop(config.getClipToggleHeight());
    const auto softArea = clipContent.removeFromBottom(config.getClipToggleHeight());
```

- [x] Lay `muteArea`, `invertArea`, `hardArea` and `softArea` out through `layoutRow()` the way the
  existing two are, the last two against `clipPanel`.
- [x] Add `getTotalPaddingHeight()` to `LayoutParticipant` beside `getTotalPaddingWidth()`, which has
  the vertical twin the line above needs and which nothing declares yet:

```cpp
    /** The padding's top and bottom insets summed, the vertical twin of getTotalPaddingWidth(). */
    [[nodiscard]] int getTotalPaddingHeight() const;
```

```cpp
int LayoutParticipant::getTotalPaddingHeight() const
{
    return resolveEdges(getPaddingKey()).getTopAndBottom();
}
```

- [x] Add the three new getters to the `OutputSectionConfig` round-trip in `ConfigFactoryTests`.
- [x] Add `src/Tests/UnitTests/OvertoneEngineOutputTests.cpp`, suite name "OvertoneEngine output
  stage" in category "Generate" — the engine's four existing suites each cover one concern and the
  output stage is not among them. It falls under rule 1's "DSP math".
- [x] Assert in it that `clipped()` bounds an input of two at exactly one with hard engaged, that
  hard leaves an input already inside the bound bit-identical, that soft returns `tanh` of its input
  and never reaches one, that hard wins when both read engaged, and that neither engaged returns its
  input bit for bit.
- [x] Run `python scripts/run_unit_tests.py --filter "OvertoneEngine output stage"`,
  `python scripts/run_unit_tests.py --filter DomainStateRegistry` and
  `python scripts/run_unit_tests.py --filter ConfigFactory`.
- [x] Run `python scripts/run_null_tests.py`, report which cases moved, and leave approval to the
  developer — both clips default off, so nothing should move.
- [x] Update `docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`,
  `src/Graphics/Configs/Units/OutputSectionConfig.md`, `src/Generate/Overtone/OvertoneEngine.md` and
  `src/Core/Parameters/DomainStateConfigs.md`.
- [x] Commit.

---

## Chapter 7 — The randomization indicator is a centre line and a band around it

`WaveformComputedViewComponent` draws the randomization as an envelope of 33 reconstructed cycles,
which shows how far the trace can move but never says where it starts from.

### What is removed

- [x] Delete `rebuildRandomBand()`, `randomBandSamples`, `bandMin` and `bandMax`.
- [x] Return `cyclePeak` to the trace's own peak: `cyclePeak = WaveformReconstruction::peakOf(cycle);`.
- [x] Delete the band's fill from `paint()`, leaving the trace stroked exactly as it was.
- [x] Keep `silencedAbove()` and `rotatedBy()` unchanged: the count and the global phase still shape
  the trace, and only the randomization's picture changes.
- [x] Keep `refreshIfGlobalsMoved()` watching all three, since the rectangle's width is read in
  `paint()` and a randomize change has to repaint even though it now reconstructs nothing.

### What replaces it

- [x] Append two fields to `WaveformComputedViewConfig`, last so no existing call site moves, with
  `getPhaseLineKey()` and `getPhaseLineThickness()`:

```cpp
    ConfigKeys::StateColorType phaseLineKey;
    float phaseLineThickness;
```

- [x] Document them as: the colour of the fixed line marking where a cycle is triggered from at zero
  randomization, and that line's width in pixels.
- [x] Rewrite `bandOpacity`'s doc line to say the randomization RECTANGLE rather than the band,
  leaving the field and its 0.22 alone.
- [x] Add `WaveformComputedView_PhaseLine` to `ConfigKeys::StateColorType`, resolving to
  `ColorManager::Foreground_3` in `ConfigFactory` — a rule drawn over the trace rather than a second
  signal, so it takes a foreground role rather than the accent the trace takes.
- [x] Pass `WaveformComputedView_PhaseLine, 1.0f` in the `WaveformComputedView` entry.
- [x] Draw both in `paint()` after the trace is stroked and inside the same clip region, so they read
  as a ruler over the picture rather than as part of it:

```cpp
    // The graph's own centre, fixed: it marks where a cycle is triggered from at zero randomization.
    // It deliberately does NOT follow the phase control -- the trace moves under it, and a line that
    // moved with the trace would tell the reader nothing the trace was not already telling them.
    const float centreX = plot.getCentreX();

    // Half a cycle at full depth, the same half-width OvertoneEngine::phaseRollCycles() draws from,
    // measured across the plot because one plot IS one cycle.
    const float halfWidth = (harmonicRandomize->load() / 100.0f) * 0.5f * plot.getWidth();

    if (halfWidth > 0.0f)
    {
        g.setColour(traceColour.withMultipliedAlpha(config.getBandOpacity()));
        g.fillRect(juce::Rectangle<float>(centreX - halfWidth, plot.getY(),
                                          halfWidth * 2.0f, plot.getHeight()));
    }

    const auto& lineRole = ConfigFactory::getInstance().getStateColorConfig(config.getPhaseLineKey());

    g.setColour(ColorManager::getInstance().get(lineRole.getBase()));
    g.fillRect(juce::Rectangle<float>(centreX - config.getPhaseLineThickness() * 0.5f, plot.getY(),
                                      config.getPhaseLineThickness(), plot.getHeight()));
```

- [x] Draw the rectangle at every depth rather than only during a drag: it collapses to nothing at
  zero, so there is no state to show or hide and nothing to time.
- [x] Rewrite the class doc's randomization paragraph: the roll is drawn as the WINDOW a cycle can be
  triggered from, centred on the fixed phase line, rather than as the shapes the trace could take.
- [x] Add the two new getters to the `WaveformComputedViewConfig` round-trip in `ConfigFactoryTests`.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and
  `python scripts/run_unit_tests.py --filter WaveformComputedView`.
- [x] Not otherwise testable: whether the rectangle reads as a trigger window is verified by eye.
- [x] Update `docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`.
- [x] Commit.

---

## Closing out

Run once, after Chapter 7.

- [x] Run `python scripts/run_unit_tests.py` in full.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`, both of which
  must report nothing.
- [x] Run `python scripts/run_screenshot_tests.py` once, report which keys moved, and leave approval
  to the developer.
- [x] Run `git status` and confirm nothing is left uncommitted.

---

## Manual checks

The developer's own pass once every chapter is committed, one check per item this plan fixes.

### Chapter 1 — menus

- [ ] Open a menu with folders, hover one to open its submenu, then move to a leaf in the parent list
  and confirm the submenu closes.
- [ ] Move from one folder straight to another and confirm the first closes as the second opens.

### Chapter 2 — the modes

- [ ] Open the scale menu and confirm every rotation reads "(Root: <note>)" against the current key.
- [ ] Change the key and confirm every root moves with it.
- [ ] Confirm the single-rotation collections still read as plain leaves.

### Chapter 3 — the label sizes

- [ ] Confirm the locked slot's three labels are visibly larger and still clear their fields.
- [ ] Confirm the waveform view's name is visibly larger and still clears the options button.

### Chapter 4 — the LFO card's type

- [ ] Confirm the LFO's six labels are large and sit centred in their bands rather than low in them.
- [ ] Confirm the gap between the card's header and the first label reads as small.
- [ ] Confirm the graph is no smaller than it was.

### Chapter 5 — the LFO card's rows

- [ ] Confirm the bottom three controls are evenly spread and line up with the three above them.
- [ ] Confirm the pop-out arrow sits just in from the card's right edge.
- [ ] Confirm the snap toggle reads "Off", reads "On" when clicked, and stays visibly lit.
- [ ] Confirm the top three controls look like the bottom three.

### Chapter 6 — the output module

- [ ] Confirm Mute and Invert sit side by side and both still work.
- [ ] Confirm Hard Clip and Soft Clip sit stacked on a lighter panel below them.
- [ ] Turn one on and confirm the other turns off, and that both can be off.
- [ ] Drive a patch past full scale and confirm hard clip squares it and soft clip rounds it.

### Chapter 7 — the randomization indicator

- [ ] Confirm a vertical line sits exactly at the graph's centre and does not move with Phase.
- [ ] Turn Phase and confirm the trace slides under that line.
- [ ] Raise Randomize and confirm a rectangle opens symmetrically around the line, filling the graph
  at 100%.
- [ ] Return Randomize to zero and confirm the rectangle closes and the line remains.

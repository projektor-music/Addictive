# Round 6 — Pop-out buttons on the LFO and remap graphs

## Status

- Finished 2026-10-04; all four chapters committed.
- Next: round-7 (`2026-10-04_round-7-navigation-mode.md`).
- Drift: none.

## Decisions

- The LFO's pop-out button moves off the bottom row onto the graph's top-right corner, inset by `controlRowGap` from the plot's edges.
- The LFO's bottom row then lays Trigger, Timebase and Rate exactly under the grid strip's Divisions X, Divisions Y and Snap columns, label bands included.
- An occupied insert slot whose effect has an expanded editor shows a pop-out button in its preview band's top-right corner.
- A click anywhere in the preview band still opens the editor, but Enter on the slot no longer does: the keyboard reaches the editor through the button (the developer's reasoning: keyboard navigation should go through a button, not the band).
- A floating window opened by a keyboard press takes keyboard focus, so the selection moves into it.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/General/FloatingLayerComponent.h` / `.cpp` | `focusWindow()` |
| `src/Graphics/Components/CurveEditorComponent.h` / `.cpp` | `getGridColumns()`, public `getPlotBounds()` |
| `src/Modulation/Lfo/LfoComponent.h` / `.cpp` | Button on the graph, row under the strip, focus on open |
| `src/Modulation/Lfo/LfoConfig.h` | `controlRowGap` doc |
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | `popOutButtonKey`, `popOutButtonSize` |
| `src/Generate/Overtone/Units/InsertSlotComponent.h` / `.cpp` | Pop-out button, `activate()`, focus on open |
| `src/Graphics/Configs/ConfigKeys.h` | `InsertSlotButtonIcon` and its margin and colour keys |
| `src/Graphics/Configs/ConfigFactory.cpp` | Their entries, the insert slot config, the LFO comment |
| `docs/human-documentation/src/` | `Graphics/Components/General/FloatingLayerComponent.md`, `Graphics/Components/CurveEditorComponent.md`, `Modulation/Lfo/LfoComponent.md`, `Modulation/Lfo/LfoConfig.md`, `Generate/Overtone/Units/InsertSlotComponent.md`, `InsertSlotConfig.md`, `Graphics/Configs/ConfigFactory.md`, `Graphics/Configs/ConfigKeys.md` |

## 1. Focusing a window

Not testable: keyboard focus needs a window peer the headless suite does not have.

- [x] In `FloatingLayerComponent.h`, declare after `bringToFront()`:

```cpp
    /**
        Gives one window keyboard focus, so keyboard navigation selects it.

        @param id the window to focus. An id that is already gone does nothing.
        @returns  whether the window exists.
    */
    bool focusWindow(WindowId id);
```

- [x] In `FloatingLayerComponent.cpp`, define after `bringToFront()`:

```cpp
bool FloatingLayerComponent::focusWindow(const WindowId id)
{
    const int index = indexOf(id);

    if (index < 0)
        return false;

    windows[(size_t) index].window->grabKeyboardFocus();
    return true;
}
```

- [x] Run `python scripts/check_comments.py`.
- [x] Commit `feat(ui): the floating layer can focus one window`; tick; update Status.

## 2. LFO button on the graph

Not testable: placement and alignment are verified by eye (rule 2).

- [x] In `CurveEditorComponent.h`, add `#include <array>`, then declare in the public section after `resized()`:

```cpp
    /** The grid strip's three columns -- divisions X, divisions Y, snap -- label band included, in local coordinates; all empty without a grid. */
    [[nodiscard]] std::array<juce::Rectangle<int>, 3> getGridColumns() const;
```

- [x] Move the `getPlotBounds()` declaration and its doc block from the `protected:` section to the public section, directly after `getGridColumns()`.
- [x] In `CurveEditorComponent.cpp`, define after `getGridStripBounds()`:

```cpp
std::array<juce::Rectangle<int>, 3> CurveEditorComponent::getGridColumns() const
{
    if (! grid.has_value())
        return {};

    auto strip = getGridStripBounds();

    // A multiple of the control row's height, which is the strip less its label band.
    const int rowHeight = juce::jmax(0, strip.getHeight() - config.getLabelHeight());
    const int width = juce::jmin(strip.getWidth(), rowHeight * gridControlWidthInStripHeights);

    std::array<juce::Rectangle<int>, 3> columns;
    columns[0] = strip.removeFromLeft(width);
    strip.removeFromLeft(gridControlGap);
    columns[1] = strip.removeFromLeft(width);
    strip.removeFromLeft(gridControlGap);

    // The remainder rather than a third: "Grid Snap" is the longest of the three labels, and the two
    // division fields are the two that have to stay the same width as each other.
    columns[2] = strip;

    return columns;
}
```

- [x] Replace the body of `CurveEditorComponent::resized()` with:

```cpp
    if (! grid.has_value())
        return;

    auto columns = getGridColumns();

    // The label band first, so a column is a label above a control -- the same arrangement the LFO
    // card's bottom row uses, and the reason the strip's authored height carries the band on top of
    // a full control row rather than sharing one.
    divisionsXLabel->setBounds(columns[0].removeFromTop(config.getLabelHeight()));
    divisionsYLabel->setBounds(columns[1].removeFromTop(config.getLabelHeight()));
    snapLabel->setBounds(columns[2].removeFromTop(config.getLabelHeight()));

    divisionsXField->setBounds(columns[0]);
    divisionsYField->setBounds(columns[1]);
    snapToggle->setBounds(columns[2]);
```

- [x] In `LfoComponent::resized()`, replace everything from the comment starting `// The button is taken off the right first` down to the closing brace of the `if (rateField != nullptr)` block with:

```cpp
    // On the graph's top-right corner, so the button reads as part of the picture it opens.
    const auto plot = getLocalArea(editor.get(), editor->getPlotBounds());
    const int side = config.getPopOutButtonWidth();

    std::vector<LayoutParticipant*> buttonRow { popOutButton.get() };
    layoutRow(buttonRow, { plot.getRight() - rowGap - side, plot.getY() + rowGap, side, side });

    // Each column takes the x-extent of the grid strip column above it, so the two rows line up down the card.
    const auto columns = editor->getGridColumns();
    const auto columnIn = [this, &columns](const juce::Rectangle<int> band, const int index)
    {
        const auto column = getLocalArea(editor.get(), columns[(size_t) index]);
        return juce::Rectangle<int>(column.getX(), band.getY(), column.getWidth(), band.getHeight());
    };

    std::vector<LayoutParticipant*> triggerLabelRow { triggerLabel.get() };
    std::vector<LayoutParticipant*> timebaseLabelRow { timebaseLabel.get() };
    std::vector<LayoutParticipant*> rateLabelRow { rateLabel.get() };
    layoutRow(triggerLabelRow, columnIn(labelRow, 0));
    layoutRow(timebaseLabelRow, columnIn(labelRow, 1));
    layoutRow(rateLabelRow, columnIn(labelRow, 2));

    std::vector<LayoutParticipant*> triggerRow { triggerMenu.get() };
    std::vector<LayoutParticipant*> timebaseRow { timebaseMenu.get() };
    layoutRow(triggerRow, columnIn(content, 0));
    layoutRow(timebaseRow, columnIn(content, 1));

    if (rateField != nullptr)
    {
        std::vector<LayoutParticipant*> rateRow { rateField.get() };
        layoutRow(rateRow, columnIn(content, 2));
    }
```

- [x] In `LfoComponent::togglePopOut()`, add after `floatingLayer.bringToFront(existing);`:

```cpp
        if (Navigable::isKeyboardActivationInProgress())
            floatingLayer.focusWindow(existing);
```

- [x] In the same method, replace the final `floatingLayer.open(std::move(popOut), title, this);` with:

```cpp
    const auto id = floatingLayer.open(std::move(popOut), title, this);

    // A key press opened it, so the selection follows into the window.
    if (Navigable::isKeyboardActivationInProgress())
        floatingLayer.focusWindow(id);
```

- [x] Add `#include "Graphics/Navigation/Navigable.h"` to `LfoComponent.cpp`.
- [x] In `LfoComponent.h`, change the class doc's first line to `The LFO's card: a curve editor filling the face, one control row beneath it, and a pop-out button on the graph.`
- [x] In `LfoConfig.h`, replace the `@param controlRowGap` text `Pixel gap between the control row and the editor above it, and between the row's own controls.` with `Pixel gap between the control row and the editor above it, and the pop-out button's inset from the graph's corner.`
- [x] In `ConfigFactory.cpp`, replace the comment's last sentence above `lfoConfigs.emplace(Lfo,`, `The button is square; the three controls divide what it leaves.`, with `The button is square and sits on the graph; the three controls line up under the grid strip's columns.`
- [x] Run `python scripts/check_comments.py`.
- [x] Commit `feat(modulation): the LFO pop-out sits on its graph and the row lines up with the grid strip`; tick; update Status.

## 3. Remap pop-out button

Not testable: placement is verified by eye (rule 2), and focus needs a window peer.

- [x] In `ConfigKeys.h`, add after `ModulationRowButtonIcon,` in `ButtonIconType`: `InsertSlotButtonIcon,           // An insert slot's pop-out button, which opens the effect's expanded editor`.
- [x] Add after `InsertSlotTextLabelDraggable_Margin,` in `EdgeType`: `InsertSlotButtonIcon_Margin,        // Spacing around an insert slot's pop-out button`.
- [x] Add after `InsertSlot_Dummy,` in `StateColorType`:

```cpp
        InsertSlotButtonIcon_Background,               // An insert slot's pop-out button fill color
        InsertSlotButtonIcon_Outline,                  // An insert slot's pop-out button outline color
        InsertSlotButtonIcon_Icon,                     // An insert slot's pop-out button glyph color
```
- [x] In `ConfigFactory.cpp`, add after the `InsertSlot_Dummy` colour entry:

```cpp
    // The LFO's pop-out colours, under the slot's own keys.
    stateColorConfigs.emplace(InsertSlotButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(InsertSlotButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(InsertSlotButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header} }));
```

- [x] Add after `edgeConfigs.emplace(InsertSlotButtonText_Margin, EdgeConfig(2));`: `edgeConfigs.emplace(InsertSlotButtonIcon_Margin, EdgeConfig(2));`.
- [x] Add after the `LfoButtonIcon` button entry:

```cpp
    buttonIconConfigs.emplace(InsertSlotButtonIcon,
        ButtonIconConfig(InsertSlotButtonIcon_Background, InsertSlotButtonIcon_Outline, InsertSlotButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, InsertSlotButtonIcon_Margin));
```

- [x] In `InsertSlotConfig.h`, add the constructor parameters `ConfigKeys::ButtonIconType popOutButtonKey, int popOutButtonSize,` between `int dummySquareSize,` and the `paddingKey` parameter, documented `@param popOutButtonKey Key for the pop-out button in the preview band's top-right corner.` and `@param popOutButtonSize Side of that square button, in pixels.`, initialised in order, with getters `[[nodiscard]] ConfigKeys::ButtonIconType getPopOutButtonKey() const { return popOutButtonKey; }` and `[[nodiscard]] int getPopOutButtonSize() const { return popOutButtonSize; }` after `getDummySquareSize()`, rows `Fields::member("popOutButtonKey", &InsertSlotConfig::popOutButtonKey),` and `Fields::member("popOutButtonSize", &InsertSlotConfig::popOutButtonSize, FieldBounds::nonNegative()),` after the `dummySquareSize` row, and fields `ConfigKeys::ButtonIconType popOutButtonKey;` and `int popOutButtonSize;` after `dummySquareSize`.
- [x] In the `InsertSlotComponent` factory entry, change `28, 18, 24, 4, 12, 24, InsertSlotComponent_Padding));` to `28, 18, 24, 4, 12, 24, InsertSlotButtonIcon, 18, InsertSlotComponent_Padding));`.
- [x] In `InsertSlotComponent.h`, add `#include "Graphics/Components/Interactive/ButtonIconComponent.h"`, and add after the `moveMenu` member:

```cpp
    // Shown only over an occupant with an expanded editor; the keyboard's way into that editor, since a key cannot click the band.
    std::unique_ptr<ButtonIconComponent> popOutButton;
```

- [x] In `InsertSlotComponent.cpp`, add `constexpr juce::juce_wchar iconExpand = 0xE136;` to the anonymous namespace at the top (the LFO's pop-out glyph), and `#include "Graphics/Navigation/Navigable.h"` if absent.
- [x] In the constructor, before `rebuildFace();`, add:

```cpp
    popOutButton = std::make_unique<ButtonIconComponent>(config.getPopOutButtonKey(),
                                                          juce::String::charToString(iconExpand));
    popOutButton->onClick = [this] { openExpandedEditor(); };
    popOutButton->setTitle("Pop Out");
    addChildComponent(popOutButton.get());
```

- [x] In `InsertSlotComponent::resized()`, add before `PanelComponent::resized();`:

```cpp
    const auto preview = getPreviewBounds();
    const int side = config.getPopOutButtonSize();

    std::vector<LayoutParticipant*> button { popOutButton.get() };
    layoutRow(button, { preview.getRight() - side, preview.getY(), side, side });
```

- [x] At the end of `resized()`, after the header's `strip->setVisible(! isEmpty());`, add:

```cpp
    // After the base's visibility pass, which would otherwise show it over an effect with no editor.
    popOutButton->setVisible(! isEmpty() && description.hasExpandedEditor && layer != nullptr);
```

- [x] Replace the body of `InsertSlotComponent::activate()` with:

```cpp
    if (isEmpty())
    {
        openPicker();
        return true;
    }

    // An occupied slot is a level; its pop-out button is the stop that opens the editor.
    return false;
```

- [x] In `openExpandedEditor()`, add after `layer->bringToFront(existing);`:

```cpp
        if (Navigable::isKeyboardActivationInProgress())
            layer->focusWindow(existing);
```

- [x] In the same method, replace `layer->open(std::move(editor), description.name, this);` with:

```cpp
    const auto id = layer->open(std::move(editor), description.name, this);

    // A key press opened it, so the selection follows into the window.
    if (Navigable::isKeyboardActivationInProgress())
        layer->focusWindow(id);
```

- [x] In `InsertSlotComponent.h`, change `activate()`'s doc to `/** Opens the picker when empty; an occupied slot does nothing, since its pop-out button opens the editor. */`.
- [x] In the class doc, replace the paragraph starting `**The preview band is the click target, not a button.**` with `**The preview band is a click target, and a pop-out button sits in its top-right corner.** The band keeps the click; the button exists because the keyboard cannot click a band, and the developer wants keyboard navigation to reach the editor through a button.`
- [x] Delete the paragraph starting `**It is also the ONLY way into the expanded editor.**`.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and `python scripts/check_comments.py`.
- [x] Commit `feat(overtone): an insert slot's preview carries a pop-out button`; tick; update Status.

## 4. Verification and documentation

- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py` (this plan's one screenshot run); approve the changed keys with `--approve` only after looking at them with `--details`.
- [x] Update the human-documentation files in the table for this plan's changes, recording the developer's reasoning for the remap button, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record the pop-out buttons on the graphs`; tick; set Status to finished and name round-7 as next.

# Round 8 — Centred scrolling under the selection, and armed modulation by key

## Status

- Finished 2026-10-04; all three chapters committed.
- Next: round-9 (`2026-10-04_round-9-popup-navigation.md`).
- Drift: none.

## Decisions

- The harmonic editor scrolled on navigation keys because `juce::Viewport::keyPressed()` consumes arrows and Page Up/Down whenever a scrollbar shows, so every `BaseViewportComponent` now declines every key.
- Navigation scrolls a viewport so the selection sits at its centre, clamped to the content, so the view holds still until the selection crosses the middle and lets it drift to the edge only at either end (the developer's described behaviour).
- That centring applies to every viewport navigation scrolls, the tab area's vertical one included.
- The ring is clipped to every viewport above its target, widened by the ring's own reach, so a stop scrolled out of view never draws over its neighbours.
- While a modulator is armed, plain arrows in adjust mode move that modulator's depth on the stop, exactly as an armed drag does, creating the assignment on the first press.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/BaseViewportComponent.h` | `keyPressed()` declines |
| `src/Graphics/Navigation/NavigationController.h` / `.cpp` | Centred `revealInViewports()`, armed arrows |
| `src/Graphics/Navigation/NavigationOverlayComponent.cpp` | Ring clipped to viewports |
| `src/Graphics/Navigation/Navigable.h` | `isModulationArmed()` |
| `src/Modulation/Modulatable.h` | `isArmedForModulation()` |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` | `isModulationArmed()` |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` | `isModulationArmed()` |
| `src/Tests/UnitTests/NavigationTests.cpp` | Centring and armed cases |
| `docs/conventions.md` | Keyboard navigation section |
| `docs/human-documentation/src/` | `Graphics/Components/BaseViewportComponent.md`, `Graphics/Navigation/NavigationController.md`, `NavigationOverlayComponent.md`, `Navigable.md`, `Modulation/Modulatable.md`, `Graphics/Components/Interactive/TextLabelDraggableComponent.md`, `Graphics/Components/InteractiveSlider/KnobComponent.md` |

## 1. Centred scrolling

Testable under rule 1 (a reported bug, and a scroll position with a right answer given by the developer's rule); the case goes in the existing `NavigationTests.cpp`. The key-declining viewport needs a window peer to observe, so it is verified by hand.

- [x] In `NavigationTests.cpp`, add before the `NavigationStep::pixels` case:

```cpp
        beginTest("revealInViewports centres the target, clamped at both ends of the content");
        {
            juce::Viewport viewport;
            juce::Component content;
            juce::Component target;

            viewport.setBounds(0, 0, 200, 100);
            content.setBounds(0, 0, 1000, 50);
            content.addAndMakeVisible(target);
            viewport.setViewedComponent(&content, false);

            const int half = viewport.getViewWidth() / 2;

            target.setBounds(500, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 505 - half);

            target.setBounds(20, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 0);

            target.setBounds(980, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 1000 - viewport.getViewWidth());
        }
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and confirm the new case fails.
- [x] In `NavigationController::revealInViewports()`, replace everything from `int x = view.getX();` through `viewport->setViewPosition(x, y);` with:

```cpp
        // Centred and clamped, so the view holds still until the selection crosses the middle and
        // lets it drift to the edge only at either end of the content.
        const int x = juce::jlimit(0, juce::jmax(0, viewed->getWidth() - view.getWidth()),
                                   area.getCentreX() - view.getWidth() / 2);
        const int y = juce::jlimit(0, juce::jmax(0, viewed->getHeight() - view.getHeight()),
                                   area.getCentreY() - view.getHeight() / 2);

        viewport->setViewPosition(x, y);
```

- [x] In `NavigationController.h`, change `revealInViewports()`'s doc to `/** Scrolls every juce::Viewport above `component` to centre `localArea`, clamped to the viewed content. */`.
- [x] In `BaseViewportComponent.h`, add in the public section:

```cpp
    /** Declines every key, so a navigation key on a stop inside reaches the editor; navigation scrolls the view itself. */
    bool keyPressed(const juce::KeyPress&) override { return false; }
```

- [x] In `NavigationOverlayComponent::paint()`, add directly before `g.setColour(`:

```cpp
    // Clipped to every viewport above the target, widened by the ring's reach, so a stop scrolled
    // out of view never draws its ring over its neighbours.
    const int reach = Constants::navigationRingGap + (int) std::ceil(Constants::navigationRingAdjustWidth);

    for (auto* parent = component.getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
        if (auto* viewport = dynamic_cast<juce::Viewport*>(parent))
            g.reduceClipRegion(getLocalArea(viewport, juce::Rectangle<int>(viewport->getMaximumVisibleWidth(),
                                                                           viewport->getMaximumVisibleHeight()))
                                   .expanded(reach));
```

  and add `#include <cmath>` to that file if absent.
- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and `python scripts/check_comments.py`.
- [x] Commit `fix(navigation): viewports leave navigation keys alone and centre the selection`; tick; update Status.

## 2. Armed modulation by key

Testable under rule 1 (a state-machine transition and a reported bug); the case goes in the existing `NavigationTests.cpp`.

- [x] In `NavigationTests.cpp`'s `TestNode`, add the fields `bool armed = false;`, `int modulationCalls = 0;` and `int lastModulationSteps = 0;`, and the overrides:

```cpp
        [[nodiscard]] bool isModulationArmed() const override { return armed; }

        bool adjustModulation(const int steps, const bool) override
        {
            ++modulationCalls;
            lastModulationSteps = steps;
            return true;
        }
```

- [x] Add before the `NavigationStep::pixels` case:

```cpp
        beginTest("Arrows move the modulation depth instead of the value while a modulator is armed");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            f.leaf1.armed = true;
            NavigationController controller(f.root);
            controller.select(at(f.leaf1), false);
            controller.keyPressed(pageDown);

            expect(controller.keyPressed(up));
            expectEquals(f.leaf1.modulationCalls, 1);
            expectEquals(f.leaf1.lastModulationSteps, 1);
            expectEquals(f.leaf1.adjustCalls, 0);
        }
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and confirm it fails to compile.
- [x] In `Navigable.h`, declare after `adjustModulation()`:

```cpp
    /** Whether a modulator is armed on this stop, so plain arrows while adjusting move its depth as an armed drag does. */
    [[nodiscard]] virtual bool isModulationArmed() const { return false; }
```

- [x] In `Modulatable.h`, add after `getModulationState()`:

```cpp
    /** Whether a modulator is armed while this widget is wired, so a key step assigns it as an armed drag does. */
    [[nodiscard]] bool isArmedForModulation() const noexcept
    {
        return state != nullptr && target != ModTarget::None && state->getArmed() != ModulationSourceId::None;
    }
```

- [x] In `TextLabelDraggableComponent.h` and `KnobComponent.h`, add after each `adjustModulation()` declaration:

```cpp
    /** Whether a modulator is armed on this control. @see Modulatable::isArmedForModulation */
    [[nodiscard]] bool isModulationArmed() const override { return isArmedForModulation(); }
```

- [x] In `NavigationController::keyPressed()`, replace `if (modifiers.isShiftDown())` in the adjusting branch with:

```cpp
            // An armed modulator turns plain arrows into its depth, as it turns a plain drag into one.
            if (modifiers.isShiftDown() || selection.navigable->isModulationArmed())
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and `python scripts/check_comments.py`.
- [x] Commit `fix(navigation): arrows assign the armed modulator`; tick; update Status.

## 3. Documentation

- [x] Run `python scripts/run_unit_tests.py`.
- [x] Add to `docs/conventions.md` → "Keyboard navigation (settled 2026-10-04)": `Navigation scrolls a viewport to centre the selection, clamped to the content, and no viewport consumes a key.` and `While a modulator is armed, plain arrows in adjust mode move its depth, as an armed drag does.`
- [x] Add a `docs/lessons.md` entry via `python scripts/manage_lessons.py --action add --tags juce,navigation,viewport --files src/Graphics/Components/BaseViewportComponent.h --desc "juce::Viewport::keyPressed() consumes arrows, Page Up/Down, Home and End whenever a scrollbar shows, so a key on a child bubbles into a scroll before the editor sees it."`
- [x] Update the human-documentation files in the table for this plan's changes, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record centred scrolling and armed arrows`; tick; set Status to finished and name round-9 as next.

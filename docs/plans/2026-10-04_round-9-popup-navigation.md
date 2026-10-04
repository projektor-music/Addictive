# Round 9 — The parameter popup opens as a level in navigation mode

## Status

- Finished 2026-10-04; all four chapters committed, and with it the round-5 to round-9 set.
- Next: none.
- Drift: none.

## Decisions

- While keyboard navigation mode is on, a parameter popup opens without typing: the popup as a whole is selected, and Page Down steps into its value field and modulation rows (the developer's call).
- With the mode off, the popup behaves exactly as today, the value field taking focus to type into.
- The value field becomes a leaf that selecting does not focus; Enter on it starts typing, and Enter or Escape while typing commit or cancel as today.
- In keyboard mode, Escape anywhere in the popup closes it, focus leaving the popup closes it, and a close by Escape or Enter returns the selection to the control that raised it.
- The popup is parented to the editor rather than to the top-level component, because a host window or plugin wrapper above the editor never passes keys down to it; it stays clamped inside the editor.
- A new `NavigationHost` interface, implemented by the editor, is how a popup finds the editor, asks whether the mode is on, and is added behind the ring.
- The value field needs no new screen-reader handler: `juce::TextEditor` carries its own.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Navigation/NavigationHost.h` / `.cpp` | New |
| `src/Graphics/Navigation/Navigable.h` | `takesFocusWhenSelected()` |
| `src/Graphics/Navigation/NavigationController.cpp` | `select()` honours it |
| `src/PluginEditor.h` / `.cpp` | Implements `NavigationHost` |
| `src/Graphics/Components/TextEditor/TextEntryComponent.h` / `.cpp` | Navigable leaf, `setTakesFocusWhenShown()` |
| `src/Graphics/Units/ParameterPopupComponent.h` / `.cpp` | Keyboard mode |
| `src/Graphics/Components/ParameterEditable.h` / `.cpp` | Parent to the host, keyboard mode, focus back |
| `docs/structure.md` | `NavigationHost` |
| `docs/conventions.md` | Keyboard navigation section |
| `docs/human-documentation/src/` | `Graphics/Navigation/NavigationHost.md` (new), `Navigable.md`, `NavigationController.md`, `PluginEditor.md`, `Graphics/Components/TextEditor/TextEntryComponent.md`, `Graphics/Units/ParameterPopupComponent.md`, `Graphics/Components/ParameterEditable.md` |

## 1. The navigation host

Not testable: what it adds is focus and parenting, which need a window peer the headless suite does not have.

- [x] Run `python scripts/new_file.py --name NavigationHost --type cpp --dest src/Graphics/Navigation`.
- [x] Make `NavigationHost.h`'s body:

```cpp
#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    What the editor implements so a popup raised inside it can find it, ask whether keyboard
    navigation mode is on, and be added where navigation reaches it.

    Threading: message thread only.
*/
class NavigationHost
{
public:
    virtual ~NavigationHost();

    /** Whether keyboard navigation mode is on in this host. */
    [[nodiscard]] virtual bool isKeyboardNavigationEnabled() const = 0;

    /** This host as a component, whose coordinates a popup is placed in. */
    [[nodiscard]] virtual juce::Component& asNavigationHostComponent() = 0;

    /** Adds `popup` as a visible child, behind the navigation ring. */
    virtual void addNavigablePopup(juce::Component& popup) = 0;

    /** The nearest host at or above `component`, or nullptr outside one. */
    [[nodiscard]] static NavigationHost* findFor(juce::Component& component);
};
```

- [x] Make `NavigationHost.cpp`'s body:

```cpp
#include "NavigationHost.h"

//==============================================================================

NavigationHost::~NavigationHost()
{
}

NavigationHost* NavigationHost::findFor(juce::Component& component)
{
    for (auto* c = &component; c != nullptr; c = c->getParentComponent())
        if (auto* host = dynamic_cast<NavigationHost*>(c))
            return host;

    return nullptr;
}
```

- [x] In `Navigable.h`, declare after `canAdjust()`:

```cpp
    /** Whether selecting this stop gives it keyboard focus; a text field answers false so arrows stay with navigation until Enter. */
    [[nodiscard]] virtual bool takesFocusWhenSelected() const { return true; }
```

- [x] In `NavigationController::select()`, change `if (component.getWantsKeyboardFocus())` to `if (target.navigable->takesFocusWhenSelected() && component.getWantsKeyboardFocus())`.
- [x] In `PluginEditor.h`, add `#include "Graphics/Navigation/NavigationHost.h"`, add `public NavigationHost` to the class's bases, and declare after `getNavigationChildren()`:

```cpp
    /** Whether keyboard navigation mode is on. */
    [[nodiscard]] bool isKeyboardNavigationEnabled() const override { return navigation != nullptr && navigation->isEnabled(); }

    /** The editor itself, which every navigable popup is placed in. */
    [[nodiscard]] juce::Component& asNavigationHostComponent() override { return *this; }

    /** Adds `popup` above the floating layer and raises the ring over it again. */
    void addNavigablePopup(juce::Component& popup) override;
```

- [x] In `PluginEditor.cpp`, define after `getNavigationChildren()`:

```cpp
void AddictiveAudioProcessorEditor::addNavigablePopup(juce::Component& popup)
{
    addAndMakeVisible(popup);

    if (navigationOverlay != nullptr)
        navigationOverlay->toFront(false);
}
```

- [x] Add to `docs/structure.md`, after the `Navigable` line under `Navigation/`: `│   │   │   ├── NavigationHost           # What the editor implements so a popup raised inside it can find it, ask whether keyboard navigation mode is on, and be added behind the ring`.
- [x] Run `python scripts/check_comments.py`.
- [x] Commit `feat(navigation): a navigation host popups can find`; tick; update Status.

## 2. The value field as a stop

Not testable: focus needs a window peer.

- [x] In `TextEntryComponent.h`, add `#include "Graphics/Navigation/Navigable.h"`, add `public Navigable` to the class's bases, and declare in the public section after `parentHierarchyChanged()`:

```cpp
    /** This field as a component. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }

    /** A leaf: Enter starts typing into it. */
    [[nodiscard]] Role getNavigationRole() const override { return Role::Leaf; }

    /** False: selecting the field leaves arrows to navigation until Enter starts typing. */
    [[nodiscard]] bool takesFocusWhenSelected() const override { return false; }

    /** Enter or Space: takes keyboard focus, so typing begins. */
    bool activate() override;

    /** Whether the field takes keyboard focus as soon as it is showing; call before it is shown. */
    void setTakesFocusWhenShown(bool takesFocus) { takesFocusWhenShown = takesFocus; }
```

  and the private field, after `hasTakenFocus`:

```cpp
    // False for a field that waits for Enter instead of grabbing focus when shown.
    bool takesFocusWhenShown = true;
```

- [x] In `TextEntryComponent.cpp`, change `if (hasTakenFocus || ! isShowing())` in `takeFocusWhenShowing()` to `if (! takesFocusWhenShown || hasTakenFocus || ! isShowing())`, and define:

```cpp
bool TextEntryComponent::activate()
{
    grabKeyboardFocus();
    return true;
}
```

- [x] Run `python scripts/run_unit_tests.py` and `python scripts/check_comments.py`.
- [x] Commit `feat(navigation): a text field is a stop that Enter types into`; tick; update Status.

## 3. Keyboard-mode popup

Not testable: focus and dismissal need a window peer.

- [x] In `ParameterPopupComponent.h`, declare in the public section after `getValueRowBounds()`:

```cpp
    /**
        Opens as a level to step into rather than straight into typing: the value field waits for
        Enter, Escape closes the popup, and focus leaving the popup closes it. Call before the popup
        is added to a parent.
    */
    void setKeyboardMode(bool shouldUseKeyboard);

    /** Escape closes the popup in keyboard mode; every other key is declined. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Closes the popup in keyboard mode once focus has left it. */
    void focusOfChildComponentChanged(FocusChangeType cause) override;

    /** Closes the popup in keyboard mode once focus has left it. */
    void focusLost(FocusChangeType cause) override;
```

  the private method `/** Fires onDismiss in keyboard mode when nothing in the popup holds focus. */ void dismissIfFocusLeft();` and the private field `bool keyboardMode = false;` after `target`.
- [x] In `ParameterPopupComponent.cpp`, define:

```cpp
void ParameterPopupComponent::setKeyboardMode(const bool shouldUseKeyboard)
{
    keyboardMode = shouldUseKeyboard;
    valueField->setTakesFocusWhenShown(! shouldUseKeyboard);
}

bool ParameterPopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (keyboardMode && key == juce::KeyPress::escapeKey && onDismiss)
    {
        onDismiss();
        return true;
    }

    return false;
}

void ParameterPopupComponent::focusOfChildComponentChanged(FocusChangeType)
{
    dismissIfFocusLeft();
}

void ParameterPopupComponent::focusLost(FocusChangeType)
{
    dismissIfFocusLeft();
}

void ParameterPopupComponent::dismissIfFocusLeft()
{
    // The field holds no focus here, so its focus-lost commit never fires and leaving must close the popup instead.
    if (keyboardMode && ! hasKeyboardFocus(true) && onDismiss)
        onDismiss();
}
```

- [x] In `ParameterEditable.cpp`, add `#include "Graphics/Navigation/NavigationHost.h"`, and replace `auto* top = component->getTopLevelComponent();` with:

```cpp
    // Inside the navigation host when there is one: a host window or plugin wrapper above the
    // editor never passes keys down to it, so a popup parented there would be out of navigation's reach.
    auto* host = NavigationHost::findFor(*component);
    auto* top = host != nullptr ? &host->asNavigationHostComponent() : component->getTopLevelComponent();
```

- [x] After `popup->setBounds(area);`, add:

```cpp
    // In keyboard navigation mode the popup opens as a level to step into rather than straight into typing.
    const bool keyboardMode = host != nullptr && host->isKeyboardNavigationEnabled();
    popup->setKeyboardMode(keyboardMode);
```

- [x] Replace the `popup->onDismiss = ...;` assignment with:

```cpp
    popup->onDismiss = [this, safeAnchor, keyboardMode]
    {
        juce::MessageManager::callAsync([this, safeAnchor, keyboardMode]
        {
            if (safeAnchor == nullptr)
                return;

            // Escape or Enter leaves focus inside the popup; a click elsewhere has already moved it.
            const bool focusWasInPopup = popup != nullptr && popup->hasKeyboardFocus(true);

            dismissParameterPopup();

            // The selection returns to the control that raised the popup.
            if (keyboardMode && focusWasInPopup && safeAnchor->isShowing())
                safeAnchor->grabKeyboardFocus();
        });
    };
```

- [x] Replace `top->addAndMakeVisible(popup.get());` and `popup->toFront(false);` with:

```cpp
    if (host != nullptr)
    {
        host->addNavigablePopup(*popup);
    }
    else
    {
        top->addAndMakeVisible(popup.get());
        popup->toFront(false);
    }

    // Focus on the popup as a whole, so navigation selects it as a level.
    if (keyboardMode)
        popup->grabKeyboardFocus();
```

- [x] In `ParameterEditable.h`, change `parented to the top-level component` in the class doc to `parented to the navigation host, else to the top-level component`, and in `raiseParameterPopup()`'s doc change `when the widget has no top-level component to parent the popup to` to `when the widget has neither a navigation host nor a top-level component to parent the popup to`.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/check_comments.py`.
- [x] Commit `feat(navigation): the parameter popup opens as a level in navigation mode`; tick; update Status.

## 4. Documentation

- [x] Add to `docs/conventions.md` → "Keyboard navigation (settled 2026-10-04)": `In navigation mode a parameter popup opens as a level, its value field waiting for Enter, and closing it returns the selection to its control.`
- [x] Update the human-documentation files in the table for this plan's changes, creating `NavigationHost.md` beside `Navigable.md`, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record the popup in navigation mode`; tick; set Status to finished.

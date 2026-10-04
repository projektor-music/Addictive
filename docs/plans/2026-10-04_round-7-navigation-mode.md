# Round 7 — Keyboard navigation becomes a mode with a menu checkbox

## Status

- Finished 2026-10-04; all six chapters committed.
- Next: round-8 (`2026-10-04_round-8-navigation-scroll-and-arming.md`).
- Drift: the glossary entry follows the file's `###` heading format.

## Decisions

- Keyboard navigation is a mode the preset menu's "Keyboard Navigation" checkbox turns on and off, and it is off by default.
- The mode is remembered per host type, like the QWERTY toggle.
- While the mode is off, navigation consumes no key and draws no ring.
- While the mode is on, the ring is always shown and a mouse press no longer hides it.
- While the mode is on, a press on an adjustable stop (a value, or a graph point) selects it straight into adjust mode, so arrows change it at once.
- The "Keyboard Navigation" row toggles in place and keeps the menu open; the help window moves to a new "Help" entry below it (the developer's reasoning: it will soon grow into the whole manual).
- A menu row can carry a checkbox: a square of the row's text height at its left, filled while ticked.
- A child of the editor's root level (the four regions) draws its ring inside its bounds, because those regions reach the window's edge and an outside ring is cut off there.
- `NavigationController` defaults to enabled, and the editor applies the stored setting right after building it.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Managers/UserSettingsManager.h` / `.cpp` | Keyboard-navigation flag per host type |
| `src/Tests/UnitTests/UserSettingsManagerTests.cpp` | Default and round-trip cases |
| `src/Graphics/Navigation/NavigationController.h` / `.cpp` | `setEnabled()`, `isEnabled()`, `isRootChild()`, press-to-adjust |
| `src/Tests/UnitTests/NavigationTests.cpp` | Disabled, press-to-adjust and root-child cases |
| `src/Graphics/Navigation/NavigationOverlayComponent.cpp` | Inside ring for a root child |
| `src/Graphics/Components/Interactive/MenuNode.h` | `checked` |
| `src/Graphics/Components/Interactive/MenuItemComponent.h` / `.cpp` | Checkbox |
| `src/Graphics/Components/Interactive/MenuListComponent.h` / `.cpp` | `setLeafChecked()`, checkbox width |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | Toggle entry, Help entry |
| `src/PluginEditor.cpp` | Wiring |
| `docs/conventions.md` | Keyboard navigation section |
| `docs/glossary.md` | Keyboard navigation mode |
| `docs/structure.md` | Help entry name |
| `docs/human-documentation/src/` | `Core/Managers/UserSettingsManager.md`, `Graphics/Navigation/NavigationController.md`, `NavigationOverlayComponent.md`, `Graphics/Components/Interactive/MenuNode.md`, `MenuItemComponent.md`, `MenuListComponent.md`, `Graphics/Units/PresetBrowserComponent.md`, `PluginEditor.md` |

## 1. The stored setting

Testable under rule 1 (a settings round-trip); the cases go in the existing `UserSettingsManagerTests.cpp`.

- [x] In `UserSettingsManagerTests.cpp`, add after the computer-keyboard default case:

```cpp
        beginTest("keyboard navigation defaults off in both wrappers");
        {
            const auto& manager = UserSettingsManager::getInstance();
            expect(! manager.isKeyboardNavigationEnabled(true));
            expect(! manager.isKeyboardNavigationEnabled(false));
        }
```

- [x] In the round-trip case, add `manager.setKeyboardNavigationEnabled(true, true);` and `manager.setKeyboardNavigationEnabled(false, false);` before `save`, the opposite two calls in the reset block before `load`, the checks `expect(manager.isKeyboardNavigationEnabled(true), "keyboardNavigationStandalone should round-trip");` and `expect(! manager.isKeyboardNavigationEnabled(false), "keyboardNavigationPlugin should round-trip");`, and `manager.setKeyboardNavigationEnabled(true, false);` in the final restore block.
- [x] Run `python scripts/run_unit_tests.py --filter UserSettingsManager` and confirm it fails to compile, which counts as failing.
- [x] In `UserSettingsManager.h`, declare after `setQwertyNotesEnabled()`:

```cpp
    /** Whether keyboard navigation mode is on in this wrapper; defaults to false in both. */
    [[nodiscard]] bool isKeyboardNavigationEnabled(bool standalone) const;

    /** Stores the keyboard-navigation flag for one wrapper; nothing is written to disk. */
    void setKeyboardNavigationEnabled(bool standalone, bool enabled);
```

  and add the fields `bool keyboardNavigationStandalone = false;` and `bool keyboardNavigationPlugin = false;` after `qwertyNotesPlugin`.
- [x] In `UserSettingsManager.cpp`, define the two methods after the QWERTY pair, mirroring them, and add `keyboardNavigationStandalone` and `keyboardNavigationPlugin` to `load()` and `save()` under those exact JSON names, after the QWERTY lines.
- [x] Run `python scripts/run_unit_tests.py --filter UserSettingsManager` and `python scripts/check_comments.py`.
- [x] Commit `feat(settings): remember keyboard navigation mode per host type`; tick; update Status.

## 2. Controller mode

Testable under rule 1 (state-machine transitions); the cases go in the existing `NavigationTests.cpp`.

- [x] In `NavigationTests.cpp`, add before the `NavigationStep::pixels` case:

```cpp
        beginTest("A disabled controller consumes no key and shows no ring");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);
            controller.setEnabled(false);

            expect(! controller.keyPressed(right));
            expect(controller.getSelection() == at(f.leaf0));
            expect(! controller.isRingVisible());
        }

        beginTest("While enabled, a press on an adjustable leaf selects it into adjust mode");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);

            controller.mousePressed(&f.leaf1);
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.getMode() == NavigationController::Mode::Adjusting);
            expect(controller.isRingVisible());

            controller.mousePressed(&f.leaf0);
            expect(controller.getSelection() == at(f.leaf0));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expectEquals(f.leaf1.adjustEndedCalls, 1);
        }

        beginTest("While disabled, a press selects without adjusting");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);
            controller.setEnabled(false);

            controller.mousePressed(&f.leaf1);
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
        }

        beginTest("Only the root's own children are root children");
        {
            RowFixture f;
            NavigationController controller(f.root);

            expect(controller.isRootChild(at(f.level)));
            expect(! controller.isRootChild(at(f.leaf0)));
            expect(! controller.isRootChild(at(f.root)));
        }
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and confirm it fails to compile.
- [x] In `NavigationController.h`, replace the `isRingVisible()` declaration with:

```cpp
    /** Whether the ring is drawn: always while enabled, never while disabled. */
    [[nodiscard]] bool isRingVisible() const noexcept { return enabled; }

    /** Turns keyboard navigation mode on or off; off ends adjusting and makes every key pass through. */
    void setEnabled(bool shouldBeEnabled);

    /** Whether keyboard navigation mode is on; true until setEnabled() says otherwise. */
    [[nodiscard]] bool isEnabled() const noexcept { return enabled; }

    /** Whether `target` is one of the root's own children, whose ring is drawn inside it since those reach the window's edge. */
    [[nodiscard]] bool isRootChild(NavigationTarget target) const;
```

- [x] Change `mousePressed()`'s doc to `/** A mouse press on `originalComponent`: selects there without taking focus, straight into adjust mode on an adjustable stop while enabled. */`.
- [x] Replace the member `bool ringVisible = false;` with `bool enabled = true;`.
- [x] Change the class doc's sentence `Keys reach it from the editor's keyPressed() only after the focused component declined them.` to `Keys reach it from the editor's keyPressed() only after the focused component declined them, and only while it is enabled.`
- [x] In `NavigationController.cpp`, define after `getSelection()`:

```cpp
void NavigationController::setEnabled(const bool shouldBeEnabled)
{
    if (enabled == shouldBeEnabled)
        return;

    endAdjust();
    enabled = shouldBeEnabled;
    notifyChanged();
}

bool NavigationController::isRootChild(const NavigationTarget target) const
{
    return target.navigable != nullptr && target.navigable != &root && parentLevelOf(target) == &root;
}
```

- [x] In `keyPressed()`, replace the block `if (! ringVisible) { ringVisible = true; notifyChanged(); }` with nothing, and add `if (! enabled) return false;` as the method's first statement.
- [x] Replace `mousePressed()`'s body with:

```cpp
    // A click ends adjusting even on the stop being adjusted, which select() alone would keep.
    endAdjust();

    if (auto* navigable = nearestNavigable(originalComponent))
    {
        const NavigationTarget target { navigable, navigable->getLastInteractedSubItem() };
        select(target, false);

        // The lowest level the press can reach, so arrows change what was clicked at once.
        const bool adjustable = target.subItem >= 0
                             || (roleOf(navigable) == Navigable::Role::Leaf && navigable->canAdjust());

        if (enabled && adjustable)
            mode = Mode::Adjusting;
    }

    notifyChanged();
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and `python scripts/check_comments.py`.
- [x] Commit `feat(navigation): keyboard navigation is a mode, and a click lands in adjust`; tick; update Status.

## 3. Inside ring for a root region

Not testable: the ring's geometry is verified by eye (rule 2).

- [x] In `NavigationOverlayComponent::paint()`, replace the `const auto area = ...expanded((float) Constants::navigationRingGap);` statement with:

```cpp
    const auto bounds = getLocalArea(&component, NavigationController::localBoundsOf(selection)).toFloat();
    const float gap = (float) Constants::navigationRingGap;

    // A root region reaches the window's edge, where a ring drawn outside it would be cut off.
    const auto area = controller.isRootChild(selection) ? bounds.reduced(gap) : bounds.expanded(gap);
```

- [x] In `NavigationOverlayComponent.h`, append to the class doc's first sentence: `, drawn inside a root region and outside everything else`.
- [x] Run `python scripts/check_comments.py`.
- [x] Commit `fix(navigation): a root region's ring is drawn inside it`; tick; update Status.

## 4. Checkable menu rows

Not testable: how a checkbox draws is verified by eye (rule 2), and `setLeafChecked()` is a one-line forward.

- [x] In `MenuNode.h`, add `#include <optional>` and, after `keepOpenOnSelect`, the field:

```cpp
    /** Whether this leaf draws a checkbox in front of its label, and its state; std::nullopt draws none. */
    std::optional<bool> checked;
```

- [x] In `MenuItemComponent.h`, add the constructor parameter `std::optional<bool> checked = std::nullopt` after `keepOpenOnSelect`, documented in the constructor's doc as `` `checked` draws a checkbox in that state in front of the label; std::nullopt draws none.``, and declare after `isKeyboardHighlighted()`:

```cpp
    /** Ticks or clears this row's checkbox; does nothing on a row built without one. */
    void setChecked(bool isChecked);

    /** This row's checkbox state, or std::nullopt when it has none. */
    [[nodiscard]] std::optional<bool> getChecked() const { return checked; }
```

  with the field `std::optional<bool> checked;` after `keepOpenOnSelect`.
- [x] In `MenuItemComponent.cpp`, initialise `checked(checked)` after `keepOpenOnSelect(keepOpenOnSelect)`, and define:

```cpp
void MenuItemComponent::setChecked(const bool isChecked)
{
    if (! checked.has_value() || *checked == isChecked) return;
    checked = isChecked;
    repaint();
}
```

- [x] In `MenuItemComponent::paint()`, replace the final `g.drawText (label, getContentBounds(), juce::Justification::centredLeft, true);` with:

```cpp
    auto content = getContentBounds();

    // A square of the text height at the left, as a folder reserves one at its right for the caret.
    if (checked.has_value())
    {
        const int side = juce::roundToInt(resolveTextHeight(config.getTextHeight()));
        const auto box = content.removeFromLeft(side).withSizeKeepingCentre(side, side).toFloat().reduced(2.0f);

        g.drawRect(box, 1.0f);

        if (*checked)
            g.fillRect(box.reduced(2.0f));

        content.removeFromLeft(side / 2);
    }

    g.drawText (label, content, juce::Justification::centredLeft, true);
```

- [x] In `MenuListComponent.cpp`, pass `node.checked` as the new last argument where leaf rows are built (`std::make_unique<MenuItemComponent>(dropdownConfig.getItemKey(), node.label, i, node.keepOpenOnSelect)`).
- [x] In `measureColumnWidth()`, add after the folder branch:

```cpp
        // A checkable row reserves its box and half a box of gap at its left edge.
        if (node.checked.has_value())
            width += itemConfig.getTextHeight() + itemConfig.getTextHeight() / 2;
```

- [x] In `MenuListComponent.h`, declare after `setNodes()`:

```cpp
    /** Ticks or clears the checkbox on this list's leaf `id` in place, keeping the list open; submenus are not searched. */
    void setLeafChecked(const juce::String& id, bool isChecked);
```

- [x] In `MenuListComponent.cpp`, define:

```cpp
void MenuListComponent::setLeafChecked(const juce::String& id, const bool isChecked)
{
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (nodes[i].isFolder() || nodes[i].id != id || ! nodes[i].checked.has_value())
            continue;

        nodes[i].checked = isChecked;

        if (auto* row = dynamic_cast<MenuItemComponent*>(rows[i].get()))
            row->setChecked(isChecked);
    }
}
```

- [x] Run `python scripts/check_comments.py`.
- [x] Commit `feat(ui): a menu row can carry a checkbox`; tick; update Status.

## 5. Menu entries and editor wiring

Not testable: wiring between existing parts, verified by hand.

- [x] In `PresetBrowserComponent.cpp`, add `const juce::String toggleKeyboardNavigationId = "toggle-keyboard-navigation";` beside the other ids.
- [x] In `PresetBrowserComponent.h`, replace `onOpenKeyboardHelp`'s doc with `/** Fired when the "Help" entry is chosen; the entry is offered only when this is set. */`, and add after it:

```cpp
    /** Fired with the new state when the "Keyboard Navigation" checkbox is toggled; the entry is offered only when this is set. */
    std::function<void(bool)> onKeyboardNavigationToggled;

    /** Sets the "Keyboard Navigation" checkbox without firing onKeyboardNavigationToggled. */
    void setKeyboardNavigationChecked(bool checked);
```

  with the private field `bool keyboardNavigationChecked = false;`.
- [x] In `PresetBrowserComponent.cpp`, define `setKeyboardNavigationChecked()` to store the flag and call `menu->setLeafChecked(toggleKeyboardNavigationId, checked);`.
- [x] In `rebuildMenu()`, replace `if (onOpenKeyboardHelp) nodes.push_back({ "Keyboard Navigation", openKeyboardHelpId, {} });` with:

```cpp
    if (onKeyboardNavigationToggled)
    {
        MenuNode toggle { "Keyboard Navigation", toggleKeyboardNavigationId, {} };

        // Stays open, so the tick it just changed is seen.
        toggle.keepOpenOnSelect = true;
        toggle.checked = keyboardNavigationChecked;
        nodes.push_back(toggle);
    }

    if (onOpenKeyboardHelp)
        nodes.push_back({ "Help", openKeyboardHelpId, {} });
```

- [x] In the same method's leaf callback, insert before the existing comment `// Closed before the callback rather than after:`:

```cpp
        if (id == toggleKeyboardNavigationId)
        {
            keyboardNavigationChecked = ! keyboardNavigationChecked;
            menu->setLeafChecked(id, keyboardNavigationChecked);

            if (onKeyboardNavigationToggled)
                onKeyboardNavigationToggled(keyboardNavigationChecked);

            return;
        }
```

- [x] In `PluginEditor.cpp`, after the `presetBrowser->onOpenKeyboardHelp = ...;` assignment, add:

```cpp
    presetBrowser->setKeyboardNavigationChecked(UserSettingsManager::getInstance().isKeyboardNavigationEnabled(isStandalone(p)));

    // Stored per host type, like the QWERTY toggle.
    presetBrowser->onKeyboardNavigationToggled = [this](bool on)
    {
        auto& userSettings = UserSettingsManager::getInstance();

        userSettings.setKeyboardNavigationEnabled(isStandalone(audioProcessor), on);
        userSettings.save(getSettingsFile());
        navigation->setEnabled(on);
    };
```

- [x] After `navigation = std::make_unique<NavigationController>(*this);`, add `navigation->setEnabled(UserSettingsManager::getInstance().isKeyboardNavigationEnabled(isStandalone(p)));`.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/check_comments.py`.
- [x] Commit `feat(navigation): the preset menu toggles keyboard navigation and opens Help`; tick; update Status.

## 6. Documentation

- [x] In `docs/conventions.md` → "Keyboard navigation (settled 2026-10-04)", replace the bullet `A mouse press seeds the selection silently; the ring shows on the next navigation key and hides on the next mouse press.` with `Keyboard navigation is a mode the preset menu's checkbox switches, off by default and remembered per host type; while on, the ring always shows and a press lands in adjust mode on an adjustable stop.`
- [x] In the same section, replace `and the preset browser's menu offers a "Keyboard Navigation" window listing the keys.` with `and the preset browser's menu offers a "Help" entry opening the key list, which will grow into the whole manual.`
- [x] Add a bullet to the same section: `A root region's ring is drawn inside it, because the regions reach the window's edge.`
- [x] In `docs/structure.md`, change the `NavigationHelpComponent` line's `the preset menu's "Keyboard Navigation" entry opens` to `the preset menu's "Help" entry opens`.
- [x] Add to `docs/glossary.md`, in alphabetical position: `**Keyboard navigation mode** — The state the preset menu's "Keyboard Navigation" checkbox switches: while on, navigation keys and the ring work and a click lands in adjust mode; while off, neither does.`
- [x] Update the human-documentation files in the table for this plan's changes, recording the developer's reasoning for the Help entry, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record keyboard navigation mode`; tick; set Status to finished and name round-8 as next.

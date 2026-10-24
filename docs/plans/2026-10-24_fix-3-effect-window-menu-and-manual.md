# Fix 3 — one menu per effect window, and its manual button works

Third of four sequenced fix plans (fix-1 → fix-2 → fix-3 → fix-4); this one is **finished**.

## Status

- **Last completed:** chapter 2 — plan finished.
- **Next:** nothing; fix-4 is active.
- **Drift:** the two new doc comments say "scope anchor" and "section" rather than "chapter", which `check_comments.py` bans.

## Settled decisions

- An effect window shows one menu: Detach (or Attach once detached) moves into its preset browser's menu, and the window's own menu button goes (developer, 2026-10-24).
- A window whose content has no preset browser, such as the manual viewer, keeps its own menu.
- The window action is the browser menu's last entry.
- The effect window's manual button and Manual entry open the manual scoped to that effect's chapter, the way the generator's and the dock's do (developer, 2026-10-24).

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/Window/TitleBarAccessoryProvider.h` | `adoptWindowAction()` |
| `src/Graphics/Components/General/FloatingWindowComponent.cpp` | offers Detach to the content first |
| `src/Graphics/Components/Window/OsWindowComponent.cpp` | offers Attach to the content first |
| `src/Graphics/Units/PresetBrowserComponent.h/.cpp` | `setWindowAction()` and its menu entry |
| `src/Effects/Canvas/EffectWindowContentComponent.h/.cpp` | adopts the action; wires the manual handlers |
| `src/Effects/Canvas/EffectUiContext.h` | `openManual` |
| `src/Effects/Canvas/EffectUi.h/.cpp` | `chapterAnchor()` |
| `src/PluginEditor.cpp` | sets `effectUiContext->openManual` |
| `src/Tests/UnitTests/PresetBrowserMenuTests.cpp` | one case |
| `docs/conventions.md` | Detach convention amended |
| `docs/human-documentation/src/...` | mirrors of the changed files (write-only) |

---

## 1. One menu per effect window

- [x] **Test first** in `PresetBrowserMenuTests.cpp` (state-machine transition, testing rule 1; no new file): "a window action is the last entry and fires after the menu hides":
  - wire `onResetInterfaceSize = [] {}` and `setWindowAction("Detach", [&fired] { ++fired; })`; `openMenu()`; expect `rowCount == 3`; `chooseRow(parent, 2)`; expect `fired == 1` and the menu closed;
  - `setWindowAction({}, nullptr)`; `openMenu()`; expect `rowCount == 2`.
- [x] `TitleBarAccessoryProvider.h` gains (`#include <functional>`):
  ```cpp
  /**
      Offered the hosting window's own menu action, named `label`, so the accessory can carry it instead of a second menu.

      @returns true when adopted, and the window then shows no menu of its own. An empty `action` withdraws an earlier one.
  */
  virtual bool adoptWindowAction(const juce::String& label, std::function<void()> action)
  {
      juce::ignoreUnused(label, action);
      return false;
  }
  ```
- [x] `PresetBrowserComponent.h`, public, after `setManualLevel()`:
  ```cpp
  /** Adds `label` as the menu's last entry, firing `action` after the menu has hidden; an empty `action` removes it. */
  void setWindowAction(const juce::String& label, std::function<void()> action);
  ```
  - Private members after `manualLevel`: `juce::String windowActionLabel;` and `std::function<void()> windowAction;`.
- [x] `PresetBrowserComponent.cpp`:
  - id `const juce::String windowActionId = "window-action";` in the anonymous namespace.
  - `setWindowAction()` stores both.
  - `rebuildMenu()` appends `if (windowAction) nodes.push_back({ windowActionLabel, windowActionId, {} });` after the Manual Level folder.
  - The handler gains `else if (id == windowActionId && windowAction) { const auto action = windowAction; action(); }` with the comment "A copy, since the action may destroy the window hosting this browser."
- [x] `EffectWindowContentComponent.h`: `bool adoptWindowAction(const juce::String& label, std::function<void()> action) override;` with doc "Moves the action into the preset browser's menu; false when no browser was built."
- [x] `EffectWindowContentComponent.cpp`: `if (browser == nullptr) return false; browser->setWindowAction(label, std::move(action)); return true;`
- [x] `FloatingWindowComponent.cpp` constructor, replacing the `windowMenu` block and the provider block:
  ```cpp
  // A copy, since detaching moves this window's content out and destroys the window.
  const auto detach = [this] { if (const auto handler = onDetachRequested) handler(); };
  auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(content.get());

  if (provider == nullptr || ! provider->adoptWindowAction("Detach", detach))
  {
      windowMenu = std::make_unique<WindowMenuComponent>(config.getMenuButtonKey(), config.getMenuKey());
      windowMenu->setEntries({ { "Detach", "detach", {} } }, [detach](const juce::String&) { detach(); });
      strip->setAccessories({ windowMenu.get() }, strip->getHeaderHeight());
  }

  if (provider != nullptr)
      strip->setLeadingAccessory(provider->getTitleBarAccessory(), provider->getTitleBarAccessoryWidth());
  ```
- [x] `FloatingWindowComponent::releaseContent()`, first line: `if (auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(content.get())) provider->adoptWindowAction({}, nullptr);`.
- [x] `OsWindowComponent.cpp`:
  - `Frame::resized()`: `if (menu != nullptr) menu->setBounds(strip.removeFromRight(stripHeight));` so the accessory takes the edge when there is no menu.
  - Constructor, before `frame->setSize(...)`, replacing the `setEntries` call:
    ```cpp
    // A copy, so a handler that destroys this window does not destroy the function it is running.
    const auto attach = [this] { if (const auto handler = onAttachRequested) handler(); };
    auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(frame->content.get());

    if (provider != nullptr && provider->adoptWindowAction("Attach", attach))
    {
        frame->removeChildComponent(frame->menu.get());
        frame->menu.reset();
    }
    else
    {
        frame->menu->setEntries({ { "Attach", "attach", {} } }, [attach](const juce::String&) { attach(); });
    }
    ```
  - `releaseContent()`, after its null check: `if (auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(frame->content.get())) provider->adoptWindowAction({}, nullptr);`.
  - Include `Graphics/Components/Window/TitleBarAccessoryProvider.h` if not already included.
  - Class doc "a strip carrying the window menu with Attach" becomes "a strip carrying the window menu with Attach, unless the content's accessory adopts it".
- [x] Run `python scripts/run_unit_tests.py --filter PresetBrowserMenu`.
- [x] Docs:
  - `docs/conventions.md`, "Detach lives in a floating window's title-bar menu", append to the first bullet: "When the content's title-bar accessory is a preset browser, Detach and Attach move into its menu instead, so an effect window shows one menu (developer, 2026-10-24)."
  - History lines in the mirrors of `TitleBarAccessoryProvider`, `FloatingWindowComponent`, `OsWindowComponent`, `PresetBrowserComponent` and `EffectWindowContentComponent`.
- [x] Commit `fix(windows): an effect window carries Detach in its preset menu`.

## 2. The effect manual button

The effect window's browser shows a manual button whose `onManualButtonClicked` nothing wires.

- [x] `EffectUiContext.h`, after `presetSession`:
  ```cpp
  /** Opens the manual scoped to a chapter anchor; null in a screenshot entry. */
  std::function<void(const juce::String& scope)> openManual;
  ```
  - Add `#include <functional>`.
- [x] `EffectUi.h`, after `hasOwnManual()`:
  ```cpp
  /** The type's manual chapter anchor: its id prefix once its manual exists, else the Effects chapter. */
  [[nodiscard]] static juce::String chapterAnchor(EffectType type);
  ```
  - `EffectUi.cpp`: `return hasOwnManual(type) ? juce::String(EffectConfigs::info(type).idPrefix) : ManualAnchors::effects;` — the seven prefixes match the chapter anchors in `res/manual/*.md` (`reverb`, `delay`, `dist`, `eq`, `comp`, `chorus`, `filter`).
- [x] `EffectWindowContentComponent.cpp`, inside the `presetSession` block after the binding is built:
  ```cpp
  if (context.openManual)
  {
      const auto open = [openManual = context.openManual,
                         scope = EffectUi::chapterAnchor(EffectConfigs::typeOfSlot(slot))] { openManual(scope); };
      browser->onManualButtonClicked = open;
      browser->onOpenManual = open;
  }
  ```
  - Include `Effects/Canvas/EffectUi.h`.
- [x] `PluginEditor.cpp`, after `effectUiContext->presetSession = &p.getPresetSession();`: `effectUiContext->openManual = [this](const juce::String& scope) { manualViewer->open({}, scope); };`.
- [x] Not testable without a whole editor; verified by clicking each effect's manual button.
- [x] Docs: history lines in the mirrors of `EffectUiContext`, `EffectUi` and `EffectWindowContentComponent`.
- [x] Run `python scripts/run_unit_tests.py`, `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `fix(effects): the effect window's manual button opens its chapter`; set this plan's Status to finished and fix-4's to active.

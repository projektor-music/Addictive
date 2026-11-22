# Node popup pins on a gain press

A press on a cable-gain knob in the node popup pins it open, so a drag that leaves the popup no longer closes it; only a click outside closes a pinned popup.

## Status

- **Last completed:** chapter 1 — the plan is finished.
- **Next:** nothing.
- **Drift:** none, validated against `master` at 7daea8b.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Canvas/NodePopupComponent.h` | `PressWatcher` nested class, `isPinned()`, `onOutsideClick`, two fields. |
| `src/Effects/Canvas/NodePopupComponent.cpp` | Pinning on a gain press, the outside-click watcher. |
| `src/Effects/Canvas/EffectsCanvasComponent.cpp` | The hover-close skips a pinned popup; `onOutsideClick` closes it. |
| `res/manual/effects.md` | One Beginner sentence under Node Popup. |
| `docs/human-documentation/src/Effects/Canvas/NodePopupComponent.md` | The pin and why it exists. |
| `docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md` | The hover-close exemption. |

## 1. Pin on a gain press

The hover-close in `EffectsCanvasComponent::timerCallback()` closes the popup whenever `pointerKeepsPopup()` is false, which a knob drag leaving the popup triggers.

Not testable: drag feel, rule 2.

- [x] Add to `NodePopupComponent.h`, including `"Graphics/Units/ParameterPopupComponent.h"`:

  ```cpp
  public:
      /** True once a press has landed on a cable-gain knob; stays true until the popup is destroyed. */
      [[nodiscard]] bool isPinned() const noexcept { return pinned; }

      /** Fired, from the global press listener, when a pinned popup sees a press outside itself and outside every parameter popup; the owner must close it asynchronously. */
      std::function<void()> onOutsideClick;

  private:
      /** Listens on every gain knob to pin the popup, and once pinned on the desktop for an outside press. */
      class PressWatcher final : private juce::MouseListener
      {
      public:
          /** Stores `owner` by reference; the watcher is its member, so it cannot outlive it. */
          explicit PressWatcher(NodePopupComponent& owner);

          /** Removes the global listener if still added. */
          ~PressWatcher() override;

          /** Adds this as a listener on `knob` and its children. */
          void watchKnob(juce::Component& knob);

          /** Begins listening to every press on the desktop. Idempotent. */
          void startGlobal();

      private:
          void mouseDown(const juce::MouseEvent& event) override;

          NodePopupComponent& owner;
          bool listeningGlobally = false;

          JUCE_DECLARE_NON_COPYABLE(PressWatcher)
      };

      /** Pins the popup and starts the outside-click listener a message-loop turn later. */
      void pin();

      bool pinned = false;
      /** Declared before `rows`, so every knob holding it as a listener is destroyed first. */
      PressWatcher pressWatcher { *this };
  ```

- [x] Move the `pinned` and `pressWatcher` fields above `std::vector<Row> rows;` in the private field block.
- [x] In `rebuildRows()`, call `pressWatcher.watchKnob(*row.gain)` right after `addAndMakeVisible(row.gain.get())`.
- [x] `PressWatcher::watchKnob(knob)` is `knob.addMouseListener(this, true)`; `startGlobal()` mirrors `ParameterPopupComponent::OutsideClickWatcher::start()`; the destructor calls `juce::Desktop::getInstance().removeGlobalMouseListener(this)` when `listeningGlobally`.
- [x] `PressWatcher::mouseDown(event)` pins on a press inside the popup and reports one outside it:

  ```cpp
  const auto* pressed = event.originalComponent;
  const bool inside = pressed == &owner || (pressed != nullptr && owner.isParentOf(pressed));

  if (inside)
  {
      if (! owner.pinned)
          owner.pin();   // only gain knobs and the desktop feed this listener, so an inside press is a gain press
      return;
  }

  if (owner.pinned && ! ParameterPopupComponent::isInsideAnyPopup(pressed) && owner.onOutsideClick)
      owner.onOutsideClick();
  ```

- [x] `pin()` sets `pinned = true` and calls `pressWatcher.startGlobal()` through `juce::MessageManager::callAsync` with a `juce::Component::SafePointer<NodePopupComponent>`, like `ParameterPopupComponent::parentHierarchyChanged()`.
- [x] In `EffectsCanvasComponent::timerCallback()`, change the close condition to `if (! armed && ! nodePopup->isPinned() && ! pointerKeepsPopup(pointer))`.
- [x] In `EffectsCanvasComponent::openNodePopup()`, after `onEmptied`, set `nodePopup->onOutsideClick` to a `callAsync` on a `SafePointer<EffectsCanvasComponent>` that calls `closeNodePopup()`.
- [x] In `res/manual/effects.md` under Node Popup → Beginner, append: "Once you press a cable gain, the popup stays open until you click outside it."
- [x] Update both mirrored docs in `docs/human-documentation/src/Effects/Canvas/` with one sentence each: the developer wanted a drag that leaves the popup to keep it open, and a click outside to close it.
- [x] Run `python scripts/check_comments.py` and `python scripts/run_unit_tests.py` behind the rule 6 banner.
- [x] Commit as `fix(effects): a gain press pins the node popup until a click outside`.

# Effects 6 — Canvas keyboard

Makes every effect, node and cable reachable from the keyboard, with §4.3's modal effect-select / node-select model on top of the plugin's navigation grammar.

## Status

- **Finished 2026-10-17.**
- Order: fx-1-daw-limit-research → fx-2-patch-model → fx-3-parameters → fx-4-engine → fx-5-canvas → **fx-6-canvas-keyboard** → fx-7-filter → fx-8-eq → fx-9-compressor → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 3.
- Next: none; fx-7-filter is the active plan.
- Drift: fx-2 to fx-5 shipped as declared, plus the canvas read accessors `getZoom()`, `getMarquee()`, `getToastText()`, `getToastPoint()` and `getToastAlpha()`, and `res/manual/effects.md`'s overview not yet naming the canvas keys.
- Drift found while implementing: the face takes its canvas as a fourth constructor argument; the canvas gained `focusFace()`, `faceFocused()`, `showToastOnFace()`, `messageFor()` and `openKeyboardNodePopup()`, and `openWindow()` a `takeFocus` flag; the cable layer's `setPendingCable()` gained a `dashed` flag; Delete ignores Audio In and Audio Out; and a keyboard-opened node popup closes on Escape, or on the arrow back toward the face only from the popup itself or a row's face-side control, so the other arrows still move within its rows.

## Settled decisions

- Ctrl+N adds an effect, Ctrl+L enters node select and arms a cable, Ctrl+E opens the selected effect's window, Delete removes it (developer, 2026-10-16), because plain letters belong to the QWERTY note input.
- Keyboard multi-select is not built; the keyboard selects, moves between and deletes one effect at a time (2026-10-16 grilling).
- The canvas is a navigation level and every face a level inside it, so plain arrows already jump between effects spatially and Page Down enters a face's controls.
- In node select, Up and Down cycle the face's nodes (inputs top to bottom, then outputs), and the arrow pointing away from the face opens that node's popup as a navigable level; the opposite arrow leaves it.
- Arming a target auto-attaches when exactly one of its inputs is valid, else node select runs once more on the target's valid inputs (§4.3).
- An invalid target shows the canvas toast and stays armed; Escape cancels node select or an armed cable.
- Selecting a face from the keyboard pans it into view, and zooms to 100 % about it when the zoom is below 50 %.
- A keyboard-added effect spawns at the canvas centre and is selected and focused.
- The keyboard model has no test file of its own, since the unit-test cap is reached; the developer checks it by hand.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Canvas/CanvasKeyboardController.h` / `.cpp` | New: the modal state machine. |
| `src/Effects/Canvas/EffectsCanvasComponent.h` / `.cpp` | Navigation roles, key forwarding, reveal on focus. |
| `src/Effects/Canvas/EffectFaceComponent.h` / `.cpp` | Level role, key forwarding, node highlight. |
| `src/Effects/Canvas/NodePopupComponent.cpp` | Opened as a navigable popup. |
| `res/manual/keyboard-navigation.md`, `res/manual/effects.md` | The canvas keys. |
| `docs/conventions.md`, `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/src/Effects/Canvas/` | See chapter 3. |

---

## Chapter 1 — The state machine

This chapter declares the canvas's keyboard modes.

Not testable without a new test file.

### Declaration — `src/Effects/Canvas/CanvasKeyboardController.h`

```cpp
/**
    The canvas's keyboard modes: effect select (the navigation grammar), node select, and an armed cable.

    Faces forward every key here first; a key it returns false for goes on to the navigation controller. Message thread.
*/
class CanvasKeyboardController
{
public:
    CanvasKeyboardController(EffectsCanvasComponent& canvas, EffectsPatch& patch);

    enum class State
    {
        EffectSelect,     // arrows move between faces; nothing armed
        NodeSelect,       // arrows cycle the focused face's nodes
        Armed,            // a source output is armed; arrows move between faces
        TargetNodeSelect  // choosing among the target's valid inputs
    };

    /** Handles `key` with `focusedSlot`'s face focused; true when consumed. */
    bool keyPressed(const juce::KeyPress& key, int focusedSlot);

    /** Leaves any mode for EffectSelect and drops an armed source. */
    void cancel();

    [[nodiscard]] State getState() const noexcept { return state; }

    /** The node node select currently highlights, on the face that holds it. */
    [[nodiscard]] std::optional<EffectFaceComponent::NodeHit> getHighlightedNode() const noexcept { return highlighted; }

    /** The armed cable's source output, while Armed or TargetNodeSelect. */
    [[nodiscard]] std::optional<EffectsPatch::NodeRef> getArmedSource() const noexcept { return armedSource; }

    /** Called after every state or highlight change, so the canvas repaints and the faces redraw their nodes. */
    std::function<void()> onChanged;

private:
    /** Every node of `slot` in cycle order: inputs top to bottom, then outputs. */
    [[nodiscard]] std::vector<EffectFaceComponent::NodeHit> nodesOf(int slot) const;

    /** `slot`'s inputs the armed source could connect to. */
    [[nodiscard]] std::vector<EffectFaceComponent::NodeHit> validInputsOf(int slot) const;

    void attach(EffectsPatch::NodeRef input);          // connects, toasts any refusal, returns to EffectSelect
    void setState(State newState);

    EffectsCanvasComponent& canvas;
    EffectsPatch& patch;
    State state = State::EffectSelect;
    std::optional<EffectFaceComponent::NodeHit> highlighted;
    std::optional<EffectsPatch::NodeRef> armedSource;
    std::vector<EffectFaceComponent::NodeHit> cycle;    // the nodes Up and Down step through
    int cycleIndex = 0;
};
```

Key table (Ctrl is `ModifierKeys::commandModifier`):

| State | Key | Effect |
|---|---|---|
| any | Ctrl+N | `canvas.showAddMenuAtCentre()`; the chosen effect is selected and focused |
| any | Ctrl+E | `canvas.openWindow(focusedSlot)` and focus that window |
| EffectSelect | Delete / Backspace | remove the canvas selection if it holds the focused face, else the focused face; focus the nearest remaining face |
| EffectSelect | Ctrl+L | NodeSelect on the focused face, highlighting its first node |
| NodeSelect | Up / Down | previous / next node in the cycle, wrapping |
| NodeSelect | Left on an input, Right on an output | open that node's popup as a navigable level |
| NodeSelect | Ctrl+L or Enter on an output | arm it, go to Armed |
| NodeSelect | Ctrl+L or Enter on an input | toast "Pick an output to start a cable" |
| Armed | arrows, Page Up/Down, Tab | not consumed: the navigation grammar moves between faces |
| Armed | Ctrl+L or Enter on a face | one valid input → `attach`; several → TargetNodeSelect over them; none → toast with the reason `canConnect` gave for the first input, stay Armed |
| TargetNodeSelect | Up / Down | cycle the valid inputs |
| TargetNodeSelect | Ctrl+L or Enter | `attach` the highlighted input |
| NodeSelect, Armed, TargetNodeSelect | Escape | `cancel()` |

### Checkboxes

- [x] Write `CanvasKeyboardController` as declared and implement the key table.
- [x] Commit `feat(effects): canvas keyboard modes`.

---

## Chapter 2 — Wiring into the canvas and navigation

This chapter makes the canvas and faces navigation levels and routes their keys through the controller.

Not testable: interaction.

### Changes

- `EffectsCanvasComponent`: `setNavigationRole(Role::Level)`; owns `CanvasKeyboardController keyboard;` exposed as `[[nodiscard]] CanvasKeyboardController& getKeyboard() noexcept`; `getNavigationChildren()` returns the faces in ascending slot order, then the Fit and 100% buttons; adds `void showAddMenuAtCentre();` (the add menu anchored at the canvas centre, opened with `beginKeyboardNavigation()`) and `void revealFace(int slot);` (pan to centre the face when its screen rectangle is not fully inside the canvas, and zoom to 100 % about it when the zoom is below 0.5, then `writeView()`).
- `EffectFaceComponent`: `setNavigationLevel(true)`; `keyPressed` forwards to the owning canvas's `getKeyboard().keyPressed(key, slot)` (the face is handed its canvas at construction) and returns its answer; `focusGained` calls `canvas.revealFace(slot)` when `Navigable::isKeyboardActivationInProgress()` or keyboard navigation is enabled; `paintOverChildren` rings the highlighted node (2 px, `nodeConnectedKey`) and the armed source (filled), read from the controller.
- The canvas paints, while Armed, a dashed pending cable from the armed source to the focused face's left edge, through the cable layer's `setPendingCable`.
- `NodePopupComponent` opened from the keyboard is registered with `NavigationHost::findFor(*this)->addNavigablePopup(popup)` and focused; the arrow back toward the face closes it and refocuses the face, staying in NodeSelect.
- The canvas's `keyPressed` (Delete from fx-5) also forwards Ctrl+N to the controller, so the keys work on an empty canvas with nothing selected.

### Checkboxes

- [x] Make the changes above.
- [x] Commit `feat(effects): canvas keyboard navigation`.

---

## Chapter 3 — Manual and documentation

This chapter documents the keys.

Testable under the existing `ManualCoverageTests`.

### Checkboxes

- [x] Add the canvas keys to `res/manual/keyboard-navigation.md`'s key list, and an Advanced-band paragraph to the Effects chapter overview in `res/manual/effects.md` naming them.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage`; it must pass.
- [x] Append to `docs/conventions.md` → "Keyboard navigation": "- The effects canvas adds Ctrl+N (add effect), Ctrl+L (node select, then arm a cable), Ctrl+E (open the effect's window) and Delete; Escape leaves node select or drops an armed cable (settled 2026-10-16)."
- [x] Add `CanvasKeyboardController` to `docs/structure.md`.
- [x] Add to `docs/glossary.md`: "### Node select" — "The canvas's keyboard mode where Up and Down step through one effect's nodes, and Ctrl+L arms an output as a cable's source."
- [x] Write `docs/human-documentation/src/Effects/Canvas/CanvasKeyboardController.md`, recording the rejected plain-letter keys (QWERTY note input owns them).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, make fx-7 active, and commit `docs: effects canvas keys`.

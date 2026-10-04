# NavigationController

The editor's keyboard-navigation state, built 2026-10-04.

## Design

- Selection is real JUCE keyboard focus, so "whoever has focus handles keys" holds and a text field keeps its arrows; only keys the focused component declined reach the controller.
- Arrows pick the nearest stop on screen in the pressed direction, from bounds, and do nothing when there is none — the developer chose that arrows never leave the current level.
- The spatial pick prefers a candidate sharing the row or column, then nearness with a sideways gap weighted double, then the straighter line, then declared order.
- Page Down into a level selects the child last selected there, else the first in declared order, which the developer chose over always starting at the first.
- Tab and Shift+Tab walk the level in declared order and stop at its ends.
- A mouse press seeds the selection silently and hides the ring, which shows again on the next navigation key, so a mouse user never sees it.
- A target outside the editor's tree, such as a floating window, takes its outermost Level ancestor as its own root.
- Focus moving to a container of the selection is ignored, because a stop that does not want focus hands it to its parent.
- After every key adjust that moved something, the controller announces a value change, so a screen reader speaks each step.


## Navigation as a mode (2026-10-04)

The controller can be disabled, which passes every key through and hides the ring; while enabled the ring always shows, a press on an adjustable stop lands straight in adjust mode, and `isRootChild()` tells the overlay which rings to draw inside.


## Centred scrolling and armed arrows (2026-10-04)

`revealInViewports()` centres the selection, clamped to the content, so the view holds still until the selection crosses the middle (the developer's described behaviour); while a modulator is armed, plain arrows in adjust mode move its depth.


## Selection without focus (2026-10-04)

`select()` gives focus only to a stop whose `takesFocusWhenSelected()` answers true.

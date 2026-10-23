# NavigationAccessibility

The screen-reader handlers for every kind of navigation stop, built 2026-10-04.

## Design

- The developer chose to ship the handlers with the navigation set, one per kind of stop, rather than as a set of their own.
- A parameter leaf's name and value text come from its `EditableParameter`, so a screen reader reads what the parameter popup shows.
- A button presses through `performClick()`, so a screen-reader press runs exactly what a click runs; a latching button reports itself as a checkable toggle.
- A dropdown is a combo box whose value is the selected entry's text and whose press opens its list under keyboard navigation.
- Graph handles and curve points are not exposed, because their values stay reachable through the envelope card's knobs and fields.

- 2026-10-23: a dropdown reports its trigger text, so a screen reader hears the same name the trigger draws.

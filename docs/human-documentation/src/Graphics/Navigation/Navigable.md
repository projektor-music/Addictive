# Navigable

The contract a component implements to take part in keyboard navigation, built 2026-10-04.

## Why a mixin

- It is not a `juce::Component`, because the slider family derives `juce::Slider` and cannot share `BaseComponent`'s branch — the same constraint `LayoutParticipant` and `ParameterEditable` are shaped around.

## Design

- Three roles: Transparent (not a stop; its descendants belong to the enclosing level), Level (stepped into with Page Down) and Leaf (a button, a parameter, a menu opener).
- A level's children default to its nearest navigable descendants in child order; a component overrides `getNavigationChildren()` only where that order is wrong.
- Sub-items exist for painted stops, such as a graph's handles, that are not components of their own.
- `isKeyboardActivationInProgress()` lets an opener tell a key from a click, so a keyboard-opened menu can take focus while a mouse-opened one does not.
- `notifyAccessibilityValueChanged()` tells a listening screen reader a stop's value changed, which the controller calls after every successful key adjust so each step is spoken.


## isModulationArmed (2026-10-04)

`isModulationArmed()` lets the controller send plain arrows to `adjustModulation()` while a modulator is armed, as an armed drag does.


## takesFocusWhenSelected (2026-10-04)

`takesFocusWhenSelected()` lets a text field be selected without taking focus, so arrows stay with navigation until Enter starts typing.

# BaseTextEditorComponent

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md).
- The contract it exists to carry: [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md).
- Its two older siblings, standalone for the same reason: [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) and [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md).
- Its only concrete subclass: [`docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md`](docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" — the `Base<Distinction><Type>` naming rule and the known-branches list this is the fourth entry in.

## Role
Gives a `juce::TextEditor` the same box model and layout contract every other widget in this folder has, and nothing else.

## Design reasoning

**It is a standalone sibling because C++ forces it to be, not by choice.** JUCE declares `Component` as a plain base in `TextEditor` rather than a virtual one, so a class inheriting both a `Component`-rooted base and `juce::TextEditor` would carry two ambiguous `Component` subobjects. This is the same diamond that makes [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) and [`BaseViewportComponent`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) standalone, and it applies to any `Component`-rooted JUCE branch. This is the fourth.

**It carries no behaviour, and that is the same shape as the viewport base rather than the slider one.** The interactive bases duplicate a little hover/press bookkeeping because they are a behavioural family; there is nothing here to duplicate. `asComponent()` is the whole class.

**Deriving `juce::TextEditor` rather than writing a field is the entire point.** Text editing is deep — caret placement, selection, clipboard, IME, Home/End, in-field undo — and JUCE has all of it. The rejected alternative was writing the field by hand inside whatever needed it first: total control over appearance and nothing new in the hierarchy, at the price of reimplementing every one of those behaviours and leaving the next place that needs a text field to start over. A second rejected option was dropping a raw `juce::TextEditor` in and colouring it inline, which is fastest to something working but would make it the one widget in the plugin outside [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) — unable to take part in `layoutRow()` or in the editor-wide downscale.

**No `using` declaration is needed here, and that was checked rather than assumed.** `BaseViewportComponent` carries `using LayoutParticipant::getContentBounds;` because `juce::Viewport` declares that exact name and C++ resolves ambiguity before access. `juce::TextEditor` declares `getTextHeight()`, `getBorder()` and `setBorder()`, none of which collide: `LayoutParticipant`'s font helper is `resolveTextHeight()` and its box helpers are `getBorderBounds()`/`getContentBounds()`. **The absence is recorded deliberately** — without it, a reader cannot tell a clean check from a skipped one.

## History & evolution

**Created 2026-08-25**, as the first step of building the plugin's text-entry family. Before it, nothing in `src/` called `setWantsKeyboardFocus`, no component accepted a keystroke, and the module doc still listed keyboard focus among the deferred items.

**It arrived last of the four siblings, and that ordering is informative.** The slider base came out of the 2026-07-05 consolidation, the viewport base out of Chapter 3 of the same plan, and both predate [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) itself — they were written duplicating the layout contract and had it factored out from under them in 2026-08-20. This one is the first sibling written *after* that factoring, so it never carried a copy of the box model at all. That it is a dozen lines is the evidence the factoring worked.

## Open questions / friction with Plugin-vision

- **A fifth sibling will hit the same three questions**, and the pattern is now stable enough to name them: check the JUCE class for name collisions with `LayoutParticipant`; check whether the JUCE class insets or paints its own content in a way the box model has to take over; and decide whether it is a behavioural family or, like this one and the viewport, only a layout adapter.
- **Nothing forces the collision check.** It is prose in this doc and in `docs/conventions.md`, verified by a compile error if it is wrong — which is a real backstop, but only for collisions that are ambiguous rather than merely confusing.

## Reference

- `BaseTextEditorComponent() = default` — no construction work of its own.
- `~BaseTextEditorComponent() override` — out-of-line, anchoring the vtable to one translation unit. Kept for the same reason the other bases keep theirs; see [`docs/conventions.md`](docs/conventions.md) → "Empty destructors".
- `juce::Component& asComponent()` / `const juce::Component& asComponent() const` — `return *this`, so `LayoutParticipant`'s box maths can reach `getLocalBounds()` and `isTransformed()`.
- `JUCE_DECLARE_NON_COPYABLE` — no leak detector, matching the other two behaviour-free bases.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BaseTextEditorComponent.h`](src/Graphics/Components/BaseTextEditorComponent.h)
- [`src/Graphics/Components/BaseTextEditorComponent.cpp`](src/Graphics/Components/BaseTextEditorComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Components/LayoutParticipant.cpp`](src/Graphics/Components/LayoutParticipant.cpp)
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/TextEditor/TextEntryComponent.h`](src/Graphics/Components/TextEditor/TextEntryComponent.h)

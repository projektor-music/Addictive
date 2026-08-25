# TextEntryConfig

## Related docs
- The component it styles: [`docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md`](docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md).
- Parent module doc: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- The colour-role type its five keys resolve through: [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md).
- The two box-model bands its edge keys name: [`docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md).
- [`docs/glossary.md#awarded`](docs/glossary.md#awarded) — the "a config is awarded, not automatic" rule under which this component earned one.

## Role
Visual style data for a `TextEntryComponent`: five colour roles, a font and its maximum height, an outline width, and the four box-model fields.

## Design reasoning

**A config is awarded here on the stated criterion** — will a user ever want to edit this component's appearance through the live editing system? A field that will appear on every parameter in the plugin is squarely yes. This is the "awarded, not automatic" rule applied rather than assumed; a component that only ever grouped two things would not qualify.

**Five colour roles rather than the usual three, because a text field has two states no other widget here does.** A caret and a selected run of text are genuinely separate roles rather than reuses of the outline or text colour: a caret matching the text would vanish inside it, and a selection band matching the background would not read as selected. Every other widget in this folder gets by with background/outline/text because none of them has a cursor.

**The outline is `Selected`, not the read-only labels' `Foreground_2`.** A field that is taking keystrokes has to be findable at a glance, and it is the only widget on screen that ever is. The background stays `Textfield` — the same role the read-only value labels use — so an editable field and the label it replaces read as the same control in two states rather than as two unrelated widgets.

**Caret and selection take `Selected` and `Foreground_1`.** `Selected` is the one role in the palette that already means "this is where you are", which is exactly what a caret says. The selection band goes to `Foreground_1` instead, because a band in the caret's own colour would be loud enough to compete with the text sitting on it.

**It carries both a margin and a padding key**, where most component configs carry only a margin. That is not symmetry for its own sake: the padding is load-bearing, because `juce::TextEditor` insets its own text and the component feeds it the box model's numbers. A padding key here that nothing consumed would be the "a constant nobody can honour" defect — see [`TextEntryComponent`](docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md) for how it is consumed.

**`textHeight` is a maximum rather than a fixed size**, following the settled height-only constraint every other text-bearing config here follows. The component resolves it through `LayoutParticipant::resolveTextHeight()`.

## History & evolution

**Created 2026-08-25**, with its component and base, as part of building the plugin's first editable text. It has no predecessor — there was no text-entry widget to have styled.

**Its padding values were authored wrong on the first pass** and fixed in the same session: `EdgeConfig`'s four-value constructor is clockwise from the top, so the intended "wider on the left, where the caret sits" is `(1, 2, 1, 3)` and the first version wrote `(1, 3, 1, 2)`. Recorded because the failure mode generalises — the two-value form is horizontal-then-vertical, deliberately diverging from CSS, and the four-value form matches CSS exactly, so the two shorthands read differently and a wrong guess produces a plausible-looking box.

## Open questions / friction with Plugin-vision

- **The colour keys are named after the widget, not after an owner.** The naming rule concatenates the owning grouping with the family (`PresetBrowserMenu_Background`), which needs an owner to exist; this field currently has none, so its keys are `TextEntry_*` off its own general key. If a popup or a preset-name field ends up wanting a visually distinct variant, that is when the owner-prefixed form arrives — and the existing keys should stay as the general ones rather than being renamed.
- **No hover or select state is populated.** All five roles are single-state, so the config carries no way to express a focused-versus-unfocused appearance beyond the outline being `Selected` at all times. Whether an unfocused field should look different is unsettled, and only becomes a real question once a field is ever visible without focus.

## Reference

- `TextEntryConfig(backgroundKey, outlineKey, textKey, caretKey, selectionKey, font, textHeight, outlineWidth, fixedWidth = std::nullopt, fixedHeight = std::nullopt, marginKey = std::nullopt, paddingKey = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — the field's fill colour role.
- `getOutlineKey() const` — the field's outline colour role.
- `getTextKey() const` — the edited text's colour role; also used for selected text.
- `getCaretKey() const` — the blinking caret's colour role.
- `getSelectionKey() const` — the fill behind a selected run of text.
- `getFont() const` — which `FontManager` font the text uses.
- `getTextHeight() const` — the **maximum** font height in pixels, not a fixed size.
- `getOutlineWidth() const` — outline stroke width in pixels.
- `getFixedWidth() / getFixedHeight() const` — per-axis fixed size, or `std::nullopt` for a flexing axis.
- `getMarginKey() / getPaddingKey() const` — the two box-model bands, or `std::nullopt`.
- `bool operator==(const TextEntryConfig&) const = default` — field-by-field, for the `ConfigFactory` round-trip test.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/TextEntryConfig.h`](src/Graphics/Configs/Components/TextEntryConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/TextEditor/TextEntryComponent.h`](src/Graphics/Components/TextEditor/TextEntryComponent.h)
- [`src/Graphics/Components/TextEditor/TextEntryComponent.cpp`](src/Graphics/Components/TextEditor/TextEntryComponent.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Shared/EdgeConfig.h`](src/Graphics/Configs/Shared/EdgeConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)

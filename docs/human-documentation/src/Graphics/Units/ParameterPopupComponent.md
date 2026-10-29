# ParameterPopupComponent

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md).
- The contract that raises it: [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md).
- What it now edits, instead of a `juce::RangedAudioParameter`: [`docs/human-documentation/src/Core/Parameters/EditableParameter.md`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), and the adapter every current caller hands it: [`docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md`](docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md).
- The config it styles from: [`docs/human-documentation/src/Graphics/Configs/Units/ParameterPopupConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/ParameterPopupConfig.md).
- Its editable child: [`docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md`](docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md).
- The parser it commits through: [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md), and the tempo a note value resolves against: [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.6 (I5) — the surface this implements.
- [`docs/human-documentation/src/Graphics/Units/ModulationRowComponent.md`](docs/human-documentation/src/Graphics/Units/ModulationRowComponent.md)
- [`docs/human-documentation/src/Modulation/Modulatable.md`](docs/human-documentation/src/Modulation/Modulatable.md)
- [`docs/human-documentation/src/Modulation/ModulationUiState.md`](docs/human-documentation/src/Modulation/ModulationUiState.md)
- [`docs/glossary.md#parameter-popup`](docs/glossary.md#parameter-popup).
- [`docs/conventions.md`](docs/conventions.md) → "Typed fields commit on Enter, cancel on Escape, and commit on click-away".

## Role
The one *everything about this parameter* popup: its name, its value as editable text with its unit, and the range that value has to fall in.

## Design reasoning

**It is the vision's I5 surface, built value-editing-half first, and that was the choice rather than the shortcut.** The vision already designates this popup as where a parameter's value is edited precisely and where its modulator list will live. Building the typing feature *as* the first slice of it means the popup's shape, positioning and lifetime get settled once. **Rejected: a shared floating entry component** that I5 would later embed — one less commitment now, two overlapping surfaces to reconcile later. **Also rejected: in-place editing per widget** — natural on [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md), but [`KnobComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md) deliberately has no text box at all ("a dial with a value arc around it, no text box and no thumb"), so a text affordance would have to be invented for it and the entry logic duplicated per widget.

**Its subject is exactly one parameter, and that fell out of a scope decision rather than being asserted.** `AhdsrGraphComponent` is excluded from typed input because **its parameters are already typeable in the knob row directly beneath the graph** — every value a graph handle controls has a draggable label under it, so a handle would be a second route to the same number, adding a gesture without adding reach. With the graph out, every remaining surface binds one parameter, and the awkward two-parameter case (the `DecayEnd` handle, which sets decay time horizontally and sustain level vertically) disappears with it.

**Three things, one of them editable.** The **name** is mandatory rather than decorative: the harmonic bank puts 1024 near-identical bars side by side, and positional context alone cannot say which one was clicked. The **value field** is seeded with what the parameter itself prints, so the popup never becomes a second formatting of the same number. The **range hint** runs both endpoints through the same formatter — nearly free once the parameter owns its formatting, and exactly what someone about to type a number needs.

**Nothing else in v1.** *Rejected: a reset action* — already double-click on every in-scope family. *Rejected: copy/paste of a value* — a small system of its own (what does pasting a dB value into a millisecond parameter mean?) and nothing else in the plugin has one.

**Named for the parameter, not for typing.** `ParameterPopupComponent` matches the vision's own vocabulary, so the code and the vision doc use one word for one thing, and it stays correct once the modulator list moves in. *Rejected:* `ValueEntryPopupComponent` (a misnomer the moment the modulator list lands) and `ParameterEditorComponent` (collides with both `PluginEditor` and `juce::TextEditor` in a file that includes both).

**Constructible standalone, and that is a hard requirement.** The screenshot harness renders each component in isolation, so a popup that could only exist through the raise path would be untestable — and [`ParameterEditable`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) is then only "construct it, then parent it", not a second construction path.

**Commit semantics: Enter commits, Escape cancels, clicking away commits.** That is how text fields behave everywhere else. *Rejected: click-away cancels* — safer against accidents, but "I typed it, clicked back on the knob, and nothing happened" is the more confusing failure. *Rejected: live commit per keystroke* — typing `500` passes audibly through 5 and 50, and hands the host a gesture per keystroke.

**A refusal leaves the text as typed and the popup open.** Blanking or reverting it would take away the only evidence the user has that the input did not land. Out of range is **not** a refusal: `20000` on a 16-second time commits 16000, because clamping is what dragging already does and typed and dragged input should behave alike.

**A note value converts once, at commit.** `1/8` at 120 BPM writes 250 ms and the parameter stays an ordinary free-running time; a later tempo change does not move it. *Rejected: switching the parameter into a live tempo-synced mode* — a real system of its own (per-parameter sync state, preset serialization for it, the audio thread reading tempo per block, the label printing `1/8` instead of ms, and a defined way back to free mode). *Also rejected: keeping the note string on display while the value stays fixed ms* — display state that must be invalidated on drag, preset load, host automation and tempo change, with nothing enforcing it stays truthful.

**The unit is recovered from what the parameter prints.** The parameter owns its unit as a display *string*, not as a `ParameterFormats::Unit`, so the popup matches the string back to the enum. An unrecognised suffix falls back to `Normalised` — a plain number — which is the behaviour least likely to surprise for a parameter whose label came from somewhere other than `ParameterFormats`.

**It edits an [`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), not a `juce::RangedAudioParameter`** (2026-08-28). The popup turned out to need nine value operations and a subscription and nothing else, so that set was named as an interface — which is what lets one popup serve both host parameters and bulk state. The harmonic arrays are moving into domain state precisely because they cannot be host parameters, and a popup hard-typed to one would have had to be duplicated or bypassed for them.

**Two pieces of machinery left with that change, and both went to the adapter.** The `committing` flag existed for one specific race — writing the parameter fired the popup's own listener callback, which would otherwise reseed the field with the clamped value while the user was still looking at what they typed. It is now the editable's own rule that a write made through it does not call its own listeners back, so the popup needs no flag. The `callAsync` hop went with it: the editable promises the message thread, so `editableValueChanged()` reseeds directly, with no hop and no `SafePointer` to guard one.

**It carries no ratios in its config.** How the popup divides itself is structure and stays as local constants, the same split `TuningComponent` settled. The range row takes *whatever remains* rather than a third computed height, because three rounded-down thirds strand a pixel and the row that should absorb it is the one nobody measures against.

**The list grows the popup DOWNWARD, and nothing above it moves.** `resized()` takes the list off
the bottom of the content box *before* the three original rows divide what is left, so those rows
divide the same box they always divided. The alternative -- keeping the popup's height and
re-proportioning -- would have shrunk the value field the moment a modulator was assigned, which is
the opposite of what a precision surface should do when the parameter gets more interesting.

**The header line carries the count and is absent, not empty, when there are none.** A popup over an
unmodulated control is byte-for-byte the popup it was before this section existed -- same height,
same rows, no gap where a list would go.

**The list rebuilds wholesale on the assignment entry's watch, never in place.** A
[`ModulationRowComponent`](docs/human-documentation/src/Graphics/Units/ModulationRowComponent.md)
addresses its depth through an entry ELEMENT, and a removal shuffles every index above it -- so
refreshing rows in place would leave a row editing its neighbour. The rebuild compares the wanted
source list against what is built and returns early when they match, so a tick that changed some
other target's assignments does not throw away a row a user is part-way through dragging.

**Its `getFixedHeight()` is the one axis not simply forwarded from the config**, and that asymmetry
is the mechanism behind the promise above.

**The modulation state arrives as a nullable pointer, defaulting to none.** A popup raised from a
control that was never wired -- or built by the screenshot harness, which has no editor -- lists
nothing and needs to say nothing. `ParameterEditable::raiseParameterPopup()` gets it by
`dynamic_cast`ing the raising WIDGET to
[`Modulatable`](docs/human-documentation/src/Modulation/Modulatable.md): the two mixins cannot see
each other, and the component both sit on is the only thing that knows it has both.

## History & evolution

**Created 2026-08-25**, the third of four sequenced plans and the one that is actually the feature. It depends on both of its predecessors: the parser and per-parameter presentation from the first, and the editable field from the second.

**The trigger was settled here rather than in the vision doc**, which had been *leaning* Shift+click. That lost on a collision: Shift is reserved plugin-wide for modulation-related interactions on a parameter control, which is precisely this surface, so Shift+click would have needed that convention amended in the same commit. Right-click won because double-click is already spent on reset across all three families and right-click is the route producers know from Vital and Serum, with no modifier to discover. Also rejected: **Alt+click**, which reads straight off the "Alt = alternative action" rule and would have left right-click free, at the cost of a modifier the user must find; and **right-click into a small menu with a "Type value…" entry**, more extensible but two clicks on the plugin's most common precision action. The vision doc was updated to match, and that is the one edit this plan set made to it.

## Open questions / friction with Plugin-vision

- **The modulator list is built, as of 2026-09-13**, and the promise above was kept literally: the value row's bounds are identical with zero, one and two rows, which `ParameterPopupModulationTests` asserts rather than leaving to inspection. What is still missing from I5 is a **bypass** per assignment -- the entry carries an `enabled` lane the router honours and nothing writes it.
- **There is no outside-click dismissal of its own.** It dismisses on Enter, Escape, or the field losing focus — so a click elsewhere dismisses it only via focus loss. The menu list has an `OutsideClickWatcher` for exactly this and the popup does not; whether that matters is a manual-testing question.
- **The unit is recovered by string matching**, which works because `ParameterFormats` is the only thing that sets labels today. A parameter labelled from anywhere else parses as a plain number, silently.
- **Nothing verifies the raise gesture automatically**, and nothing can: the harness renders every component as its own top-level component, which is exactly the case `raiseParameterPopup()` refuses. Right-click, positioning and window-edge clamping are manual checks.

## Reference

- `ParameterPopupComponent(ConfigKeys::ParameterPopupType key, EditableParameter& parameter, const TempoSource* tempo, ModulationUiState* modulation = nullptr, ModTarget target = ModTarget::None)` — resolves the config, builds the four children, seeds the field, wires the three commit callbacks and subscribes to the editable. `tempo` may be null, in which case note values resolve against `TempoSource::fallbackBpm`. `modulation` may be null and `target` may be `None`, which is what a control that was never wired passes — the popup then lists nothing and is exactly what it was before the list existed.
- `~ParameterPopupComponent() override` — drops the assignment watch, then deregisters from the editable. Required: the editable outlives the popup, which is why a widget owning its own editable dismisses the popup before that member is destroyed.
- `std::function<void()> onDismiss` — fired when the popup is finished. **Do not destroy the popup synchronously from inside it**; it fires from the popup's own handlers.
- `getModulationRowCount()` — how many modulator rows the popup is showing. Zero on an unmodulated target.
- `getValueRowBounds()` — the value row's rectangle, exposed because "it did not move" is the one property this section was designed around and is not observable any other way.
- `rebuildModulationRows()` *(private)* — rebuilds the list from the router, resizes the popup and re-lays it out. Returns early when the wanted source list matches what is built.
- `getModulationListHeight()` *(private)* — header plus rows; zero when there are none.
- `getFixedWidth() / getMarginKey() / getPaddingKey()` — pure forwarding from the config.
- `void paint(juce::Graphics&) override` — fills and outlines the border box. Not `fillAll()`, which would flood the margin band.
- `void resized() override` — the list off the bottom FIRST, then name row, value row (field plus unit column), range row taking the remainder, then the header and rows inside the list band.
- `bool commit()` *(private)* — parses, clamps, and writes as one host gesture. Returns whether the text was accepted.
- `void refreshFromParameter()` *(private)* — seeds the field with the parameter's own text.
- `ParameterFormats::Unit resolveUnit() const` *(private)* — matches `getLabel()` back to the enum, falling back to `Normalised`.
- `void editableValueChanged() override` *(private)* — reseeds the field. Message thread, guaranteed by the editable; the popup's own commit never arrives here.

## Source files

**Documents this file:**
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Graphics/Units/ParameterPopupComponent.cpp`](src/Graphics/Units/ParameterPopupComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Configs/Units/ParameterPopupConfig.h`](src/Graphics/Configs/Units/ParameterPopupConfig.h)
- [`src/Graphics/Components/TextEditor/TextEntryComponent.h`](src/Graphics/Components/TextEditor/TextEntryComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)

## Keyboard navigation (2026-10-04)

- A navigation level outside the editor's tree, which makes the popup a root of its own.
- The level carries a Title Case title, which a screen reader announces as the group's name.


## Keyboard mode (2026-10-04)

In keyboard navigation mode the popup opens as a level rather than straight into typing (the developer's call), Escape closes it, and focus leaving it closes it.

Since 2026-10-18 the popup closes only on a press outside it, and pressing anything inside it, a modulator row included, works that control instead (TODO 2026-10-17, later testing).

A press outside still commits the typed value first, and a refused value keeps the popup open, as clicking away did before.

**Rows per copy (2026-10-29).** The popup lists one row per assignment with its occurrence and rebuilds when either a source or an occurrence in the list changes.

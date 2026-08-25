# Typed Parameter Input — Plan B: The Text-Editor Component Family

It is **plan B of four** in a sequenced set written in one grilling session on 2026-08-24:
**A → B → C → D.** Plan A (`2026-08-24_typed-input-a-parameter-presentation.md`) is finished.
Plan C is next, and still carries its own ⛔ banner.

---

## Status

**Implemented 2026-08-25.** All four chapters complete. Two commits: the code, then the
documentation. **Its one manual verification has been lifted into plan D, Chapter 5.1** — the whole
set's manual pass is one sitting at one build, and a checkbox left open in a finished plan is how a
verification pass gets quietly lost.

- **Last completed:** Chapter 4 — three new mirrored docs, the components module doc's focus section,
  four `conventions.md` entries and two `lessons.md` entries.
- **Next:** nothing in this plan. Its outstanding check now lives in `2026-08-24_typed-input-d-harmonic-bank.md` § 5.1, and
  plan C is what made it performable — that plan is the first thing to place a `TextEntryComponent`,
  so there is finally something to type into.
- **Why it could not be done here:** nothing placed a `TextEntryComponent`. The screenshot entry
  constructs one headlessly and the unit suite exercises its layout, but no UI surface hosted one.
  That is not an oversight in the plan — a component family built as general infrastructure has no
  consumer by definition until something consumes it.
- **Verification at close:** full unit suite green (new `TextEntryComponentTests`), all screenshots
  passing with one new baseline, `check_comments.py` and `check_doc_links.py` both at 0.

---

## Why this plan exists

Plan C's popup needs an editable text field, and the plugin has none. Nothing in `src/` calls
`setWantsKeyboardFocus`, no component accepts a keystroke, and `BaseComponent`'s own doc still lists
keyboard focus as deferred. So the field is not a detail of the popup — it is a new component family,
and it is the first place in this codebase where keyboard focus becomes real.

Text editing is deep: caret placement, text selection, clipboard, IME, Home/End, undo within the
field. **Rejected alternative: writing the field by hand** inside the popup — total control over
appearance, nothing new in the hierarchy, but every one of those behaviours gets reimplemented and the
next place that needs a text field starts over. **Also rejected: dropping a raw `juce::TextEditor`
into the popup and colouring it inline** — fastest to working, but it would be the one widget in the
plugin outside `LayoutParticipant`, so it could not take part in `layoutRow()` or the global
downscale.

The chosen shape is the one the codebase has already used twice. `BaseInteractiveSliderComponent`
derives `juce::Slider` + `LayoutParticipant`; `BaseViewportComponent` derives `juce::Viewport` +
`LayoutParticipant` — standalone siblings rather than branches under `BaseComponent`, because JUCE's
`Component` base is not virtual and the diamond cannot be shared. This adds the **fourth** such
sibling for `juce::TextEditor`, and inherits all of JUCE's text behaviour instead of rewriting it.

The field is deliberately built as general infrastructure rather than as a popup part: a preset-name
field, the menu search box that `plugin-vision.md` §5 anticipates, and §13's config editor all want
the same widget.

## Files to be touched

**Created**
- `src/Graphics/Components/BaseTextEditorComponent.h` / `.cpp`
- `src/Graphics/Components/TextEditor/TextEntryComponent.h` / `.cpp`
- `src/Graphics/Configs/Components/TextEntryConfig.h`
- `docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md`
- `docs/human-documentation/src/Graphics/Components/TextEditor/TextEntryComponent.md`
- `docs/human-documentation/src/Graphics/Configs/Components/TextEntryConfig.md`

**Modified**
- `src/Graphics/Configs/ConfigKeys.h` — a `TextEntryType` enum and its `StateColorType` keys
- `src/Graphics/Configs/ConfigFactory.h` / `.cpp` — the new config's map, getter and setter
- `src/Tests/ScreenshotTestRunner.cpp` — an idle-state entry for the new widget
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — the new get/set pair
- `res/Skins/Default.json` — colours for the new `StateColorType` keys
- `docs/structure.md`, `docs/conventions.md`, `docs/lessons.md`

---

## Chapter 1 — `BaseTextEditorComponent`

The base exists for exactly one reason: to give a `juce::TextEditor` the layout contract every other
widget in the plugin has. It carries no behaviour of its own, the same way `BaseViewportComponent`
carries none — `asComponent()`, and whatever `using` declarations are needed to disambiguate names
`juce::TextEditor` also declares.

**Naming** follows `conventions.md`'s `Base<Distinction><Type>` rule, where `<Distinction>` names the
JUCE class this branch derives from instead of plain `Component`: `TextEditor` → `BaseTextEditorComponent`.

**Watch for**, and resolve the same way `BaseViewportComponent` resolved its `getContentBounds()`
collision: `juce::TextEditor` declares its own members that may collide with `LayoutParticipant`'s
box-model helpers. Check for a `getBorderBounds` / `getContentBounds` / `getTextHeight` clash before
writing the class, and disambiguate with a `using` rather than by renaming the contract.

**Contract once done:** a `BaseTextEditorComponent` can be handed to `layoutRow()` alongside any other
`LayoutParticipant`, and honours margin, padding and fixed size the same way.

- [x] Grep `lib/JUCE/modules/juce_gui_extra/.../juce_TextEditor.h` for names colliding with `LayoutParticipant`'s four getters and six helpers; note each one found.
  - **The header is in `juce_gui_basics/widgets/`, not `juce_gui_extra/`** — a small path error in the plan, noted so the next reader does not go looking in the wrong module.
  - **Result: no collisions.** `juce::TextEditor` declares `getTextHeight()`, `getBorder()` and `setBorder()`; `LayoutParticipant`'s font helper is `resolveTextHeight()` and its box helpers are `getBorderBounds()`/`getContentBounds()`, so none of the three meet. `resolveEdges`/`removeEdges`/`isResizable` are absent from the JUCE header entirely.
- [x] Create `src/Graphics/Components/BaseTextEditorComponent.h` / `.cpp`.
  - [x] `class BaseTextEditorComponent : public juce::TextEditor, public LayoutParticipant`.
  - [x] `asComponent()` returning `this`.
  - [x] `using` declarations for every collision found above, with a comment naming what collided.
    - **None needed.** The class instead carries a comment recording that the check was made and came back clean — without it a reader cannot tell a clean check from a skipped one, which is the whole value of having done it.
- [x] `docs/structure.md` — add the class with a one-line description saying why it is a standalone sibling.
- [x] Commit. *(Folded into Chapter 2's commit: the base is a dozen lines and has no consumer of its own, so committing it alone would have been a commit nothing could exercise.)*

## Chapter 2 — `TextEntryComponent` and its config

The concrete widget: a single-line, styled, config-driven text field. It is the thing plan C's popup
places, and the thing any future field reuses.

**A config is awarded here**, per `conventions.md`'s "a config is awarded, not automatic" rule, on the
stated criterion *"will a user ever want to edit this component's appearance through the live UI
editing system?"* — a field that appears on every parameter in the plugin is squarely yes.

`TextEntryConfig` fields: `backgroundKey`, `outlineKey`, `textKey`, `caretKey`, `selectionKey`,
`font`, `textHeight`, `outlineWidth`, optional `fixedWidth` / `fixedHeight`, optional `marginKey` /
`paddingKey`. Colour fields are `StateColorType` keys, not raw `ColorManager::Type` values, matching
every other config. `textHeight` is a **maximum**, not a fixed size, per the settled height-only
constraint. Give it a defaulted `operator==` for the round-trip test, like its siblings.

`StateColorType` key naming follows rule 8: the owning grouping concatenated with the family, one
underscore before the role — e.g. `ParameterPopupTextEntry_Background` once plan C names its owner.
Until then, name the first key set after this widget's own general key.

**Contract once done:** `TextEntryComponent(ConfigKeys::TextEntryType key)` produces a styled,
single-line field that participates in layout, exposes JUCE's `onReturnKey` / `onEscapeKey` /
`onFocusLost` callbacks unchanged, and paints from the config on every repaint rather than
snapshotting colours at construction.

- [x] Create `src/Graphics/Configs/Components/TextEntryConfig.h` with the fields above, `@param` docs on both the constructor and the class (per the two-surface rule), and `operator== = default`.
- [x] Add `TextEntryType` to `ConfigKeys.h`, plus its `StateColorType` keys, in alphabetical position.
  - Also two `EdgeType` keys, `TextEntry_Margin` and `TextEntry_Padding`, which the field list implied but the checkbox did not name.
- [x] Add the map, getter and setter to `ConfigFactory.h` / `.cpp`, respecting the ordering rule.
- [x] ~~Add the new colours to `res/Skins/Default.json`.~~ **Not needed, and the checkbox rests on a misreading.** `Default.json` holds `ColorManager::Type` *roles* (`Textfield`, `Selected`, `Foreground_1`, …), not `StateColorType` keys. A new `StateColorType` key points at an existing role, so a skin only changes when a genuinely new role is wanted — and all five this widget needs already exist.
- [x] Create `src/Graphics/Components/TextEditor/TextEntryComponent.h` / `.cpp`.
  - [x] Constructor resolves the config by key and holds it by **reference**, so a later style edit is tracked rather than snapshotted.
  - [x] `setMultiLine(false)`, `setReturnKeyStartsNewLine(false)`, `setSelectAllWhenFocused(true)`.
  - [x] Colours applied from the config at paint time via the `juce::TextEditor::ColourIds` set.
  - [x] Forward `getFixedWidth` / `getFixedHeight` / `getMarginKey` / `getPaddingKey` from the config.
- [x] Add a `ConfigFactoryTests` get/set round-trip for the new pair.
- [x] Add a `ScreenshotTestRunner` entry (idle state, posed with placeholder text). Confirm its `keyName` is unique across the whole suite — the duplicate-key validation pass will fail the run if not.
  - Posed with real text rather than left empty: an empty field renders as a bare box and would pass its baseline whether or not text, font and padding were being resolved at all.
- [x] **Added:** `src/Tests/UnitTests/TextEntryComponentTests.cpp`, for the box-model/JUCE handover below — the one part of this widget that is this project's logic rather than JUCE's, and the one a screenshot of a field with no neighbours cannot catch.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py --details`, then approve the new baseline after inspecting it.
- [x] Commit.

### Three things the plan did not anticipate, all in how JUCE and the box model meet

- **`juce::TextEditor::setBorder()` insets from the component's FULL bounds**, not from a border box.
  So that single number has to carry margin *and* padding together — feeding it padding alone puts
  the text inside the band the parent's layout reserved. `resized()` derives it as `getLocalBounds()`
  minus `getContentBounds()`, which keeps the global-scale rule in `LayoutParticipant`.
- **That write is mutually recursive.** `setBorder()` calls `resized()`, so setting the border from
  `resized()` does not terminate unless it is conditional on the value actually changing. A
  regression here is a stack overflow rather than a wrong pixel, which is why the test covers it by
  surviving a sweep of sizes at all.
- **`LookAndFeel_V4` fills and outlines a `TextEditor` over the full bounds**, at a stroke width of
  its own choosing — both of which belong to the box model. Both passes are suppressed (never
  chaining to `juce::TextEditor::paint()`; transparent `outlineColourId`/`focusedOutlineColourId`)
  and redrawn on the border box. This is the same defect `fillAll()` had in
  `TextLabelDraggableComponent`, arriving through the LookAndFeel instead of through the component.

## Chapter 3 — keyboard focus, and the DAW caveat

This is the first component in the plugin that wants real keyboard focus, so the precedent set here is
the one every later focusable component will copy.

Scope was settled deliberately narrow: **the field takes focus while it is open, and there is no
keyboard route to reach it.** `plugin-vision.md` §10's "Enter on a focused leaf opens the popup"
arrives with the keyboard-navigation plan, which is where the focus-order substrate belongs. **Rejected
alternative: building a minimum slice of §10 navigation here** — §10 is a LOCKED design with a
specific two-rule grammar (arrows within a level, PageUp/PageDown outward and inward), and an ad-hoc
slice risks a shape the real plan then has to undo. **Also rejected: no focus grab at all**, routing
keys through an editor-level key listener, which fights the framework and breaks §10's own
"whoever has focus handles keys" rule on the very first field.

§10 also already states that key capture inside a DAW is **best-effort** and host-dependent. That is
now a real, user-visible failure mode rather than a note about the future, so it is documented here
and repeated in the popup's own doc in plan C.

- [x] The field calls `setWantsKeyboardFocus(true)` and grabs focus when made visible.
- [x] It returns focus to whatever held it previously when it is dismissed — capture the previously focused component rather than assuming the top-level component.
  - **Dismissal is defined as becoming invisible, not as being destroyed**, and that is a deliberate narrowing. Returning focus from the destructor would mean calling `grabKeyboardFocus()` on a component that may itself be the parent currently being torn down. The cost is stated in the class block: an owner that destroys the field without hiding it first leaves focus where it was.
- [x] Document the threading and focus contract in the class `/** */` block: message thread only; takes focus on becoming visible; releases it on dismissal; **does not** guarantee focus inside a DAW.
- [x] ~~Manual verification (nothing automated covers focus): in the standalone build, confirm typing reaches the field, Escape and Return fire their callbacks, and focus returns afterwards.~~ **Lifted to `2026-08-24_typed-input-d-harmonic-bank.md` § 5.1.**
  - It could not be performed here at all: nothing placed a `TextEntryComponent` until plan C did.
  - **No automated test can cover focus either.** `juce::Component` only grants focus to a component that is *showing*, which means having a peer, which a headless console app never creates. An assertion about `hasKeyboardFocus()` would fail against correct code. The caret is unverifiable for the same reason, and additionally blinks.
- [x] Commit. *(Folded into Chapter 2's commit — the focus handling is four methods on the same new class, and splitting it out would have meant committing a class that took focus before it could paint.)*

## Chapter 4 — documentation

- [x] Write the three new `docs/human-documentation/` docs, including the rejected alternatives from this plan's opening chapter — they are the reasoning that lives nowhere else.
  - **Also updated `Components/_module.md`**, which the plan did not name. It carried keyboard focus on its own deferred list, and that list was the plan's own evidence that no component accepted a keystroke — so leaving it would have left the folder's module doc contradicting the folder.
- [x] `docs/conventions.md` — record the fourth `LayoutParticipant` sibling under the component-family entry, and the settled position that keyboard focus is per-component and DAW support is best-effort.
  - Four entries, not two. The three JUCE-versus-box-model findings above generalise past this widget and belong with the sibling rule rather than only in one component's doc.
- [x] `docs/lessons.md` — any `juce::TextEditor` name collision found in Chapter 1, since the next sibling will hit the same class of problem.
  - The lesson is that there was **none**, and that the check has to be made and recorded either way — a clean check and a skipped one are indistinguishable afterwards.
- [x] `docs/structure.md` — the new folder and all new files.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py` both clean.
- [x] Commit.

---

## Known issues

- **The manual focus pass is outstanding and now lives in `2026-08-24_typed-input-d-harmonic-bank.md` § 5.1.** Typing,
  Return, Escape and focus-return have never been exercised against a real window.
- **`onFocusLost` is left entirely to the owner, and the right behaviour is not obvious.**
  Commit-on-focus-lost and cancel-on-focus-lost are both defensible, and the choice probably should
  not vary per owner. Worth settling in plan C rather than guessing from a single consumer.
- **The caret is unverified by anything.** Its colour role is wired and its value is authored, but no
  automated test can grant focus and no screenshot can capture a blinking element. That it renders at
  all is taken on faith until someone looks.
- **No hover or focused-versus-unfocused appearance exists.** All five colour roles are single-state,
  and the outline is `Selected` at all times. Only becomes a real question once a field is ever
  visible without focus — which, given the popup shape plan C describes, it may never be.

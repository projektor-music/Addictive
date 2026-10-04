# TextEntryComponent

## Related docs
- The base it derives, and why that base is standalone: [`docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md`](docs/human-documentation/src/Graphics/Components/BaseTextEditorComponent.md).
- Parent module doc: [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md).
- The config it styles from: [`docs/human-documentation/src/Graphics/Configs/Components/TextEntryConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextEntryConfig.md).
- The box model it hands to JUCE: [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md).
- The read-only field it will sit beside: [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Keyboard focus is per-component, and DAW support for it is best-effort" — the precedent this component set.

## Role
A single-line, styled, config-driven field the user can type into — the plugin's only editable text, and the first component in it that accepts a keystroke.

## Design reasoning

**It is general infrastructure, not a part of whatever places it first.** A parameter-value popup, a preset-name field, a menu search box and the planned config editor all want the same widget. Building it inside the first consumer would have meant the second one either reusing something shaped for a different owner or growing its own.

**Behaviour is inherited; what this class adds is three things.** JUCE supplies caret, selection, clipboard, IME, Home/End and in-field undo. This class supplies the box model, the colour roles, and the focus handling. The owner reads results through JUCE's own `onReturnKey` / `onEscapeKey` / `onFocusLost`, left untouched on purpose — what committing and cancelling *mean* is the owner's decision, and a field that decided for them would be wrong for the next owner.

**JUCE's text inset is fed margin *and* padding together, which is the subtlest thing in the file.** `juce::TextEditor::setBorder()` insets from the component's **full bounds**, not from a border box — so it is the only inset in play, and handing it padding alone would put the text inside the margin band the parent's layout reserved. `resized()` therefore derives it as `getLocalBounds()` minus `getContentBounds()`, which is margin plus padding by construction. Deriving it from the two boxes rather than from the `EdgeConfig` directly keeps the editor-wide scale rule in [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) instead of reimplementing it here.

**That write has to be guarded, because `setBorder()` calls `resized()`.** Setting the border unconditionally from `resized()` does not terminate. The comparison is what makes it settle: the re-entrant call finds the border already matching and falls through to the base, and the outer call returns rather than running the base twice. `TextEntryComponentTests` covers this by surviving a sweep of sizes at all — a regression here is a stack overflow, not a wrong pixel.

**JUCE's own painting is suppressed rather than configured.** `LookAndFeel_V4` fills and outlines a `TextEditor` over `getWidth() x getHeight()` at a stroke width of its own choosing — both of which belong to the box model. So `paint()` never chains to `juce::TextEditor::paint()`, and both outline colour ids are pointed at a transparent colour so the LookAndFeel's outline pass draws nothing; the background and outline are drawn here on `getBorderBounds()` instead. This is the same defect `fillAll()` had in [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md), arriving through the LookAndFeel rather than through the component's own code. `paintOverChildren()` *is* chained, because that pass also draws JUCE's placeholder text, which is worth keeping.

**Style is applied from `paint()`, not from the constructor**, so a live edit through the future config-editing system is picked up on the next repaint rather than frozen at construction. That is safe only because the setters are no-ops when unchanged: `juce::Component::setColour` only fires `colourChanged()` on a real change. The two calls that *would* repaint — `applyFontToAllText()` and `applyColourToAllText()` — are guarded on the value differing, because either one unguarded would schedule a repaint from inside every repaint.

**Existing text needs a second call to change colour.** JUCE's own documentation notes that `textColourId` governs text added *afterwards*; recolouring what is already in the editor takes `applyColourToAllText()`. `applyFontToAllText()` happens to re-apply the colour as a side effect, which is why the two are an if/else rather than two independent guards — the font path already covers the colour.

**Focus is taken when the field starts *showing*, not when it becomes visible — and the difference is the whole of it.** `juce::Component::grabKeyboardFocus()` lands only on a component that is showing: visible, with every ancestor visible, under a real window. Becoming visible is only half of that, and for the ordinary ownership shape it is the half that happens first: a popup builds its field in its own constructor, `addAndMakeVisible`s it there, and is itself parented afterwards. The grab therefore ran against an orphan every time and JUCE dropped it, saying so only through an assertion that fires under a debugger — the field opened unfocused, and since the owner's dismissal is wired through `onEscapeKey` and `onFocusLost`, a field that never had focus could not lose it either, so Escape and clicking away did nothing until the user had clicked into the field first. **Being parented is the other half of the same event**, so `parentHierarchyChanged()` and `visibilityChanged()` both route to one guarded grab that tests `isShowing()`.

**The grab is once per showing, latched.** `parentHierarchyChanged()` fires on plenty of occasions that are not "the field just appeared" — any ancestor being added or removed, at any later point. Without the latch, a field the user had deliberately clicked away from would snatch focus back on the next unrelated reparenting. The latch is cleared when the field becomes invisible, so hiding and re-showing it focuses it again; nothing else clears it.

**The previously-focused component is captured at the moment focus actually moves**, not at the visibility change — with the grab deferred until the field is parented those are two different moments, and only the later one is about to be true. It is **captured rather than assumed to be the top-level one**, because the field can be opened from anywhere, and held in a `SafePointer` because that component may be gone by the time the field is dismissed. **Returning focus is deliberately not done from the destructor:** reaching for another component while it may be that component's own parent being torn down is the more dangerous of the two behaviours. The cost is stated rather than hidden — an owner that destroys the field without hiding it first leaves focus where it was. `ParameterPopupComponent` is exactly that owner, and JUCE covers it well enough in practice: `removeChildComponent` gives focus away and then hands it to the departing child's former parent, so keys go back to the editor rather than nowhere.

**Scope was settled narrow, and two things were rejected to keep it there.** Building a minimum slice of the planned keyboard-navigation grammar here was rejected: that design is a specific two-rule system (arrows within a level, PageUp/PageDown outward and inward), and an ad-hoc slice risks a shape the real work then has to undo. Having no focus grab at all — routing keys through an editor-level key listener instead — was also rejected: it fights the framework, and it breaks the "whoever has focus handles keys" rule on the very first field.

**Key capture inside a DAW is best-effort and host-dependent.** Some hosts swallow keystrokes for their own shortcuts before the plugin sees them. This is a real, user-visible failure mode rather than a note about the future, and nothing in this component can fix it.

## History & evolution

**Created 2026-08-25**, together with its base and its config. Nothing preceded it: the plugin had no editable text of any kind, and no component that called `setWantsKeyboardFocus`.

**The visible-vs-showing focus bug, 2026-08-25.** The first version grabbed focus from `visibilityChanged()` alone. It shipped through plans B, C and D without being caught by anything: the headless harness never grants focus, so no test could see it, and JUCE's own complaint is an assertion that only breaks under a debugger. The manual verification pass is what found it — every popup opened with its field unfocused, which also disabled both of the popup's dismissal routes. Fixed by adding `parentHierarchyChanged()` and testing `isShowing()`. **The lesson worth keeping is the shape, not the fix:** a JUCE call that quietly does nothing when its precondition is unmet, in a code path no automated test in this project can reach, is only ever going to be found by someone using the plugin.

**Its padding was authored wrong once, within the same session.** The `EdgeConfig` four-value constructor is clockwise from the top, and the first version passed `(1, 3, 1, 2)` under a comment claiming the padding was wider on the left — which is what `(1, 2, 1, 3)` says. Caught by reading the comment against the values rather than by anything automated; the screenshot baseline would have locked in whichever one was written.

## Open questions / friction with Plugin-vision

- **`ParameterPopupComponent` is its only consumer**, and the popup is its only route onto the screen — there is still no keyboard route *to* a field, because the focus-order substrate that would allow tabbing onto one belongs to the keyboard-navigation work.
- **The caret is unverified by any automated test.** It only draws while the field has keyboard focus, which a headless render never grants, and it blinks — so it would be a flickering difference between runs even if focus were available. Its colour role exists and is wired; that it renders is taken on faith until someone looks.
- **`onFocusLost` is left to the owner**, and the one owner that exists commits on it. That choice is now settled across the four surfaces the popup can be raised from, so if it is ever revisited it should be revisited plugin-wide rather than per owner.

## Reference

- `explicit TextEntryComponent(ConfigKeys::TextEntryType key)` — resolves the config by key and holds it **by reference** for this object's lifetime, so a later style edit is tracked rather than snapshotted. Throws if the key was never registered. Sets the field single-line, non-newline-on-return, select-all-on-focus, and focus-wanting. Sets no text; the owner does that.
- `std::optional<int> getFixedWidth() / getFixedHeight() const override` — pure forwarding from the config; `LayoutParticipant` derives `isResizable()` from them so nothing can disagree.
- `std::optional<ConfigKeys::EdgeType> getMarginKey() / getPaddingKey() const override` — forwarded, and the padding is additionally fed to JUCE's own inset in `resized()`.
- `void paint(juce::Graphics&) override` — calls `applyStyle()`, then fills `getBorderBounds()` with the config's background colour. Deliberately does **not** chain to `juce::TextEditor::paint()`.
- `void paintOverChildren(juce::Graphics&) override` — chains for JUCE's placeholder-text pass, then draws the outline on `getBorderBounds()` at the config's width. `drawRect` contains its stroke inside the rectangle, so none of it bleeds into the margin.
- `void resized() override` — derives JUCE's border from `getLocalBounds()` minus `getContentBounds()`, sets it only when it differs (see Design reasoning), then chains.
- `void visibilityChanged() override` — routes to `takeFocusWhenShowing()` on becoming visible; clears the once-per-showing latch and calls `returnFocus()` on becoming invisible.
- `void parentHierarchyChanged() override` — routes to `takeFocusWhenShowing()`, which is what makes a field built before it was parented take focus once it is.
- `void applyStyle()` *(private)* — pushes five colour roles and the resolved font onto `juce::TextEditor`. Called from `paint()`; safe to call every repaint.
- `juce::Colour resolveColour(ConfigKeys::StateColorType) const` *(private)* — one key through `ConfigFactory` to `ColorManager`. Reads `.getBase()` only; these are single-state roles.
- `void takeFocusWhenShowing()` *(private)* — captures the currently-focused component and grabs focus, but only if the field is `isShowing()` and has not already taken focus for this showing. Safe to call from any callback that might be the moment the field started showing.
- `void returnFocus()` *(private)* — hands focus back if the captured component still exists and is not this one, then clears the pointer.
- `const TextEntryConfig& config` *(private)* — resolved style data.
- `juce::Component::SafePointer<juce::Component> previouslyFocused` *(private)* — whatever held focus at the moment this field took it.
- `bool hasTakenFocus` *(private)* — the once-per-showing latch; set when focus is taken, cleared when the field becomes invisible.
- `juce::Colour appliedTextColour` *(private)* — what existing text was last painted with, so the recolour call has something to compare against.

## Source files

**Documents this file:**
- [`src/Graphics/Components/TextEditor/TextEntryComponent.h`](src/Graphics/Components/TextEditor/TextEntryComponent.h)
- [`src/Graphics/Components/TextEditor/TextEntryComponent.cpp`](src/Graphics/Components/TextEditor/TextEntryComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseTextEditorComponent.h`](src/Graphics/Components/BaseTextEditorComponent.h)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Configs/Components/TextEntryConfig.h`](src/Graphics/Configs/Components/TextEntryConfig.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)


## A navigable leaf (2026-10-04)

The field is a navigation leaf that selecting does not focus; Enter starts typing, and a field can be told not to grab focus when shown.

# ButtonTextComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this now derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` all live there, not on this class.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — two shared points that apply directly to this file: why near-identical widgets like this one and `ButtonIconComponent` stay separate files while sharing a base, and why colour is resolved fresh in `paint()` rather than cached on mouse events.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the primary consumer today (close/minimize buttons); notes the plan to migrate those two specific uses to `ButtonIconComponent`.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — the sibling this mirrors field-for-field.
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why `label` is a constructor argument rather than living on `ButtonTextConfig`.

## Role
A clickable text-label button with hover/pressed color states and an opt-in latched state, styled by [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) and given its label as per-instance content.

## Design reasoning

**Kept a separate file from [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), even though the two share a base.** Both derive [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), which owns the mouse handlers, `hovering`/`pressed`, `onClick`, `currentState()` and `resolveColor()` once. What stays per-file is each widget's own `paint()` content — text versus icon — and its config/content fields. So the "what you see is what you edit" principle (see `_module.md`) applies to the drawing code; the interaction plumbing is shared precisely because it was identical.

**The latched state was added to this widget rather than to a `ButtonToggleComponent` beside it** (2026-08-27). The plugin had no on/off control at all -- `grep` found no toggle, selected or latched flag on any button. A sibling class would have duplicated this file's `paint()` and its hit-testing to carry one boolean, and [`docs/lessons.md`](docs/lessons.md) already records what that duplication costs in the `BaseInteractiveComponent`/`BaseInteractiveSliderComponent` split -- which exists only because JUCE forced it, not because anyone wanted two.

**~~Nothing had to opt in, and that is why no existing button changed.~~ WRONG, and corrected 2026-09-05.** The reasoning was: [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) resolves a state absent from its map to `base`, with no fallback chain, so a config that never declared a `Select` colour paints identically latched or not, leaving the feature **inert** on every button not using it.

The mechanism is real. The premise was not: **all four button colour configs declare `Select`** -- `TabButton_*`, `HeaderButton_*`, `OutputToggleButton_*` and `MusicalScaleToggleButton_*`. So the four navigation tabs and the header's close/minimize buttons all silently became toggles, and latched **visibly**: a tab stayed highlighted after a second click that had not changed tabs. The developer reported it as *"the navigation buttons in the top left of the screen, which should not work as toggle buttons but as normal ones."*

**The evidence offered was the wrong instrument, and that is the transferable part.** "The full screenshot suite passed unchanged" could not have caught this: screenshot baselines capture **idle** state, and a latch only appears *after a click*. A suite that cannot reach the state a change introduces is not evidence about that change. The unit suite could not catch it either -- it asserted the fallback against a **simulated** config, forcing two colours equal to fake a config without `Select`, rather than reading the real registrations. Its own probe button was built on `ConfigKeys::TabButton`, the one config that must not latch.

**Latching is now opt-in via `ButtonTextConfig::isLatching()`, defaulting to `false`**, so a button cannot acquire the behaviour by omission again. Two kinds opt in: `OutputToggleButton` and `MusicalScaleToggleButton`. The gate is on the **click only** -- `setToggleState()` still works on a momentary button, because an owner calling deliberately was never the defect.

**The latch lives on this class; `currentState()` became virtual to let it reach the paint.** Three shapes were considered. *Chosen:* the flag and the public API stay here, and this class overrides the base's protected `currentState()` to return `Select` at rest when latched -- the base keeps owning `resolveColor()` and the colour lookup, and no other interactive descendant grows a latch it never uses. *Rejected:* **putting the latch in the base**, one implementation with no virtual and available to the whole family (a selected menu item may well want it eventually) -- but four classes would gain public API none of them uses today, and the base's own contract frames itself as owning hover and press. *Also rejected:* **resolving the colour locally in `paint()`**, the smallest diff and touching no shared class -- but it puts a second colour-resolution path in the codebase, which is exactly the duplication `resolveColor()` was extracted to remove.

An overrider is required to consult the base **first** and only substitute for the `std::nullopt` it returns, so hover and press keep meaning the same thing on every component in the family. **This class is now the one documented exception to that rule** -- see the hover-dim entry below -- and the base's own `currentState()` names it, so the contract does not silently become a lie.

**A click flips the latch through a new `clicked()` hook on the base, not through `onClick`.** `onClick` belongs to the *owner*; a button consuming it for its own bookkeeping would mean the owner could not have one. `clicked()` is a protected virtual called from `mouseUp` **before** `onClick`, so an owner's handler already reads the state the click produced rather than the one it is leaving. *Rejected:* **making the owner flip it** in the `onClick` lambda it already assigns -- no new hook anywhere, but every toggle call site repeats the same three lines and a site that forgets ships a button that visibly does nothing, with nothing to catch it. *Also rejected:* **a `setClickTogglesState(bool)` opt-in** the way `juce::Button` does it, so a button driven entirely from outside never fights its own click handler -- deferred as one more piece of API to explain, and reachable later without changing what exists. **That deferral was the mistake** (2026-09-05): without an opt-in, four momentary buttons became toggles. The opt-in now exists as a **config field rather than a setter**, because latching is a property of the button *kind* -- every `TabButton` is momentary, every `OutputToggleButton` latches -- and the config is what already distinguishes kinds. A per-instance setter would have let two buttons of one kind disagree for no reason.

**~~Hover beats the latch; a press beats both.~~ Superseded 2026-09-03 -- see below.** The original ruling: with only `base`, `Hover` and `Select` to work with, and `Select` already meaning "pressed", a latched *and* hovered button had to pick one, and hover won so that hover feedback stayed uniform across every button in the plugin -- at the cost that a latched button stopped looking latched for as long as the pointer was on it. *Rejected then:* **latched beating hover**, which keeps the state indication visible but makes a latched button look inert to the mouse. *Also rejected:* **a fourth `Latched` role on `StateColorConfig::State`**, which removes the conflict rather than ranking it and would let a latch show hover on top -- but it touches a shared enum every colour role in the plugin is defined against, and every skin would want a value for it.

**The accepted cost turned out not to be acceptable, and this component now dims instead of swapping (2026-09-03).** The developer hit it in the first manual testing round: *"having both a hover state and on off toggle state on mute and inverse buttons is confusing, specifically when hovering over an active button it looks very strange, would be better to remove hover color completely and instead hard code a slight diming of the button on hover based on the current state."* The ranking was never the real problem -- ranking two colours means one of them is always missing, and the state indication is the one that matters. A dim is not a third colour competing for the same slot; it is a modifier over whichever colour the state resolved, so both read at once.

So `currentState()` **never returns `Hover`** here, and `hoverAdjusted()` darkens whatever `resolveColor()` produced by `Constants::buttonHoverDim`, applied to background, outline and text alike so the button darkens as one object. The skin's `Hover` entries for `TabButton_*`, `OutputToggleButton_*` and `HeaderButton_*` are now dead data; they are left in place rather than stripped, since removing them is a skin change with no visual effect and the contract note is what stops a future one being written.

**Scoped to this component alone, on the developer's explicit answer.** *Rejected:* **doing it in [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) for the whole family** -- knobs, sliders, menu rows and icon buttons keep the skin's `Hover` colours. *Also rejected:* **making the dim a config field.** Two hover conventions coexisting in the plugin is the accepted consequence, and it is defensible rather than merely tolerated: this is the only component in the family carrying a latch a hover colour can contradict. **Do not widen it without asking.**

**The dim's direction and size are the one part judged by eye.** 0.12 was picked against the default skin rather than by feel alone -- `juce::Colour::darker` scales each channel by `1/(1+amount)`, which moves the resting background `262C32` by about 5 per channel (comparable to the `Background_3` step the skin's own `Hover` used) and the latched `Selected` blue `3EA8D8` by up to 24. `brighter()` would have kept the plugin-wide "lighten on hover" direction, but the developer asked for a dim in those words, so a dim is what this is.

**`setToggleState()` on a value it already holds does nothing -- no repaint, no callback.** That is what lets something polling an external value push it in unconditionally without generating a change event, which is exactly what the domain-state watcher does in the chapter after this one. Without it, a refresh would feed the button's own writes straight back to it.

**`sendNotificationAsync` is not honoured as asynchronous**, and the header says so rather than pretending. There is no message-queue hop here, and adding one would mean a `SafePointer` for a callback that has no asynchronous caller today. The parameter is a `juce::NotificationType` anyway because that is the idiom every JUCE caller already knows.

**Label is `std::string`, not `juce::String`.** A text-label button's content is ordinary narrow text, so `std::string` is sufficient — unlike `ButtonIconComponent`'s `juce::String`, which specifically needs to hold single Private-Use-Area codepoints from [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)'s icon typeface that don't fit `std::string`/`char`.

## History & evolution

**It honoured a margin from the day it was written, three months before one could be authored (2026-09-05).** `paint()` has always drawn onto `getBorderBounds()` rather than `getLocalBounds()`, and deliberately never used `fillAll()` — its own comment said so, and said why: `fillAll()` floods the margin band and is the one call that silently defeats the box model. When `ButtonTextConfig` finally gained a `marginKey`, the component needed a one-line `getMarginKey()` override and **no change to `paint()` at all**.

That is the payoff of writing a component against the box model before anything uses it, and it is worth contrasting with the failure mode on the other side: the config could not carry the value, so `OutputToggleButton_Margin` sat registered and unread. Being ready for a field is not the same as the field existing.

**A consequence the first author of a margin needs to know:** the band is *inside* the button's bounds, so it stays clickable while painting nothing. That is the library-wide model rather than anything specific here — `layoutRow()` hands a child bounds that include its margin, and `PresetBrowserComponent` explicitly adds `getTotalMarginWidth()` when allocating one.


**The latched state arrived 2026-08-27**, as the second chapter of the per-oscillator output module, which needed on/off controls for mute and polarity and found the plugin had none. See Design reasoning for the three shapes considered and why this one won. Two things landed on [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) in the same change -- a `clicked()` hook and a virtual `currentState()` -- and they are the first protected extension points that class has ever had.

**One of the oldest widgets in the project** — its header still carries a `Created: 26 Oct 2025` stamp, the day the old `projektor-music/Addictive` repo began, and `Button` was one of only a handful of `Graphics/` classes that ever had a real consumer in that repo (the shape-primitive taxonomy around it was never built — see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and `_module.md`). It was later renamed from the plain `Button` to `ButtonTextComponent` when the single-functionality granularity principle split buttons by role (`Button` → `ButtonText`/`ButtonIcon`).

**Its mouse/color bookkeeping was cached, then fixed, then lifted to a base (2026-07-04 → 2026-07-05).** It originally cached resolved colors on mouse events (`current*` members), which a live skin edit would render stale; the fix (`9e5666e`, 2026-07-04) replaced the cache with `pressed`/`hovering` flags + a `resolveColor()` helper called fresh from `paint()`, matching [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)'s existing pattern. The 2026-07-05 consolidation then moved that now-common bookkeeping up into `BaseInteractiveComponent`, so this class shed the flags, handlers, and helper entirely — they were confirmed byte-for-byte identical across the four interactive widgets before being lifted. See [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) for the full arc.

## Open questions / friction with Plugin-vision

- ~~**A latched button gives no hover indication of its own.**~~ **Resolved 2026-09-03** by the hover dim -- and resolved the other way round from how this entry framed it. The problem was never that the latched button lacked hover feedback; it was that hover feedback erased the latch. See Design reasoning.
- **The dim is applied per colour role, not to a rendered image.** Three separate `darker()` calls, one per role, so a role whose `Select` resolves to the same colour as its `base` dims identically in both states -- which is correct, but means the dim cannot express "dim the background more than the text" if that is ever wanted.
- ~~**Every click latches, with no way to turn that off.**~~ **Resolved 2026-09-05**, after it stopped being a latent inconvenience and became a live bug -- the navigation tabs and header buttons were latching. `ButtonTextConfig::isLatching()` is the opt-in, defaulting to `false`. See Design reasoning.
- **The hardcoded-font-height gap described in `_module.md` is closed here (2026-07-26).** `paint()` now reads `config.getTextHeight()`, which is exactly the "font height should become a config field like `outlineWidth`/`outlineRounding`" fix this doc previously called for.

## Reference

`ButtonTextComponent`'s own members (interaction/color members are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — and documented there, not restated here):

- `ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)` — resolves `ButtonTextConfig`; `label` is per-instance content; sets pointing-hand cursor and click interception.
- `std::function<void(bool)> onToggle` -- fired whenever the latched state changes, with the new value. A click and a notifying `setToggleState()` are indistinguishable to a listener, on purpose: the callback reports what the button now is, not what caused it.
- `void setToggleState(bool shouldBeOn, juce::NotificationType)` -- sets the latch and repaints, **only if it changed**. `dontSendNotification` sets it silently; anything else invokes `onToggle` synchronously.
- `[[nodiscard]] bool getToggleState() const noexcept` -- the current latch. False for a button never set.
- `void clicked() override` *(protected)* -- flips the latch and notifies, **only if the config declares this button kind latching**. On a momentary button it does nothing and the owner's `onClick` is what runs.
- `std::optional<StateColorConfig::State> currentState() const override` *(protected)* -- `Select` while pressed or latched, rest otherwise. **Never `Hover`**, and deliberately does not delegate to the base: what it needs is the base's answer minus its hover branch, which there is no way to ask for.
- `juce::Colour hoverAdjusted(ConfigKeys::StateColorType) const` *(private)* -- `resolveColor()`'s answer, darkened by `Constants::buttonHoverDim` while hovered. The three `paint()` colour lookups go through this, so the whole button darkens as one object.
- `bool toggledOn` *(private)* -- the latch. Deliberately not on the config, which is shared by every button of a kind.
- `void paint(juce::Graphics&) override` — draws background/outline/label via `hoverAdjusted()` (fresh every call, no caching) at `config.getTextHeight()`.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent; the button has no internal layout of its own.
- `const ButtonTextConfig& config` *(private)* — resolved style data.
- `std::string label` *(private)* — the button text, per-instance content.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)

## setLabel() (2026-09-30)

A label became replaceable so a toggle whose text is state can say what it is showing; a content label is still passed once at construction.

## Keyboard navigation (2026-10-04)

- A button is a leaf that Enter or Space presses and that is never stepped into, as the developer chose.
- A screen reader sees a button, or a checkable toggle when the config latches; a text button's label is also its title.

Since 2026-10-18 a modulated latching button's outline is white while the modulation turns it on and accent at 50 % while it is off (2026-10-17 question round).

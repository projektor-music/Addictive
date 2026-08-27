# ButtonTextComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this now derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` all live there, not on this class.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — two shared points that apply directly to this file: why near-identical widgets like this one and `ButtonIconComponent` stay separate files while sharing a base, and why colour is resolved fresh in `paint()` rather than cached on mouse events.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the primary consumer today (close/minimize buttons); notes the plan to migrate those two specific uses to `ButtonIconComponent`.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — the sibling this mirrors field-for-field.
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why `label` is a constructor argument rather than living on `ButtonTextConfig`.

## Role
A clickable text-label button with hover/pressed color states and an optional latched state, styled by [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) and given its label as per-instance content.

## Design reasoning

**Kept a separate file from [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), even though the two share a base.** Both derive [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), which owns the mouse handlers, `hovering`/`pressed`, `onClick`, `currentState()` and `resolveColor()` once. What stays per-file is each widget's own `paint()` content — text versus icon — and its config/content fields. So the "what you see is what you edit" principle (see `_module.md`) applies to the drawing code; the interaction plumbing is shared precisely because it was identical.

**The latched state was added to this widget rather than to a `ButtonToggleComponent` beside it** (2026-08-27). The plugin had no on/off control at all -- `grep` found no toggle, selected or latched flag on any button. A sibling class would have duplicated this file's `paint()` and its hit-testing to carry one boolean, and [`docs/lessons.md`](docs/lessons.md) already records what that duplication costs in the `BaseInteractiveComponent`/`BaseInteractiveSliderComponent` split -- which exists only because JUCE forced it, not because anyone wanted two.

**Nothing had to opt in, and that is why no existing button changed.** [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) resolves a state absent from its map to `base`, with no fallback chain, so a config that never declared a `Select` colour paints identically latched or not. The feature is therefore **inert** on every button that does not use it rather than opted out of -- the full screenshot suite passed unchanged on the commit that added it, which is the evidence rather than the claim.

**The latch lives on this class; `currentState()` became virtual to let it reach the paint.** Three shapes were considered. *Chosen:* the flag and the public API stay here, and this class overrides the base's protected `currentState()` to return `Select` at rest when latched -- the base keeps owning `resolveColor()` and the colour lookup, and no other interactive descendant grows a latch it never uses. *Rejected:* **putting the latch in the base**, one implementation with no virtual and available to the whole family (a selected menu item may well want it eventually) -- but four classes would gain public API none of them uses today, and the base's own contract frames itself as owning hover and press. *Also rejected:* **resolving the colour locally in `paint()`**, the smallest diff and touching no shared class -- but it puts a second colour-resolution path in the codebase, which is exactly the duplication `resolveColor()` was extracted to remove.

An overrider is required to consult the base **first** and only substitute for the `std::nullopt` it returns, so hover and press keep meaning the same thing on every component in the family.

**A click flips the latch through a new `clicked()` hook on the base, not through `onClick`.** `onClick` belongs to the *owner*; a button consuming it for its own bookkeeping would mean the owner could not have one. `clicked()` is a protected virtual called from `mouseUp` **before** `onClick`, so an owner's handler already reads the state the click produced rather than the one it is leaving. *Rejected:* **making the owner flip it** in the `onClick` lambda it already assigns -- no new hook anywhere, but every toggle call site repeats the same three lines and a site that forgets ships a button that visibly does nothing, with nothing to catch it. *Also rejected:* **a `setClickTogglesState(bool)` opt-in** the way `juce::Button` does it, so a button driven entirely from outside never fights its own click handler -- deferred as one more piece of API to explain, and reachable later without changing what exists.

**Hover beats the latch; a press beats both.** With only `base`, `Hover` and `Select` to work with, and `Select` already meaning "pressed", a latched *and* hovered button has to pick one. Hover wins, so hover feedback stays uniform across every button in the plugin -- at the cost that a latched button stops looking latched for as long as the pointer is on it. *Rejected:* **latched beating hover**, which keeps the state indication visible but makes a latched button look inert to the mouse. *Also rejected:* **a fourth `Latched` role on `StateColorConfig::State`**, which removes the conflict rather than ranking it and would let a latch show hover on top -- but it touches a shared enum every colour role in the plugin is defined against, and every skin would want a value for it.

**`setToggleState()` on a value it already holds does nothing -- no repaint, no callback.** That is what lets something polling an external value push it in unconditionally without generating a change event, which is exactly what the domain-state watcher does in the chapter after this one. Without it, a refresh would feed the button's own writes straight back to it.

**`sendNotificationAsync` is not honoured as asynchronous**, and the header says so rather than pretending. There is no message-queue hop here, and adding one would mean a `SafePointer` for a callback that has no asynchronous caller today. The parameter is a `juce::NotificationType` anyway because that is the idiom every JUCE caller already knows.

**Label is `std::string`, not `juce::String`.** A text-label button's content is ordinary narrow text, so `std::string` is sufficient — unlike `ButtonIconComponent`'s `juce::String`, which specifically needs to hold single Private-Use-Area codepoints from [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)'s icon typeface that don't fit `std::string`/`char`.

## History & evolution

**The latched state arrived 2026-08-27**, as the second chapter of the per-oscillator output module, which needed on/off controls for mute and polarity and found the plugin had none. See Design reasoning for the three shapes considered and why this one won. Two things landed on [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) in the same change -- a `clicked()` hook and a virtual `currentState()` -- and they are the first protected extension points that class has ever had.

**One of the oldest widgets in the project** — its header still carries a `Created: 26 Oct 2025` stamp, the day the old `projektor-music/Addictive` repo began, and `Button` was one of only a handful of `Graphics/` classes that ever had a real consumer in that repo (the shape-primitive taxonomy around it was never built — see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and `_module.md`). It was later renamed from the plain `Button` to `ButtonTextComponent` when the single-functionality granularity principle split buttons by role (`Button` → `ButtonText`/`ButtonIcon`).

**Its mouse/color bookkeeping was cached, then fixed, then lifted to a base (2026-07-04 → 2026-07-05).** It originally cached resolved colors on mouse events (`current*` members), which a live skin edit would render stale; the fix (`9e5666e`, 2026-07-04) replaced the cache with `pressed`/`hovering` flags + a `resolveColor()` helper called fresh from `paint()`, matching [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)'s existing pattern. The 2026-07-05 consolidation then moved that now-common bookkeeping up into `BaseInteractiveComponent`, so this class shed the flags, handlers, and helper entirely — they were confirmed byte-for-byte identical across the four interactive widgets before being lifted. See [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) for the full arc.

## Open questions / friction with Plugin-vision

- **A latched button gives no hover indication of its own.** Hover wins the state ordering, so pointing at a muted oscillator's mute button makes it look unmuted until the pointer leaves. Accepted for uniformity; the fourth colour role that would resolve it is a shared-enum change nobody has needed yet.
- **Every click latches, with no way to turn that off.** A consumer that wants a latched button driven purely from outside -- the domain-state binding in the next chapter is the first candidate -- would have to fight its own click handler. `setClickTogglesState()` is the known answer and was deferred rather than rejected.
- **The hardcoded-font-height gap described in `_module.md` is closed here (2026-07-26).** `paint()` now reads `config.getTextHeight()`, which is exactly the "font height should become a config field like `outlineWidth`/`outlineRounding`" fix this doc previously called for.

## Reference

`ButtonTextComponent`'s own members (interaction/color members are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — and documented there, not restated here):

- `ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)` — resolves `ButtonTextConfig`; `label` is per-instance content; sets pointing-hand cursor and click interception.
- `std::function<void(bool)> onToggle` -- fired whenever the latched state changes, with the new value. A click and a notifying `setToggleState()` are indistinguishable to a listener, on purpose: the callback reports what the button now is, not what caused it.
- `void setToggleState(bool shouldBeOn, juce::NotificationType)` -- sets the latch and repaints, **only if it changed**. `dontSendNotification` sets it silently; anything else invokes `onToggle` synchronously.
- `[[nodiscard]] bool getToggleState() const noexcept` -- the current latch. False for a button never set.
- `void clicked() override` *(protected)* -- flips the latch and notifies. Every click latches; there is no opt-in.
- `std::optional<StateColorConfig::State> currentState() const override` *(protected)* -- the base's answer, or `Select` at rest when latched. Consults the base first, so pressed and hover both still win.
- `bool toggledOn` *(private)* -- the latch. Deliberately not on the config, which is shared by every button of a kind.
- `void paint(juce::Graphics&) override` — draws background/outline/label via the inherited `resolveColor()` (fresh every call, no caching) at `config.getTextHeight()`.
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
- [`src/Tests/UnitTests/ButtonTextToggleTests.cpp`](src/Tests/UnitTests/ButtonTextToggleTests.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)

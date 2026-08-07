# EdgeConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the config subsystem this belongs to, and why `Shared/` exists as a folder separate from `Components/` and `Units/`.
- [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) — the other `Shared/` config, and the shape this one was modelled on and then deliberately diverged from (no fallback logic here).
- [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) — the `<Owner>_<Role>` key-naming rules that `ConfigKeys::EdgeType` follows.
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — where the reader lives: the inset helper that applies these values against a component's current bounds, and `layoutRow()`, which becomes one of its callers rather than its owner.
- [`docs/conventions.md`](docs/conventions.md) — "Component and config architecture", including the box-model band order and the two-value ordering deviation recorded below.

## Role
Four per-edge integers — top, right, bottom, left — for anything a box measures separately on each of its sides; today margin and padding, keyed by `ConfigKeys::EdgeType` the same way colour roles are keyed by `StateColorType`.

## Design reasoning

**The class is named for its shape, not its first use.** `SpacingConfig`, `InsetConfig` and `PaddingConfig` were all considered and rejected: a per-edge `borderWidth` wants exactly this same four-int shape, and any spacing-flavoured name becomes a lie the moment that lands. Naming it after the *geometry* (four edges) rather than the *meaning* (spacing) is what keeps the type reusable — the meaning is the owning field's job to declare, which is why the component configs carry `marginKey`/`paddingKey` rather than the class carrying the word.

**Shorthand arities are constructor overloads, not stored members.** There is no stored `all`, `horizontal` or `vertical`; the constructors expand into four ints once and every getter is a plain read. This is the deliberate difference from [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md), whose base-plus-optional-map storage exists to preserve *fallback semantics* between colour states. There is no equivalent semantic here — an edge with no authored value is simply zero, not "inherits from somewhere else" — so four resolved ints is both simpler and lossless. A base-plus-override-map shape was explicitly considered and lost on exactly that point.

**The two-value form is horizontal-then-vertical, diverging from CSS.** CSS's two-value shorthand is vertical-then-horizontal; this class inverts it. JUCE's own width-then-height convention won: `juce::Rectangle(x, y, w, h)`, and this codebase's own `fixedWidth`/`fixedHeight` pairing, both read horizontal first, and internal consistency beat external familiarity. It is called out in the constructor's own doc comment as well as here specifically because it is the kind of thing a CSS reflex gets wrong silently — no compiler error and no test failure catches a transposed pair, only a screenshot diff nobody is expecting.

**The four-value form does *not* diverge** — it stays clockwise from the top, matching CSS. Only the pair had a competing internal convention to answer to.

**Values are unscaled pixels; scaling is the reader's job.** The class stores what was authored and applies nothing. The editor-wide downscale step is applied by the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) helper that resolves these against live bounds, for the same reason `layoutRow()` owns the single transform application point: two levels each applying their own step would multiply. Edges do scale with the global step — a raw pixel inset would not survive a resize, and the interface *near* those edges is exactly what would look wrong if it didn't.

## History & evolution

**Designed in a grilling session on 2026-07-26; no predecessor implementation.** The section that produced it began life on 2026-07-17 as "standardize a margin/padding field the way `fixedWidth`/`fixedHeight` standardized per-axis sizing," justified by three hardcoded-spacing sites. Two of those closed on their own before implementation started: `HarmonicEditor.cpp`'s `.reduced(1)` turned out to duplicate a `PanelConfig::outlineWidth` field that already existed (a "read the field you have" fix, not a padding motivator), and `PresetBrowserConfig::gap` was already a config field.

**The framing was replaced because the problem was the reader, not the field.** The exploration that reframed it found that `BaseComponent::layoutRow()` has exactly one production caller (`OvertoneComponent.cpp`) — the other fourteen `resized()` implementations set bounds by hand — and that `fixedWidth`/`fixedHeight`, the universal-field precedent the original framing wanted to copy, is itself largely unread: it sits on all fifteen configs but is genuinely consumed only for `OvertoneComponent`'s four children, with [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) saying so outright in its own comments. Adding a universal `padding` field would therefore have reproduced that exactly — a field on fifteen configs with one real reader. The work wanted was a **layout-mechanism adoption**, of which the field is the cheap half.

**Rejected: a preset spacing palette.** `ConfigKeys::SpacingType` with shared, abstract named roles (`WidgetGap`, `PanelInset`) was put to the developer and rejected outright: keys in this codebase are named after their **owner**, not after an abstract role — the same convention `StateColorType` already follows with `HeaderButton_Background`. Edge keys are therefore `<Owner>_<Role>` (`PresetBrowserButtonIcon_Margin`, `TuningTextLabelDraggable_Padding`), and `ConfigKeys.h`'s rules 7–9 for when two owners may share one key apply unchanged.

**Corrected mid-session: margin and padding were initially described transposed.** The developer's first description put padding outside the border and margin inside, and corrected it during the session — the stated goal was always to follow the standard, so the inversion was a misremembering rather than a deliberate divergence. Recorded here so a future session does not "restore" the original order: **margin is outside the border, padding is inside**, matching CSS and matching `juce::FlexItem::withMargin()`, which insets an item from its siblings. This mattered enough to correct because the vocabulary goes onto every config, and a convention that fights universal muscle memory gets misapplied silently.

**First conversion, 2026-07-30: `PresetBrowserComponent`.** Both of its child configs gained a `marginKey`, the two components forward it and paint inside `getBorderBounds()`, and `PresetBrowserConfig::gap` was deleted once nothing read it. The payoff is that the browser's `resized()` now contains **no spacing arithmetic at all** — three slots laid end to end, with the gaps falling out of adjacent margins meeting, replacing a `removeFromLeft(gap)`/`removeFromRight(gap)` chain. That was the developer's stated acceptance test for the whole design ("go with the full version if and only if it means we can simplify some of the other spacing concepts"), so it is the point at which the design paid for itself.

Two things the conversion surfaced that were not in the design. **`fillAll()` is incompatible with a margin** — it floods the whole component including the margin band, silently defeating the model; both converted components now use `g.fillRect(getBorderBounds())`, and it is written into `docs/conventions.md` because nothing detects it. And **a parent needs the margin's size, not just the inset box**: since a margin sits inside the child's own bounds, a parent handing out a slot of exactly the intended render size would shrink the child rather than space it, so `BaseComponent` gained `getTotalMarginWidth()`/`getTotalMarginHeight()` for slot sizing.

**Rejected: converting all fourteen `resized()` implementations in one pass.** Honest scope for that was a fourteen-file diff with a screenshot re-approve each — too large to review, and against the plan's own preference for smaller commits. Also rejected was the opposite extreme: a vocabulary convention with targeted per-component fields and no `layoutRow()` adoption, which failed the developer's own acceptance test ("go with the full version if and only if it means we can simplify some of the other spacing concepts") because nothing would actually get simplified — the numbers would get tidier names and stay per-file. The chosen path is staged: settle the type and the generic reader, convert `PresetBrowserComponent` as proof, then `TuningComponent`, then the rest.

**Settled 2026-07-30: margins add, they never collapse.** Held provisional through the design session because the developer suspected they were not reading its consequence correctly. They were right to flag it, but the consequence turned out much smaller than the session feared — and the reason is that the session's own arithmetic was based on a wrong number.

The design notes assumed `PresetBrowserComponent`'s gap was **3px** and predicted an awkward conversion: an odd gap cannot be split symmetrically across two adjacent children in integer pixels. The authored value turned out to be **2px**, checked against `ConfigFactory` before converting, so the odd-number problem did not arise. Recorded in `docs/conventions.md`; the rejected alternative (CSS-style collapsing, which reads more naturally but needs a max-of-adjacent-margins rule in every layout path) is recorded there too.

**The conversion then found something the design had missed entirely: a path-stroked outline eats into the margin.** JUCE strokes a path centred on it, so half of `drawRoundedRectangle`'s width bleeds back outward from the border box into the margin band on each side. The visible gap is `(2 × authored edge) − outlineWidth`, not `2 × authored edge`. At the browser's `2.0f` outline an authored `1` renders the buttons **touching**, `2` reproduces the original 2px gap, and `3` gives 4px.

This was not caught by reasoning — it was caught by measuring pixel runs in the rendered screenshots, after an initial round of analysis reached the confident but wrong conclusion that `1` reproduced the original spacing exactly. The lesson is recorded in `docs/lessons.md`: the nominal inset and the visible inset are different numbers, and only the second is what anyone is actually authoring against.

**Corrected 2026-08-07: the bleed is per drawing call, not a property of JUCE.** The 2026-07-30 finding above was measured on `drawRoundedRectangle` alone, then written up as though every outline behaved that way — `drawRect` was named alongside it in `conventions.md` and `lessons.md` without being checked. It is false for `drawRect`, which **contains its stroke inside the rectangle**: `LowLevelGraphicsContext::drawRect`'s default builds four edge bands with `removeFromTop/Bottom/Left/Right` entirely within the rect, and the Direct2D override carries a source comment saying it reduces by half the stroke width specifically to match that. So:

| Call | Visible gap between two siblings |
|---|---|
| `drawRoundedRectangle` (path-stroked) | `(2 × edge) − outlineWidth` |
| `drawRect`, or no outline at all | `2 × edge` |

Caught while authoring the tuning unit's values, whose children use `drawRect` and would have been mis-derived by a full outline width. **Check the call before deriving a value.**

**Final value: `EdgeConfig(3, 0)`, chosen by the developer over the original 2px look.** Visible result is a 4px gap between every button and the dropdown, with a 2px inset at the row's outer ends — deliberately roomier than what the browser had before, not a reproduction of it.

**Also settled: the outer inset is unavoidable, and that is fine.** All three icon buttons share one `PresetBrowserButtonIcon` config, so any margin applies to the outermost ones too. Keeping the browser's outer edges perfectly flush would have needed the shared key split into three (`...Back_Margin`, `...Forward_Margin`, `...Menu_Margin`, the last empty) — three keys where one does, with the asymmetry being per-child special-casing again. The developer's stated motivation for the conversion already included simplifying how the browser positions itself *within the header*, so a small outer inset is a wanted outcome rather than a cost.

## Open questions / friction with Plugin-vision

**✅ RESOLVED 2026-08-07 — "make an authored value mean the real per-side inset" was a no-op.** The developer asked on 2026-07-30, in these words:

> *"the next step should be converting the margin & padding system to make it so that if 2 or 1 parameters are provided, those also map equally to the side, so whatever the parameter is, say 3 pixels gets taken of each side exactly."*

This doc previously assumed the *first* of two readings — that the authored number should be the effective **visible** inset, with the system adding `outlineWidth / 2` so the two numbers in the bleed formula collapse into one. **That assumption was wrong.** Asked directly, the developer meant the second reading: only that the 1- and 2-argument shorthands expand equally per side, which `EdgeConfig`'s constructors already do and `BaseComponentInsetTests` already covers. A third option was offered and also rejected — that the authored number should be the finished gap between two siblings, which would have reopened "margins add, never collapse".

**Why auto-compensation lost, now recorded rather than pending:** it would make the stored value and the applied value differ, so a number read off `ConfigFactory` could no longer be trusted; and `EdgeConfig` — deliberately a dumb four-int container — would have needed a route to the owning config's `outlineWidth`. Keeping the stroke out of the model is what preserves both properties, and it is what makes the type still reusable for a future per-edge `borderWidth`. **The bleed is compensated for at authoring time, by the person picking the number.** The sub-question about components with no outline dissolved with it: nominal and visible agree there, and nothing special-cases it.

**`HeaderConfig` is deferred from conversion.** The developer does not recall what its spacing-shaped values were originally for and does not believe they are replaceable by this system. Do not convert it without asking.

## Reference

Every member of `EdgeConfig`, one line each:

- `EdgeConfig()` — all four edges zero; the "no inset" value, which is also what a `std::nullopt` key on an owning config means.
- `explicit EdgeConfig(int all)` — the same inset on all four edges. `explicit` so a bare `int` never silently becomes an `EdgeConfig`.
- `EdgeConfig(int horizontal, int vertical)` — horizontal (left/right) first, then vertical (top/bottom). The deliberate CSS divergence described above.
- `EdgeConfig(int top, int right, int bottom, int left)` — clockwise from the top, matching CSS.
- `getTop() const` / `getRight() const` / `getBottom() const` / `getLeft() const` — plain reads; no resolution, no fallback, always a real value.
- `top` / `right` / `bottom` / `left` *(private)* — the four stored ints, each defaulting to 0. Unscaled pixels.
- No `resizable` field and no colour fields — like `StateColorConfig`, this is a value lookup rather than a rendered element with its own bounds.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Shared/EdgeConfig.h`](src/Graphics/Configs/Shared/EdgeConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)

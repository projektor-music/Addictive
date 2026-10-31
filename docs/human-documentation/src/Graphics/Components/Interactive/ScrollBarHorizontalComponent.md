# ScrollBarHorizontalComponent

## Related docs
- Its own style config: [`docs/human-documentation/src/Graphics/Configs/Components/ScrollBarHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ScrollBarHorizontalConfig.md).
- Its first and only owner, and the graph it scrolls: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md), [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- The box model it draws inside: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **visible span**, **fit action**.

## Role
A horizontal scrollbar over a **virtual** range — one whose content is drawn rather than existing as a real child component.

## Design reasoning

**`juce::Viewport`'s own scrollbars cannot serve this, and that is why the widget exists at all.** A Viewport scrollbar moves a real child component inside a clipping window. A zoomable graph has no such child: its "content" is a span of milliseconds that exists only as numbers until something paints it. There is nothing to move. So this takes the three quantities directly — where the window starts, how wide it is, how much there is in total — and reports back a new start. Everything else in the codebase that scrolls (the harmonic editor, the menu list) has a real child and correctly uses `juce::Viewport` instead; this is not a replacement for those.

**It owns no state about what it scrolls, and that is load-bearing.** `setView()` is told the numbers and paints them; a drag reports a new start through `onViewStartChanged` and changes nothing locally that the owner will not immediately confirm. The owner stays the single source of truth. The rejected alternative — the bar caching its own copy of the range and the owner pushing updates into it — is the standard way these two drift apart, because there is then no single place that is right when they disagree.

**Two one-directional wires, not a binding.** `setView()` deliberately does **not** fire `onViewStartChanged`, and the graph's `setViewStart()` deliberately does not fire its `onViewChanged`. Each call is "someone telling the other what is true", and a callback on either would loop straight back into whoever just called it. Making both silent is simpler than any re-entrancy guard, and it is checkable by reading two functions.

**Drawn thinner than it is tall, deliberately.** The component occupies whatever height its owner gives it and treats *all* of it as a hit target, while drawing only `barThickness` pixels at the top. A bar wide enough to be pleasant to look at under a graph and one wide enough to be pleasant to grab are different sizes — the same split [`AhdsrGraphConfig::grabRadius`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md) already makes for the envelope graph's handles, for the same stated reason: a control only grabbable where it is visible is hard to hit.

**Top-aligned within its band rather than centred.** The bar belongs to whatever sits directly above it — the graph, in its first use — so it hugs that, and every pixel below it is invisible grab area with nothing drawn in it to be confused with. Centring would have left a gap between the graph's frame and the bar that reads as a mistake.

**The thumb's position is measured against its own travel, not the track's width.** A thumb's left edge can only reach `track width − thumb width`, so scaling its position by the track's full width overshoots the right edge by exactly one thumb width. This is *the* classic error in a hand-rolled scrollbar: it looks almost right at small thumb widths, and a screenshot baseline of a partly-scrolled bar does not necessarily show it. `thumbFor()` was made static and pure specifically so a test could scroll fully to the end and assert the right edges coincide — the same reason [`AhdsrGraphComponent`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md)'s layout functions are static.

**The minimum thumb width is a reachability floor, not a cosmetic one.** Zoom far enough in and the thumb's proportional width falls below a pixel, so the control disappears at exactly the moment it becomes most useful. The floor is itself clamped to the track's width, or a very narrow bar would hang the thumb off the end of its own groove.

**Pressing the track jumps and then grabs, in one gesture.** A press off the thumb centres the window on the pointer and immediately enters the drag, so click-and-drag from anywhere behaves as one motion rather than requiring a second press. The alternative — page-stepping by one window per click, as a desktop scrollbar does — was not built: this bar's owner already has a wheel gesture for stepping, and a 4 px bar is not where anyone will look for paging.

**Colour is the only feedback it can give.** At four drawn pixels there is no room to change shape, so the thumb reads its role's hover state while the pointer is anywhere in the grab band and its select state while a drag is live. That is also why the thumb's `StateColorConfig` is the only one in the graph's family to define all three states.

## History & evolution

**Created 2026-08-23**, when the developer noticed the card had "exactly enough space between where the graph renders and the space below it for a scroll bar".

**It was measured before it was designed, and the measurement changed the plan.** The clear band between the graph's outline and the knob tops was **4 px** — enough to draw a bar in, nowhere near enough for a grab band, and a taller component there would have overlapped the knobs and stolen presses from their top edge. What made it work was taking the strip from the **knob row's** share rather than the graph's: the knob is a fixed 44 px in a slot that was 58 px, so a 10 px strip comes out of slack that was doing nothing. The graph kept its full plotting height and the knobs moved down ~10 px. The rejected alternative was shrinking `graphHeightRatio`, which would have cost the graph real height for no reason.

**Built as a general widget rather than an AHDSR-specific one**, on the developer's standing preference for the extensible option on a narrow-vs-growth-room fork. It knows nothing about envelopes or milliseconds — `setView()`'s three arguments are in whatever units the caller uses, since nothing here divides by anything but itself. The waveform display and the future modulator graphs are the expected second and third callers.

## Open questions / friction with Plugin-vision

- **No keyboard access.** It cannot be tabbed to or moved with arrows, which `plugin-vision.md` §10's LOCKED accessibility model will eventually require of every control. Nothing here is designed against that model yet.
- **No vertical sibling.** The name says `Horizontal` because a `ScrollBarVerticalComponent` is the obvious next one, but the shared logic has not been factored out — a second one should extract `thumbFor()` and the drag maths rather than mirror them.
- **The wheel does nothing on it.** Rolling over the bar itself is ignored; only the thing it scrolls handles wheel input. Consistent with `KnobComponent` ignoring the wheel, and equally likely to feel like an omission.
- **Track-press does not page.** Noted above as deliberate, but it is the one desktop-scrollbar convention this breaks, so it is worth re-judging once the bar appears somewhere without a wheel gesture beside it.

## Reference

- `explicit ScrollBarHorizontalComponent(ConfigKeys::ScrollBarHorizontalType)` — resolves the config (held by reference), sets the pointing-hand cursor and click interception, applies any config-declared fixed size.
- `void setView(float start, float visible, float extent)` — what the bar draws, in the owner's own units. Floors `visible` and `extent` positive and clamps `start` into range. **Does not** fire `onViewStartChanged`.
- `std::function<void(float)> onViewStartChanged` — fired while dragging, with the new start already clamped to `0..(extent − visible)`.
- `static juce::Rectangle<float> thumbFor(juce::Rectangle<float> track, float start, float visible, float extent, float minWidth)` — pure; the thumb's rectangle inside `track`. Measures position against the thumb's travel, not the track's width.
- `void paint(juce::Graphics&) override` — rounded track, then rounded thumb in its role's base/hover/select colour.
- `void mouseDown / mouseDrag / mouseUp(const juce::MouseEvent&) override` — grab (remembering the offset along the thumb), move, release. A press off the thumb centres and grabs in one gesture.
- `void mouseEnter / mouseExit(const juce::MouseEvent&) override` — hover tracking, for the thumb's hover colour.
- `getFixedWidth() / getFixedHeight() / getMarginKey() / getPaddingKey() const override` — pure forwards to the config.
- `juce::Rectangle<float> trackBounds() const` *(private)* — the content box, `barThickness` tall, top-aligned.
- `juce::Rectangle<float> thumbBounds() const` *(private)* — `thumbFor()` applied to this bar's own track and view.
- `float scrollableRange() const` *(private)* — `extent − visible`, floored at zero.
- Fields *(private)*: `config`, `viewStart`, `viewVisible`, `viewExtent`, `hovering`, `dragGrabOffsetPx` (engaged only while a drag is live, which is also what selects the thumb's select colour).

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h`](src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h)
- [`src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.cpp`](src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ScrollBarHorizontalConfig.h`](src/Graphics/Configs/Components/ScrollBarHorizontalConfig.h)
- [`src/Modulation/Ahdsr/AhdsrComponent.cpp`](src/Modulation/Ahdsr/AhdsrComponent.cpp)
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)

## Zoom handles (2026-10-31)

A config with a handle width gets a zoom handle at each end of the thumb, sizing the span in proportion to the thumb so a handle tracks the pointer and keeps zooming as a ratio at the thumb floor.

# ViewportVerticalComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md)
- [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md)
- [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md)
- [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md)
- [`docs/human-documentation/src/Graphics/Configs/Components/ViewportVerticalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ViewportVerticalConfig.md)
- [`docs/human-documentation/src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.md)
- [`docs/glossary.md#layout-participant`](docs/glossary.md#layout-participant)
- [`docs/glossary.md#per-axis-fixedness`](docs/glossary.md#per-axis-fixedness)

## Role
A vertically scrolling container that participates in the box model, so a tab area can scroll rather
than render its contents below the height they need.

## Design reasoning

**Why it exists rather than a bare `juce::Viewport`.** The box model, and nothing else.
[`BaseViewportComponent`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md)
derives [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md),
which is what gives a viewport a config-driven fixed size, margin and padding, and what lets
`layoutRow()` place it beside anything else. A bare `juce::Viewport` has none of that and could not be
laid out beside a sibling.

**It is thinner than its horizontal sibling on purpose.**
[`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md)
exists to *remap* a vertical wheel gesture into horizontal travel, because a user reaching for the
wheel over a horizontal strip expects to travel along it. Nothing needs remapping on this axis, so
this class overrides no mouse handling at all — and that absence is stated in the class header, so a
later session does not read it as an omission.

**`ScrollBarHorizontalComponent` is not its model**, despite the name suggesting a vertical sibling
would be. That class is a standalone bar for the AHDSR graph's zoomable time axis, which has no child
component to scroll — which is why it takes start, visible and extent as numbers and owns no state
about what it scrolls. This class uses `juce::Viewport`'s own scrollbar; nothing in the plugin has
ever styled one, and this class does not start.

**The horizontal bar is switched off rather than left at JUCE's default of both.** Content narrower
than the viewport would otherwise reserve a horizontal bar's height for a bar it never needs, and
content wider than it should be clipped rather than scrolled sideways — a tab area that could drift
horizontally would hide the controls at its edges.

**The content-height rule is a pure static**, `contentHeightFor()`, separate from the member that
applies it. That is the same split
[`EffectsStripComponent`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md)
makes for `slotBoundsIn()`, and for the same reason: a rule sampled at whatever height a test
happened to pick is a rule half tested, where a pure function can be swept across a thousand heights
without a component or a viewed child.

**It holds no state of its own** beyond a config reference. `juce::Viewport` owns the scroll position,
the clipping and the bar; a second copy of any of that here is a copy that can disagree.

**`layOutContent()` sizes the content in two steps, height before width.** Whether the vertical bar is
needed follows from the height, and the bar's presence is what takes width out of the visible area —
so setting both at once reads a width from before the bar appeared and leaves the content's right edge
underneath it. The unit suite's posed case is what found this; the single-step version passed every
pure-static assertion and still put the content 8 px too wide.

**The scroll amount reaches JUCE divided by 14.** `juce::Viewport` scales a wheel delta by
`14 * singleStep` before scrolling, where the horizontal sibling multiplies by its authored number
directly — so feeding the same authored number to `setSingleStepSizes()` unchanged would scroll this
viewport fourteen times as far as that one. The division is what lets one authored value mean the
same travel on both axes.

## History & evolution
Created 2026-09-10. It came out of the 2026-09-06 testing sweep (§3, D9b/c in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)):
the generator has a 223 px floor below which its contents stop being usable, and the editor had no way
to be shorter than that other than compressing them. Making the tab area scrollable was preferred over
raising the editor's minimum height, which would have taken the choice of window size away from the
user; only the generate tab gets a viewport.

There is no earlier history — this file has existed for one commit.

## Open questions / friction with Plugin-vision
None recorded.

## Reference
- `ViewportVerticalComponent(ConfigKeys::ViewportVerticalType key)` — resolves the config, shows only
  the vertical bar, and applies the config's scroll amount as the wheel's travel.
- `layOutContent(int minimumContentHeight)` — sizes the viewed component to the visible width and to
  the larger of the visible height and the floor; no-op with nothing viewed.
- `contentHeightFor(int viewportHeight, int minimumContentHeight)` — static, pure: the larger of the
  two.
- `getFixedWidth()` / `getFixedHeight()` — forwarded from the config.
- `getMarginKey()` / `getPaddingKey()` — forwarded from the config.
- `config` — the `ViewportVerticalConfig` reference, held for this object's lifetime.
- `juceWheelStepFactor` (file-local) — the 14 that `juce::Viewport` multiplies a wheel delta by, named
  so the constructor's division is traceable to the JUCE source it compensates for.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Viewport/ViewportVerticalComponent.h`](src/Graphics/Components/Viewport/ViewportVerticalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportVerticalComponent.cpp`](src/Graphics/Components/Viewport/ViewportVerticalComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h`](src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h)
- [`src/Graphics/Configs/Components/ViewportVerticalConfig.h`](src/Graphics/Configs/Components/ViewportVerticalConfig.h)
- [`src/Tests/UnitTests/ViewportVerticalTests.cpp`](src/Tests/UnitTests/ViewportVerticalTests.cpp)

## Why the scrollbar is an overlay

The developer saw the generator jump sideways when JUCE's bar appeared and took width, so the bar now floats over the content's right edge.

## Re-sync after a relayout (2026-10-03)

`layOutContent()` re-syncs the overlay bar after resizing the content, because `resized()` had synced it against the old, taller content and left it shown after a shrink.

**The wheel passes on when nothing scrolls (2026-10-29).** `mouseWheelMove()` hands the wheel to the parent unless the content is taller than the view, and keeps it even at either end once it is, because `juce::Viewport` counts an unmoved wheel as used and a short Mod Matrix card list swallowed the wheel meant for the card row (developer: the list takes every wheel once it overflows).

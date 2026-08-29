# WaveformViewComponent.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The host that holds a view through this type: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- Its three implementations: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md), [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md) and [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md).
- The base it derives: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Host and view".

## Role
**The one type WaveformDisplayComponent holds its current view as, and the interface it asks a view what it can do through.** Header-only.

## Design reasoning

**It began as a type and became an interface, and both halves are deliberate.** The host owns whichever view is selected behind a single `std::unique_ptr` and destroys it without knowing what it draws — a virtual destructor is all that requires. What it *also* needs, once more than one view exists, is to know which menu folders to offer, and that is what the capability queries answer.

**The host asks; it does not know.** `supportsScaleModes()` and `supportsTimeBase()` are what the menu is built from, so a view arrives answering for itself and the host learns nothing about it. **That prediction was collected the same day**: the measured spectrum answers *false* to both and gets neither folder, and the whole of what the host gained for it was a child key, a `ViewType` entry and a menu leaf — no menu logic, no forwarding, no fallback.

**That is why there is no longer a "what does the menu show for a view with no scale?" fallback.** The host used to answer `Normalised` for a view that had no scale mode, which was a placeholder for a decision rather than the decision. A folder that does not apply is now simply not offered.

*Rejected:* **`dynamic_cast` at each call site**, which keeps this class at a virtual destructor and is the idiom the host already used for its scale forwarders — but it answers "does this support X" by enumerating types, and the chain grows with every view. *Also rejected:* **a `ViewType` enum on the host**, switched on to decide the menu — no base change and no casts, but it reintroduces exactly the parallel-state invariant that was rejected when the host chose a cast over a second typed pointer. Put to the developer as a three-way fork on 2026-08-29; they chose the queries.

**The accessors are virtual with working defaults, not pure.** A view opts *in* by overriding rather than opting out by remembering to, so a view added without thinking about scale modes gets the honest answer rather than a compile error pushing it toward a wrong one.

**`refreshNow()` is the third virtual, and it is not a tick.** It captures one frame outside whatever normally drives a view, and it exists for the headless harness, which runs no timer and pumps no message loop. Both measured views override it; the computed view inherits the no-op, since it seeds itself at construction. **Nothing calls it on a schedule** — it is an explicit request from a test, where a tick would be a promise every view had to keep on someone else's clock.

It is here rather than reached by casting because the host would otherwise grow an accessor per view for the harness to find them through, which is exactly what it did have until the third view arrived.

**`getDisplayName()` is the one pure virtual**, and that is the exception worth stating. A view cannot be added without a name, because the label exists precisely to answer "am I looking at what I drew, or at what I am hearing?" — a view the host had to name on its behalf could be added with that name forgotten, and nothing would report it.

**It declares no `update()`, `refresh()` or `tick()`, and that is the design decision this file records.** It would be the obvious thing to put here — three views, all of which redraw over time, all of which could plausibly be driven by the host. They cannot: the computed view is driven by domain-state watches it registers on its own construction, and the measured view runs its own timer off the audio→UI tap. A base-class tick would be a **contract two of the three could not honour**, and a host calling it would be driving something that already drives itself.

**The capability queries are not the same mistake, and the distinction is the whole reason they were acceptable.** A tick is a promise every view must *keep*; a query is a question every view can *answer*. Adding the queries moved this class away from the minimality it was created with, which is why it was put to the developer rather than decided in passing.

The consequence is worth stating plainly, because it is what a reader will otherwise try to add: **the host switches views; it does not run them.** It relays a user's choice into whichever view is showing, and that is a different thing from driving it — the choice arrives when a menu row is clicked, not on a schedule.

**Its constructor is `protected`**, which predates `getDisplayName()` being pure. The class is abstract either way now, but the protected constructor is kept: it says "never useful on its own" to a reader, where a pure virtual only says "incomplete".

**It derives `BaseComponent`, not `PanelComponent`.** The host already paints the panel; a second panel inside it would resolve and paint a second background and outline over the first, and the one that lost would lose silently. See the module doc — this is the folder's one unbendable rule, not a per-file choice.

**It carries the `ScaleMode` enum**, so the two waveform views name one definition rather than two identical ones and the host can relay a choice without knowing which view is current. **What each mode means is still the view's own**: Normalised is the same in both, and Absolute genuinely differs — the computed view measures against the default sawtooth's peak, the measured view against full scale. Shared vocabulary, not shared semantics.

**It adds no layout contract of its own.** `BaseComponent` brings `LayoutParticipant`, whose fixed-size, margin and padding getters all default to `std::nullopt` — so a view's content box is its local bounds, and the host's `setBounds()` is the only thing that decides its size. That default is load-bearing: the host hands the view the content box its own padding already carved out, and a view that resolved a padding key of its own would inset it twice.

## Testing

Nothing tests this file directly and nothing can: every method here is either a defaulted answer or pure. It is exercised transitively by the waveform screenshot baselines, which construct the host and photograph what its child draws — including the two measured entries, whose label is `getDisplayName()`'s only visible proof.

## History & evolution

**Created 2026-08-29**, in the split that turned `WaveformDisplayComponent` from a picture into a host. It was written before there was a second view to hold, on the reasoning that the split's whole value is that the measured views arrive as drop-ins rather than as another refactor — a socket with one plug in it is still a socket.

**It got its own header rather than sitting inside the computed view's**, which is a small deviation from the plan that cut this work: that plan's file list named only the computed view's three files. Sitting inside the computed view's header, the base would have forced the two measured views to include the *computed* view just to reach their own base class — a dependency with no meaning. The reasoning the plan itself gave ("the child derives from a small abstract base declared in its own header") reads the same way; the file list simply did not carry it through.

## Open questions / friction with Plugin-vision

- **The capability set stayed at two questions, which is the outcome that was hoped for.** The spectrum needed no third: it answers *false* to both and that fully describes its chrome. A fourth virtual did arrive — `refreshNow()` — but it is a request rather than a query, and it replaced a host accessor rather than adding to the interface's surface overall.
- **The two measured views did NOT turn out to want a shared base of their own.** Both exist now, and what they share is the tap, a timer-follows-visibility rule and the false-return handling — perhaps thirty lines, split across two files that otherwise have nothing in common. One draws samples on a time axis; the other draws a transform on a log axis. Factoring that would buy less than it cost.
- **Nothing forces a view to be registered anywhere.** The host names the two it can build in its own config and its own `ViewType`, so adding a view still means editing the host once — the queries remove the *menu* coupling, not the construction one.

## Reference

- `class WaveformViewComponent : public BaseComponent` — the shared base.
- `enum class ScaleMode { Normalised, Absolute }` — shared vocabulary for the vertical axis. Each view decides what Absolute measures against.
- `~WaveformViewComponent() override = default` — virtual, so the host may destroy any view through a pointer to this base.
- `virtual bool supportsScaleModes() const` → false — whether the host should offer a Scale folder.
- `virtual ScaleMode getScaleMode() const` → `Normalised`, and `virtual void setScaleMode(ScaleMode)` → no-op. Meaningless unless the query above is true.
- `virtual bool supportsTimeBase() const` → false — whether the host should offer a Time folder.
- `virtual double getWindowMilliseconds() const` → 0, and `virtual void setWindowMilliseconds(double)` → no-op. An implementation is expected to clamp to what its data source can supply.
- `virtual void refreshNow()` → no-op — captures one frame outside the normal driver, for the headless harness.
- `virtual juce::String getDisplayName() const = 0` — **pure**: the name the menu and the block's label use.
- `WaveformViewComponent() = default` — `protected`; only a derived view may construct it.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)

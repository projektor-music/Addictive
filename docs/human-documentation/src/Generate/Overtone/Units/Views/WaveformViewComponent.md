# WaveformViewComponent.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The host that holds a view through this type: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- Its one concrete implementation today: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md).
- The base it derives: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Host and view".

## Role
**The one type the waveform display holds its current view as.** Header-only, and deliberately almost empty.

## Design reasoning

**It exists to be a type, not to provide behaviour.** The host owns whichever view is selected behind a single `std::unique_ptr`, and needs to destroy it without knowing what it draws. A virtual destructor is the whole of what that requires, and the whole of what this class supplies.

**It declares no `update()`, `refresh()` or `tick()`, and that is the design decision this file records.** It would be the obvious thing to put here — three views, all of which redraw over time, all of which could plausibly be driven by the host. They cannot: the computed view is driven by domain-state watches it registers on its own construction, and the two measured views will run their own timers off the audio→UI tap. A base-class tick would be a **contract two of the three could not honour**, and a host calling it would be driving something that already drives itself.

The consequence is worth stating plainly, because it is what a reader will otherwise try to add: **the host switches views; it does not run them.** Anything a view needs to be told is declared on the concrete view and reached through the concrete type — which is exactly what the scale-mode forwarders do, by cast.

**Its constructor is `protected`.** The class draws nothing and is never useful on its own, so only a derived view may construct it. That is the C++ expression of "abstract" here — there is no pure virtual to make it abstract the usual way, because there is deliberately no method to declare.

**It derives `BaseComponent`, not `PanelComponent`.** The host already paints the panel; a second panel inside it would resolve and paint a second background and outline over the first, and the one that lost would lose silently. See the module doc — this is the folder's one unbendable rule, not a per-file choice.

**It adds no layout contract of its own.** `BaseComponent` brings `LayoutParticipant`, whose fixed-size, margin and padding getters all default to `std::nullopt` — so a view's content box is its local bounds, and the host's `setBounds()` is the only thing that decides its size. That default is load-bearing: the host hands the view the content box its own padding already carved out, and a view that resolved a padding key of its own would inset it twice.

## Testing

Nothing tests this file directly and nothing can: it has no behaviour. It is exercised transitively by every waveform screenshot baseline, which construct the host and photograph what its child draws.

## History & evolution

**Created 2026-08-29**, in the split that turned `WaveformDisplayComponent` from a picture into a host. It was written before there was a second view to hold, on the reasoning that the split's whole value is that the measured views arrive as drop-ins rather than as another refactor — a socket with one plug in it is still a socket.

**It got its own header rather than sitting inside the computed view's**, which is a small deviation from the plan that cut this work: that plan's file list named only the computed view's three files. Sitting inside the computed view's header, the base would have forced the two measured views to include the *computed* view just to reach their own base class — a dependency with no meaning. The reasoning the plan itself gave ("the child derives from a small abstract base declared in its own header") reads the same way; the file list simply did not carry it through.

## Open questions / friction with Plugin-vision

- **Nothing here yet describes how a view is selected**, because nothing selects one. When the second view arrives, whether the selector belongs on the host or on a small factory beside this file is open.
- **Whether the measured views want a shared base of their own**, below this one, is unknown until both exist. They will share a tap, a time base and a smoothing pass; they may or may not share enough to factor.

## Reference

- `class WaveformViewComponent : public BaseComponent` — the shared base.
- `~WaveformViewComponent() override = default` — virtual, so the host may destroy any view through a pointer to this base. The only public member.
- `WaveformViewComponent() = default` — `protected`; only a derived view may construct it.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)

# ModulationUiState

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Modulatable.md`](docs/human-documentation/src/Modulation/Modulatable.md)
- [`docs/human-documentation/src/Modulation/ModulationBarComponent.md`](docs/human-documentation/src/Modulation/ModulationBarComponent.md)
- [`docs/human-documentation/src/Modulation/ModulationChipComponent.md`](docs/human-documentation/src/Modulation/ModulationChipComponent.md)
- [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md)
- [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md)
- [`docs/glossary.md#armed-modulator`](docs/glossary.md#armed-modulator)
- [`docs/glossary.md#modulation-focus`](docs/glossary.md#modulation-focus)
- [`docs/glossary.md#type-accent`](docs/glossary.md#type-accent)

## Role

What the interface knows about modulation that
[`ModulationRouter`](docs/human-documentation/src/Modulation/ModulationRouter.md) does not: which
modulator is armed, which holds focus, what each one is called, and what colour it draws in.

## Design reasoning

**It is owned by the editor and is never a singleton, and that is the first decision here.** Every
Manager in this project *is* a singleton — colours, fonts, user settings — so the shape was available
and was rejected: two plugin instances in one host would share an armed modulator and a router
pointer, and arming in one window would arm in the other. The distinction that makes this principled
rather than arbitrary is that the Managers are genuinely global (one palette, one typeface set, one
settings file) while this is per instance by construction, since the router it points at is.

**Focus and arming are separate fields, and collapsing them would have been the obvious
simplification.** Arming is a mode the user enters and leaves; focus is simply which modulator every
on-control display is showing. They are set together — arming focuses — but they are *cleared* apart:
disarming deliberately leaves focus where it was, because finishing an assignment is not a statement
that you have stopped looking at that modulator, and clearing it would blank every overlay on the
interface the instant the gesture ended.

**The source list is authored here rather than asked of the router.** The router holds sources by
frozen slot id and has no name or colour for one — both are interface facts, and a router carrying
them would be a router the audio thread could not be written without. `getSources()` is therefore the
one place the bar's order is decided, and adding a modulator is one row.

**`getAccent()` resolves through the config factory on every call rather than caching.** A skin
change then reaches every chip and every overlay without this object hearing about it, which is what
the factory's live-reference convention is for. It resolves at `std::nullopt` state deliberately: an
accent is what a type *is*, and a hover or press variant would make one modulator read as two
depending on where the pointer was.

**`focusedAssignmentFor()` exists because three widget families would otherwise each repeat it.** It
is a focus read and two router calls, and the failure mode of three copies is specific rather than
theoretical: one of them eventually reads the *armed* modulator instead of the focused one, and the
symptom is an overlay that is right except while assigning.

**It holds the `DomainStateWatcher` as well as the router.** That is what lets
[`Modulatable::wireModulation()`](docs/human-documentation/src/Modulation/Modulatable.md) take two
arguments instead of three — a control needs the poller to follow the live value, and passing it
separately at every call site would let a widget be given one editor's state and another's watcher.

## History & evolution

Created 2026-09-13, as chapter 1 of the modulation plan set's fifth plan.

Two shapes changed between the plan and the code, both in this session and both recorded in the
plan's Status: the plan's sketch had no source list at all, so the bar had nothing to build chips
from; and the watcher was added for the reason above.

## Open questions / friction with Plugin-vision

`getSources()` is static and is fixed at two entries. The vision has several modulators of each type,
created and destroyed at runtime, at which point this becomes a live list the bar has to rebuild on —
and `ModulationSourceId` has to grow a numbering scheme per slot rather than one enumerator per type.

**Nothing scrolls or focuses the rack on a chip click**, deliberately: the coupling between arming a
modulator and bringing its card into view is a user setting whose default the developer has not
settled, and nothing scrolls yet to make it visible either way.

## Reference

Exhaustive.

**Nested types:**

- `Listener` — one callback, `modulationFocusChanged()`, for both arming and focus.
- `SourceDescription` — one modulator's id, display name and accent key.

**Public:**

- `ModulationUiState(router, watcher)` — holds both by reference.
- `getRouter()` — the router assignments are made against.
- `getWatcher()` — the editor's one poller.
- `getSources()` — every listed modulator, in bar order; static.
- `findSource(source)` — that source's row, or nullptr; static.
- `getArmed()` — the armed modulator, or None.
- `getFocused()` — the modulator every on-control display shows.
- `arm(source)` — arms and focuses; arming the armed one disarms.
- `disarm()` — leaves armed mode, keeping focus.
- `setFocused(source)` — focuses without arming; None is ignored.
- `getAccent(source)` — that modulator's type accent, resolved live.
- `focusedAssignmentFor(target)` — the focused modulator's assignment on `target`, or nullopt.
- `addListener` / `removeListener`.

**Private:**

- `notify()` — fires every listener, once per change.
- `router`, `watcher` — both by reference.
- `armed` — None until a chip is pressed.
- `focused` — seeded with the first listed modulator, so a display has something to show at startup.
- `listeners`.

## Source files

**Documents this file:**

- [`src/Modulation/ModulationUiState.h`](src/Modulation/ModulationUiState.h)
- [`src/Modulation/ModulationUiState.cpp`](src/Modulation/ModulationUiState.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/Modulatable.h`](src/Modulation/Modulatable.h)
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Modulation/ModulationBarComponent.h`](src/Modulation/ModulationBarComponent.h)
- [`src/Modulation/ModulationChipComponent.h`](src/Modulation/ModulationChipComponent.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Tests/UnitTests/ModulationGestureTests.cpp`](src/Tests/UnitTests/ModulationGestureTests.cpp)

## Chip drag onto a strip (2026-10-24)

2026-10-24: a chip drags onto a Mod Matrix strip to add its modulator at zero depth, as the developer settled for adding from the tab.

**Copy-numbered depth labels (2026-10-29).** A depth target's label names its copy as " #n" after the first, so two depths of one modulator on one parameter read apart.

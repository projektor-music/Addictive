# DomainStateEditableParameter.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The interface it implements: [`docs/human-documentation/src/Core/Parameters/EditableParameter.md`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), and its sibling over host parameters: [`docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md`](docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md).
- The storage it writes through: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), and how it hears about outside writes: [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The entry it was built for: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).
- Its consumer: [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md), reached through the bank that owns it: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).
- The tier rule that decides which values need this adapter at all: [`docs/glossary.md#automatable-and-modulatable-vs-modulatable-only`](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only).

## Role
The `EditableParameter` implementation over **one element of one domain-state entry** — one harmonic's
volume, not the array — so a control bound to bulk state can raise the same typed-entry popup as a
control bound to a host parameter.

## Design reasoning

**This is the class the whole façade was extracted for.** Modulatable-only values have no host
parameter behind them, and the popup was hard-typed to one. The rejected shortcut — a detached
`juce::AudioParameterFloat` per value — dies on JUCE's own assertion that a parameter is attached to a
processor, so an interface was the only route.

**It addresses one element, not the entry.** A bar's popup is about that bar. The entry is the unit
of *storage* and of *notification*; the element is the unit of *editing*, and keeping the adapter at
element granularity is what lets 512 of them exist over one entry without any of them knowing that.

**Notification is coarser than editing, and that asymmetry is inherent.** A version counter belongs to
an entry, so a watch fires when *any* element changes — an adapter on element 7 is called when element
8 moves. Harmless for every consumer so far, because a listener re-reads the value it cares about and
finds it unchanged. It is worth knowing before someone builds a consumer for which a spurious callback
is expensive: the fix would have to be per-element versioning in the registry, which nothing yet
justifies.

**Self-suppression could not be copied from the APVTS adapter, and that is the one place the two
implementations genuinely differ in shape.** There, the callback arrives *inside* the write, so a flag
raised around the write covers it. Here it arrives on a later tick, by which time any flag would be
clear. So the version the write produced is remembered instead, and a tick still reporting that
version is this adapter's own echo. A version that has moved on means somebody else wrote after us,
which is real news — so that case deliberately falls through rather than being swallowed.

**It takes a `ParameterFormats::Unit` and a decimal count, not a label string.** The plan specified a
label; a unit is the same information better typed, and it makes `getLabel()` and `getTextForValue()`
consistent *by construction* rather than by the caller remembering to pass a matching pair. The popup
recovers the unit by matching the label string back to the enum, so the round trip still works.

**The display name is passed in, not derived.** The rule that harmonic names count partials from one
while elements count from zero belongs to whoever knows what the array means — it lives in
[`DomainStateConfigs`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md) as
`harmonicVolumeDisplayName()`, so there is one copy of it and a test can assert it without building a
UI. That assertion is not new: it moved here from `ParameterRegistryTests` when the parameters it used
to be about stopped existing.

**The watch is registered lazily, only while something is subscribed**, for the same reason its sibling
attaches its JUCE listener lazily: `HarmonicEditor` builds 512 of these for typed entry alone, and 512
always-on watches would be 512 reads of the same version counter every gated tick, for nobody.

**Gestures do nothing and say so.** There is no host to open one with. This is settled, not pending.

## History & evolution

**Created 2026-08-28**, in the chapter that moved the harmonic volume array out of the APVTS. It has no
history before that.

It arrived three days after
[`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md) was designed
(decision **DS6** of the 2026-08-25 OvertoneGenerator session) and one commit after the façade landed.
The order was deliberate and was itself a decision: the façade first, changing no behaviour, then the
storage move. The alternatives were *storage first*, which ships a knowing regression — right-click
dead on every harmonic bar for several commits — and *both at once*, which is one commit across ten
files and two storage systems. Splitting them buys attribution: a popup regression is either the
refactor commit or a migration commit, never ambiguously both.

## Open questions / friction with Plugin-vision

- **Nothing modulation-related is expressed here yet**, which is the gap that matters most for this
  particular adapter: domain state exists *because* these values are modulation targets, and the
  popup is meant to grow a modulator list. When it does, the routing will have to be reachable
  through something, and this interface says nothing about one.
- **The 4-tick divisor is inherited, not measured.** It is the rate the output module's toggles use,
  chosen there for a two-state button. Nothing has established what a text field being reseeded
  actually needs.
- **A spurious callback per entry, not per element** — see the design reasoning above. Cheap today,
  and the registry would have to change to fix it.

## Reference

**Construction:**
- `DomainStateEditableParameter(DomainStateRegistry&, DomainStateWatcher&, Handle, int element,
  juce::String name, ParameterFormats::Unit, int decimals)` — stores all seven. Registers no watch
  yet; that happens at the first `addChangeListener()`.
- `~DomainStateEditableParameter()` — `unwatchAll(this)` if anything was still subscribed.

**Reads:**
- `getName(int maximumLength)` — the name it was built with, truncated; 0 means no limit.
- `getLabel()` — `ParameterFormats::label(unit)`; empty for a normalised value.
- `getNormalisableRange()` — built per call from the registry's declared bounds. Linear, no interval:
  domain state has neither a skew nor a step.
- `getTextForValue(float normalised, int)` — through `ParameterFormats::format()`. The length argument
  is ignored, as it is on the automatable tier.
- `convertTo0to1(float plain)` / `getValue()` — over that same range.

**Writes:**
- `beginChangeGesture()` / `endChangeGesture()` — empty.
- `setValueNotifyingHost(float normalised)` — converts out of normalised space and calls
  `DomainStateRegistry::set()`, then records the resulting version for self-suppression.

**Subscription:**
- `addChangeListener(EditableParameter::Listener*)` — adds, registering the watch if it is the first.
- `removeChangeListener(EditableParameter::Listener*)` — removes, dropping the watch once the last goes.

**Private:**
- `handleEntryChanged()` — what the watch calls; drops this adapter's own echo, then announces.
- `registry`, `watcher` — held by reference; both outlive this object.
- `handle`, `element` — what this adapter addresses.
- `name`, `unit`, `decimals` — its presentation.
- `listeners` — `juce::ListenerList<EditableParameter::Listener>`; its emptiness also decides whether
  the watch is registered.
- `versionAfterOwnWrite`, `hasUnreportedOwnWrite` — the self-suppression pair.
- `watchRateDivisor` *(file-local)* — 4, the same rate the output module's toggles use.

## Source files

**Documents this file:**
- [`src/Core/Parameters/DomainStateEditableParameter.h`](src/Core/Parameters/DomainStateEditableParameter.h)
- [`src/Core/Parameters/DomainStateEditableParameter.cpp`](src/Core/Parameters/DomainStateEditableParameter.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Tests/UnitTests/EditableParameterTests.cpp`](src/Tests/UnitTests/EditableParameterTests.cpp)

## Whole-number steps (2026-10-03)

A `Kind::Int` entry gets an interval of one and every write is snapped to it, because the LFO's grid labels dragged through fractional values.

`setWholeNumbers()` gives an integer lane of a Float entry, such as the unison count, the stepping a `Kind::Int` entry already has.

A skew factor was added on 2026-12-06 so the unison Detune control can put most of its travel on the low percentages, as Serum 2 and Vital do.

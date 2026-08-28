# EditableParameter.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- Its first implementer: [`docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md`](docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md).
- Its first and only consumer: [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md).
- The mixin that hands one to that consumer: [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md).
- The tier rule that decides which values can be host parameters at all: [`docs/glossary.md#automatable-and-modulatable-vs-modulatable-only`](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only).
- The store the second implementer will sit over: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).

## Role
The abstract "one value a control can show, type into and subscribe to" — nine value operations plus a
listener registration, with no statement about where the value is stored.

## Design reasoning

**It exists because the popup's dependency on `juce::RangedAudioParameter` was the thing blocking the
harmonic arrays from leaving the APVTS.** The arrays are 512 volumes and 512 phases; as host
parameters they are two thirds of a parameter count that a DAW may refuse outright, and they are
[modulatable-only](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only) anyway — nothing
about them wants an automation lane. Moving them into domain state means a bar's right-click popup has
to edit something that is not a parameter, and the popup was hard-typed to one.

*Rejected:* **faking a `juce::AudioProcessorParameter` over domain state.** It would have kept the
popup untouched and needed no interface at all. It is dead on JUCE's own assertions — a parameter that
is not attached to a processor asserts in `beginChangeGesture()` (`juce_AudioProcessorParameter.cpp`,
`jassert (parameterIndex >= 0)`), so the fake would have to be registered with the host, which is the
exact cost the move exists to avoid.

**The surface is nine operations because that is what the popup measured out at, not because nine is a
round number.** Everything else `juce::RangedAudioParameter` offers — the host index, the automation
flags, the version hint, the two-way text conversion — the popup never touched. Naming only the used
set is what makes a second implementation small enough to be worth writing.

**`getNormalisableRange()` returns by value, and that is the one place the second implementer dictated
the shape.** An adapter over a JUCE parameter has a stored range to hand out by const reference; an
adapter over a domain-state entry builds one from the entry's own bounds per call and has nothing to
return a reference to. Settled in favour of the implementation that has less to give.

**The gesture calls survive into the interface even though only one implementation can honour them.**
A domain-state editable no-ops `beginChangeGesture()`/`endChangeGesture()`: there is no host to open a
gesture with, and bulk state has no automation lane for one to bracket. Carried anyway so the caller
branches on nothing — one commit path serves both worlds, which is the payoff the whole extraction was
for. **This is settled, not a gap awaiting an implementation.**

**The façade owns subscription, and both worlds implement it.** `addChangeListener`/
`removeChangeListener` are part of the interface rather than left to the consumer, because the two
worlds notify by completely different mechanisms — a real `juce::AudioProcessorParameter::Listener` on
one side, a poll through
[`DomainStateWatcher`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md) on the
other. A consumer that had to know which it was holding would defeat the point of holding an interface.

**Listeners are promised the message thread, unconditionally, and the implementation is what makes that
true.** A subscriber therefore needs no `SafePointer` and no marshalling of its own — the popup's own
`callAsync` hop and its self-write guard both moved *into* the adapter when this interface landed.

**`Listener::editableValueChanged()` carries no value.** A subscriber reads the editable itself, so it
cannot act on a number that a later write has already superseded. Same reasoning as
`DomainStateWatcher::ChangedCallback`, and deliberately the same shape.

## History & evolution

**Created 2026-08-28**, as the first step of the migration that moves the harmonic arrays out of the
APVTS. It has no history before that.

The interface was designed in the 2026-08-25 OvertoneGenerator design session (decision **DS6**, which
established that the popup's real dependency was small and that faking a parameter was not viable), and
its migration order was settled in a grilling session on 2026-08-27: **the façade lands first and
changes no behaviour, the storage move follows**. The rejected orderings were *storage first*, which
ships a knowing regression — right-click dead on every harmonic bar for several commits — and *both
together*, which is one commit across ten files and two storage systems. The payoff of splitting them
is attribution: a popup regression is either the refactor commit or a migration commit, never
ambiguously both.

## Open questions / friction with Plugin-vision

- **Nothing modulation-related is expressed here yet.** The popup is described in
  [`docs/plugin-vision.md`](docs/plugin-vision.md) as the first slice of a surface that will later hold
  a parameter's full modulator list. When that arrives it will need to reach a value's modulation
  routing, and this interface currently says nothing about one.
- **The self-write suppression is a contract, not an enforced rule.** The interface states that a write
  made through an editable does not call that editable's own listeners back; each implementation has to
  arrange it, and nothing checks that a third one would.

## Reference

**Nested types:**
- `struct Listener` — `editableValueChanged()`, pure virtual, message thread, no arguments. Its
  destructor is defined out of line for the same vtable-anchoring reason as the interface's own.

**Reads:**
- `getName(int maximumLength)` — display name, truncated.
- `getLabel()` — the unit string; empty when unitless.
- `getNormalisableRange()` — the range and its 0..1 mapping, **by value**.
- `getTextForValue(float normalised, int maximumLength)` — the value formatted as the value itself
  formats it.
- `convertTo0to1(float plain)` — plain units to normalised.
- `getValue()` — the current value, 0..1.

**Writes:**
- `beginChangeGesture()` / `endChangeGesture()` — host gesture brackets; a no-op on an implementation
  with no host parameter behind it.
- `setValueNotifyingHost(float normalised)` — writes and tells everything that reads the value, except
  this editable's own listeners.

**Subscription:**
- `addChangeListener(Listener*)` / `removeChangeListener(Listener*)` — message thread only. A listener
  must be removed before it is destroyed.

**Destructor:**
- `~EditableParameter()` — virtual, defined in the `.cpp` so the vtable has one translation unit to
  live in rather than a copy per includer.

## Source files

**Documents this file:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Core/Parameters/EditableParameter.cpp`](src/Core/Parameters/EditableParameter.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Tests/UnitTests/EditableParameterTests.cpp`](src/Tests/UnitTests/EditableParameterTests.cpp)

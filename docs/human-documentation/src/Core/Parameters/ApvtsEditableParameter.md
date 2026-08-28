# ApvtsEditableParameter.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The interface it implements: [`docs/human-documentation/src/Core/Parameters/EditableParameter.md`](docs/human-documentation/src/Core/Parameters/EditableParameter.md).
- The parameters it wraps: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- Its consumer: [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md).
- The widgets that own one: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md), [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).

## Role
The `EditableParameter` implementation over a real host parameter: every read and write forwards to a
`juce::RangedAudioParameter`, and the two things a raw parameter cannot do for itself — the hop off the
audio thread, and the suppression of a write's own echo — are added here.

## Design reasoning

**Almost all of this file is forwarding, and that is the point.** A `juce::RangedAudioParameter`
already answers all nine operations of the interface, under different names. What the adapter adds is
exactly two behaviours, and both used to live in the popup.

**The thread hop lives here rather than in the subscriber.** JUCE calls a parameter listener on
whichever thread wrote — the audio thread, for host automation — while the interface promises its own
listeners the message thread. Putting the hop in the one class that knows the underlying threading is
what lets every subscriber be ordinary message-thread code with no `SafePointer` and no `callAsync` of
its own. The popup carried both before this file existed.

**A change that already arrives on the message thread is passed straight through.**
`juce::MessageManager::callAsync` heap-allocates per call, and the common case — another control on
screen moving the same parameter — is already on the right thread. Worth the branch: it costs the
common case nothing and delays it by no frame. *Rejected:* hopping unconditionally, which is what the
popup did and what the plan called for; it is simpler by one branch, but it also makes the listener
contract untestable without a running message loop, and the test executable has none —
`JUCE_MODAL_LOOPS_PERMITTED` defaults to 0, so `runDispatchLoopUntil()` does not even compile.
Verified in the pinned submodule (`juce_PlatformDefs.h`), not assumed.

**The JUCE listener is attached only while something is subscribed here.** A bank of adapters built for
typed entry alone — which is exactly what
[`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) builds, one
per bar — would otherwise marshal a message-thread call per automation tick per adapter, for nobody.
Lazy attachment makes an unsubscribed adapter cost nothing at all.

**The self-write guard is a flag around the write, not around the gesture.** A gesture can stay open
across many writes, and a value arriving from elsewhere during one is still news to the subscribers. It
is `std::atomic<bool>` because JUCE may raise the callback on the audio thread while the message thread
is still inside the write — the plain `bool` it replaced, in the popup, had the same race and was never
hit.

**Lifetime is the sharp edge of this class, and it is not obvious.** A widget owning an adapter as a
member holds its popup in the [`ParameterEditable`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md)
base — and a base is destroyed *after* the derived class's members. Left alone, the popup would
deregister from an adapter that had already gone. Both owning widgets therefore call
`dismissParameterPopup()` at the top of their destructors, and `HarmonicEditor` declares its adapter
arrays *before* its bar arrays so the bars (and their popups) are destroyed first.

**`juce::WeakReference` rather than `juce::Component::SafePointer` for the async hop**, because this is
not a component. `removeListener()` in the destructor stops further callbacks but cannot recall one
already queued.

## History & evolution

**Created 2026-08-28**, alongside
[`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), as the
first step of the migration moving the harmonic arrays out of the APVTS. It has no history before that.

Both of its added behaviours are older than the file: the `committing` guard and the `callAsync` hop
were written into `ParameterPopupComponent` when typed entry landed, and moved here unchanged in shape.
The one deliberate change on the way was the message-thread fast path above.

## Open questions / friction with Plugin-vision

- **`getParameter()` has no caller.** It exists so a consumer that genuinely needs the JUCE type is not
  forced to keep a second reference alongside the adapter. If nothing has used it by the time the
  migration finishes, it is dead surface and should go.
- **Nothing asserts that a widget's adapter outlives its popup.** The rule is documented in three
  places and honoured in three; a fourth owner that forgets gets a use-after-free with no diagnostic.

## Reference

**Construction:**
- `explicit ApvtsEditableParameter(juce::RangedAudioParameter&)` — stores the reference. Attaches no
  JUCE listener yet.
- `~ApvtsEditableParameter()` — detaches from the parameter if anything was still subscribed.

**Access:**
- `getParameter()` — the wrapped `juce::RangedAudioParameter&`.

**The interface, forwarded** — `getName`, `getLabel`, `getNormalisableRange`, `getTextForValue`,
`convertTo0to1`, `getValue`, `beginChangeGesture`, `endChangeGesture`, each a one-line call through to
the parameter's own equivalent.

- `setValueNotifyingHost(float)` — the one write that is not a pure forward: it raises `writing` around
  the call so the callback it triggers is dropped rather than echoed back.

**Subscription:**
- `addChangeListener(EditableParameter::Listener*)` — adds, and attaches the JUCE listener if this is
  the first. Qualified because the class has two bases answering to `Listener`.
- `removeChangeListener(EditableParameter::Listener*)` — removes, and detaches once the last goes.

**Private:**
- `parameterValueChanged(int, float)` — drops the adapter's own write, calls listeners directly when
  already on the message thread, and hops through a `juce::WeakReference` otherwise.
- `parameterGestureChanged(int, bool)` — empty; the adapter carries no gesture state.
- `parameter` — the wrapped reference.
- `listeners` — `juce::ListenerList<EditableParameter::Listener>`; its emptiness is also what decides
  whether the JUCE listener is attached.
- `writing` — `std::atomic<bool>`, true only for the duration of a write made through this adapter.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Core/Parameters/ApvtsEditableParameter.cpp`](src/Core/Parameters/ApvtsEditableParameter.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Tests/UnitTests/EditableParameterTests.cpp`](src/Tests/UnitTests/EditableParameterTests.cpp)

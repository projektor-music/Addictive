# Typed Parameter Input — Plan C: `ParameterEditable` and `ParameterPopupComponent`

It is **plan C of four** in a sequenced set written in one grilling session on 2026-08-24:
**A → B → C → D.** Plans A and B are finished. Plan D still carries its own ⛔ banner.

---

## Status

**Implemented 2026-08-25.** All five chapters written; two commits, the code then the
documentation. **Its two manual verifications have been lifted into plan D, Chapter 5** (§ 5.2 and
§ 5.3) — the whole set's manual pass is one sitting at one build, and a checkbox left open in a
finished plan is how a verification pass gets quietly lost.

- **Last completed:** Chapter 5 — three new mirrored docs, seven updated, three `conventions.md`
  entries, a glossary term, a lesson, and the single `plugin-vision.md` §4.6 edit.
- **Next:** nothing in this plan. Its two outstanding checks now live in `2026-08-24_typed-input-d-harmonic-bank.md`
  § 5.2 and § 5.3. Everything automatable here is automated and green; what remains needs a real
  window, and a DAW for the automation-event half.
- **Verification at close:** full unit suite green including the new `ParameterPopupComponentTests`
  (11 cases), all screenshots passing with one new baseline, null tests bit-identical,
  `check_comments.py` and `check_doc_links.py` both at 0.

---

## Why this plan exists

This is the feature: right-click any parameter control and type a value into it.

The typing surface is **the I5 per-parameter popup** from `plugin-vision.md` §4.6 — "one
*everything about this parameter* popup", which the vision already designates as the place a
parameter's value is edited precisely, and which will later host that parameter's full modulator
list. Building it as the first slice of I5 rather than as a standalone entry widget was a deliberate
choice: the popup is where this ends up anyway, so its shape, positioning and lifetime get settled
once. **Rejected alternatives:** a *shared floating entry component* that I5 would later embed (one
less commitment now, but two overlapping surfaces to reconcile later) and *in-place editing per
widget* (natural on `TextLabelDraggableComponent`, but `KnobComponent` deliberately has no text box at
all — "a dial with a value arc around it, no text box and no thumb" — so a text affordance would have
to be invented for it, and the entry logic duplicated per widget).

The popup's subject is **exactly one parameter**, matching §4.6's singular wording. That fell out of a
scope decision rather than being asserted: `AhdsrGraphComponent` is **excluded** from typed input,
and the developer's reason is that *its parameters are already typeable in the knob row directly
beneath the graph* — every value a graph handle controls has a draggable label under it, so a handle
would be a second route to the same number, adding a gesture without adding reach. With the graph out,
every remaining surface binds one parameter, and the awkward two-parameter case (the `DecayEnd`
handle, which sets decay time horizontally and sustain level vertically) disappears with it.

## Files to be touched

**Created**
- `src/Graphics/Components/ParameterEditable.h` / `.cpp`
- `src/Graphics/Units/ParameterPopupComponent.h` / `.cpp`
- `src/Graphics/Configs/Units/ParameterPopupConfig.h`
- `docs/human-documentation/src/Graphics/Components/ParameterEditable.md`
- `docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`
- `docs/human-documentation/src/Graphics/Configs/Units/ParameterPopupConfig.md`

**Modified**
- `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` — implements `ParameterEditable`
- `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` / `.cpp` — implements `ParameterEditable`
- `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp` — the popup's config
- `res/Skins/Default.json` — the popup's colours
- `src/Tests/ScreenshotTestRunner.cpp` — a popup entry
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — the new get/set pair
- `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md`, `docs/plugin-vision.md`

---

## Chapter 1 — `ParameterEditable`

Three families need to raise this popup and they cannot share a base class: `KnobComponent` descends
from `juce::Slider`, `TextLabelDraggableComponent` from `juce::Component`, and plan D's harmonic bars
from `juce::Slider` again but with no parameter of their own. That is the exact situation
`LayoutParticipant` already solves — a contract that is **not** a `juce::Component`, reached through a
virtual `asComponent()`, that three families opt into independently.

`ParameterEditable` is the second such contract. It takes no `Base` prefix, following
`LayoutParticipant`'s precedent (`Base` marks shared *scaffolding* under `BaseComponent`; this is a
contract, not scaffolding).

**Rejected alternatives.** *A per-widget callback the owner answers* — keeps `BoxSliderVerticalComponent`
completely parameter-free, but `KnobComponent` and `TextLabelDraggableComponent` already own their
parameter and would route through their owner for no reason, and the gesture logic gets restated per
widget. *Each widget wiring the popup itself* — smallest diff, and it grows by one more copy the
duplication that already exists between `KnobComponent` and `TextLabelDraggableComponent` (drag state,
gesture matching, listener plus `SafePointer` repaint).

```cpp
/**
    The contract a widget implements to say "I edit a parameter, and it can be typed into".

    Not a juce::Component -- it is mixed into three families that derive from different JUCE
    classes and cannot share one Component branch, the same reason LayoutParticipant is shaped this
    way. Reaches the component through asComponent().
*/
class ParameterEditable
{
public:
    virtual ~ParameterEditable() = default;

    /** This widget as a component, so the contract can position a popup over it. */
    [[nodiscard]] virtual juce::Component* asEditableComponent() = 0;

    /**
        The parameter this widget edits, or nullptr if it currently edits none.

        Nullable rather than a reference because a widget can be built before its parameter is
        known -- plan D's harmonic bars are wired from outside after construction.
    */
    [[nodiscard]] virtual juce::RangedAudioParameter* getEditableParameter() = 0;

    /**
        Opens the parameter popup over this widget, and returns whether one was opened.

        Message thread only. Does nothing and returns false when getEditableParameter() is null.
        The popup is created here, parented to the component's top-level component, and destroyed
        when it dismisses -- so nothing is held between raises.
    */
    bool raiseParameterPopup();

protected:
    /**
        Call from mouseDown() to handle the right-click raise.

        Returns true when the event was a popup raise and the caller should not process it further.
    */
    bool handleParameterPopupClick(const juce::MouseEvent& e);
};
```

`raiseParameterPopup()` and `handleParameterPopupClick()` are **concrete** on the contract, not pure
virtuals — the same reasoning that made `LayoutParticipant` an abstract base rather than a pure
interface: helpers built on the getters belong in one place, or each family reimplements them and
they drift.

**Contract once done:** any widget implementing the two getters gains the raise gesture with no code
of its own beyond one line in `mouseDown`.

- [x] Create `src/Graphics/Components/ParameterEditable.h` / `.cpp`, beside `LayoutParticipant`.
- [x] Implement `raiseParameterPopup()` — build a `ParameterPopupComponent`, position it (Chapter 3), `top->addAndMakeVisible(...)`, `toFront(false)`, and hold it in a `std::unique_ptr` released on dismissal.
- [x] Implement `handleParameterPopupClick()` — true only for `e.mods.isPopupMenu()`, which is the cross-platform right-click test rather than a raw button check.
  - Returns true whether or not a popup actually opened. The gesture was a right-click either way, and letting it fall through to a drag would be worse than doing nothing.
- [x] **Added: a third getter, `getEditableTempo()`.** The sketch had two. A typed note value has to resolve against the host's BPM, and this contract must not reach for a global to get one — so the tempo is asked of the widget, nullable and defaulted. See the wiring note below.
- [x] `docs/structure.md` — add the file.
- [x] Commit. *(Folded into Chapter 2's — the contract has no consumer until the popup exists, so committing it alone would have been a commit nothing could exercise.)*

### The tempo had to be routed, and the plan did not say how

`ParameterFormats::parse()` needs a BPM for note values, but no widget had any route to a
`TempoSource`: `KnobComponent` and `TextLabelDraggableComponent` deliberately hold no
`ParameterRegistry`, which is what keeps them project-agnostic. The chain built here is the
lightest one that reaches:

- `ParameterRegistry` now **stores** the `const TempoSource&` it was already being handed, and vends
  it. Three lines, and the member is declared before `apvts` so it binds first.
- `KnobComponent` and `TextLabelDraggableComponent` take a **nullable, defaulted**
  `const TempoSource*`. Every existing call site keeps compiling; only an owner whose parameter can
  take a note value passes one.
- `AhdsrComponent` passes it, because the envelope's four times are the only parameters in the
  plugin a note value means anything on.

**Rejected: threading a `TempoSource&` through every component constructor** (a wide diff for one
consumer) and **a global or singleton tempo** (which `conventions.md` reserves for open-ended
per-key registration, and which would put plugin state behind a `Graphics/` widget's back).

## Chapter 2 — `ParameterPopupConfig` and `ParameterPopupComponent`

The popup shows three things, one of them editable:

```
Decay
[ 500.00 ]  ms
0.10 - 16000.00
```

**Name**, from `parameter.getName()` — mandatory, because plan D's harmonic bank puts 1024
near-identical bars side by side and positional context alone cannot say which one you clicked.
**Value field**, a `TextEntryComponent` from plan B, seeded with `parameter.getText(...)` and showing
`parameter.getLabel()` beside it. **Range hint**, both endpoints run through the same formatter —
nearly free once the parameter owns its formatting, and exactly what someone typing a number needs.

Nothing else in v1. **Rejected: a reset action** (already double-click on every in-scope family) and
**copy/paste of a value** (a small system of its own — what does pasting a dB value into a
millisecond parameter mean? — and nothing else in the plugin has one).

Note the standing consequence of Chapter 3's trigger decision: right-click is now spent, so **this
popup is the home for future per-control actions** (reset, MIDI learn, and §4.6's modulator list)
rather than a context menu. Design its layout so a second section can be added below the value row
without moving the value row.

**Naming:** `ParameterPopupComponent` matches §4.6's own vocabulary ("the per-parameter popup"), so
the code and the vision doc use one word for one thing, and it stays correct once the modulator list
moves in. *Rejected:* `ValueEntryPopupComponent` (a misnomer the moment the modulator list lands) and
`ParameterEditorComponent` (collides with both `PluginEditor` and `juce::TextEditor` in a file that
will include both).

It is a **Unit** — a composite of `TextLabelStaticComponent`s and one `TextEntryComponent` — so its
config lives in `Graphics/Configs/Units/` and holds child keys for its parts, the way `TuningConfig`
and `PresetBrowserConfig` do.

**A screenshot-harness constraint, not an optional nicety:** `ScreenshotTestRunner` renders each
component in isolation from a real `AddictiveAudioProcessor`'s parameters. So the popup **must be
constructible standalone** from `(ConfigKeys::ParameterPopupType, juce::RangedAudioParameter&)` and
renderable without being parented. `raiseParameterPopup()` is then only "construct it, then parent
it" — not a second construction path.

- [x] Create `ParameterPopupConfig.h` — colours, font keys, the child `TextEntryType` and `TextLabelStaticType` keys, fixed size, margin and padding keys, `operator== = default`, `@param` docs on constructor and class.
  - **Three `TextLabelStaticType` keys, not one.** The name, the unit and the range say different things and have to read differently; one shared key would have made them one size and one colour. Their colour roles go down a `Text_header` → `Text_main` → `Text_alt` ladder, which is the order the three lines are actually read in.
  - No font keys: a `TextLabelStaticConfig` already carries its own font and height, so the popup's config holds the *label keys* and lets each label's own config answer for its type.
- [x] Add `ParameterPopupType` and its `StateColorType` keys to `ConfigKeys.h`; wire `ConfigFactory`; ~~add colours to `res/Skins/Default.json`~~.
  - **The skin needed no change, and the checkbox rests on the same misreading plan B's did.** `Default.json` holds `ColorManager::Type` *roles*, not `StateColorType` keys — a new key points at an existing role. Both plans carried this; worth noticing that the same wrong assumption survived two grilling sessions.
- [x] Create `src/Graphics/Units/ParameterPopupComponent.h` / `.cpp`.
  - [x] Constructor takes `(key, parameter)`; holds the parameter by reference and the config by reference. **Plus a nullable `const TempoSource*`** — see Chapter 1's wiring note.
  - [x] Registers as a `juce::AudioProcessorParameter::Listener` so the field follows an external change while open — repaint hopped to the message thread via `MessageManager::callAsync` with a `SafePointer`, exactly as `KnobComponent` and `TextLabelDraggableComponent` already do.
    - **Plus a `committing` guard the plan did not anticipate.** Writing the parameter fires this same listener, which would otherwise reseed the field with the clamped value while the user is still looking at what they typed and the popup is dismissing.
  - [x] Deregisters in the destructor.
  - [x] Exposes `std::function<void()> onDismiss`, mirroring `MenuListComponent`'s dismissal shape.
- [x] Add the `ConfigFactoryTests` get/set pair and a `ScreenshotTestRunner` entry with a unique `keyName`.
- [x] **Added:** `src/Tests/UnitTests/ParameterPopupComponentTests.cpp`, 11 cases. The manual checks below cannot be performed here, so everything reachable without a window is covered instead: seeding, plain numbers, a value retyped with its unit, clamping, three refusals, a note value, a note value refused on a non-duration, Escape, click-away, and an integer parameter. Driven through the popup's own child components and its public `onReturnKey`/`onEscapeKey`/`onFocusLost` — **which needs no keyboard focus**, and is the only reason a suite is possible at all.
- [x] Run the unit and screenshot suites; inspect and approve the new baseline.
- [x] Commit.

## Chapter 3 — trigger, positioning, lifetime

**Trigger: right-click opens the popup directly.** With double-click already spent on reset-to-default
across all three families, right-click is the route producers already know from Vital and Serum, and
it needs no modifier to learn. Three alternatives were rejected. *Alt+click* reads straight off
`conventions.md`'s "Alt = alternative action" rule and would have left right-click free, but costs a
modifier the user must discover. *Right-click into a small menu with a "Type value…" entry* is more
extensible, but puts two clicks on the plugin's most common precision action. *Shift+click*, which
§4.6 was leaning toward, collides with `conventions.md` line 357 — Shift is **reserved plugin-wide for
modulation-related interactions on a parameter control**, which is precisely this surface — and would
have needed that convention amended in the same commit.

Because the trigger is right-click and not a modifier, note in `conventions.md` that right-click on a
parameter control is now **taken**, so a later per-control context menu has to live inside this popup.

**Positioning and lifetime** copy `MenuListComponent`, which already solved the identical problem:
`anchor.getTopLevelComponent()` → `top->addAndMakeVisible(this)` → `toFront(false)`, escaping the
clipping of whatever panel the control sits in, and clamping to the window so a popup raised near an
edge stays fully visible.

The popup is **created on demand and destroyed on dismissal** — the same shape as
`MenuDropdownComponent` owning its `MenuListComponent`. No global state, nothing to reset when an
editor is closed and reopened, and a second right-click elsewhere dismisses the first by landing
outside it. *Rejected:* a single instance owned by `PluginEditor` (needs a route from the mixin to
`PluginEditor` — either a reference threaded through every constructor or a lookup assuming the
top-level component's type) and a **singleton manager** (`conventions.md` reserves that pattern for
open-ended per-key runtime registration, and singleton UI state outlives an editor being reopened).

- [x] `KnobComponent::mouseDown` and `TextLabelDraggableComponent`'s mouse handling call `handleParameterPopupClick(e)` first and return early when it returns true — so a right-click never starts a drag gesture.
  - **`TextLabelDraggableComponent` could not do this, and the plan's "mouse handling" hid the problem.** `BaseInteractiveComponent`'s four mouse handlers are `final`, so there is no `mouseDown` to put the call in. The base gained a third callback, **`onMouseDown`, the first one carrying the event** — `onClick` cannot serve, since it has no `MouseEvent` and so cannot tell a right-click from a left one. That is the escape hatch that base already documents ("wire a callback rather than reaching for an override"). **Rejected: un-finaling `mouseDown`**, which would have matched the slider sibling but introduces its forgot-to-chain hazard to a family with more descendants.
  - **Both `mouseDrag` overrides now refuse a right-button drag as well.** JUCE applies no drag threshold, so one unnoticed pixel of movement while right-clicking would have moved the value as well as opening the popup over it.
- [x] Verify no host change gesture is opened by a right-click: `KnobComponent::mouseUp`'s `dragging` guard already keeps begin/end matched, and an unmatched end is something JUCE asserts on in debug builds.
- [x] Position the popup below-left of the anchor's screen bounds, clamped to the top-level component, mirroring `MenuListComponent`'s clamping.
- [x] `onDismiss` releases the `unique_ptr` — but **not** from inside a callback the popup is still executing; hop through `MessageManager::callAsync` if needed.
  - The hop needed a guard the plan did not name: it opens a window in which the widget could be destroyed, and `ParameterEditable` is not a `juce::Component`, so it cannot be `SafePointer`-tracked. The pointer is taken on the raising *component* instead, which amounts to the same guarantee.
- [x] ~~Manual verification in the standalone build: right-click each AHDSR knob, each AHDSR value label, and each tuning field.~~ **Lifted to `2026-08-24_typed-input-d-harmonic-bank.md` § 5.2.**
  - Nothing automated can cover it: the screenshot harness renders every component as its own top-level component, which is exactly the case `raiseParameterPopup()` refuses. The outside-click gap is carried into § 5.2 as a judgement to make with the build in hand.
- [x] Commit.

## Chapter 4 — commit semantics and parsing

Settled: **Enter commits, Escape cancels, clicking away commits.** That is how text fields behave
everywhere else, and `conventions.md` states that matching an established convention needs no reason
while deviating does. *Rejected:* click-away cancels (safer against accidents, but "I typed it, clicked
back on the knob, and nothing happened" is a confusing failure) and live commit per keystroke (typing
`500` passes audibly through 5 and 50, and hands the host a gesture per keystroke).

The commit is **one complete host gesture** — `beginChangeGesture()`, `setValueNotifyingHost()`,
`endChangeGesture()` — exactly as `mouseDoubleClick`'s reset already is.

Parsing goes through plan A's `ParameterFormats::parse()`, which returns `std::optional`. That is why
it exists as a UI-facing entry point separate from JUCE's `valueFromString`: the popup can **refuse**.

- Parse succeeds → clamp to the parameter's range, commit as one gesture, dismiss.
- Parse fails → **do not** commit, **do not** dismiss; leave the text as typed so the user can see it
  did not take. Escape still cancels out.
- Out of range is not a failure — `20000` on a 16-second time commits 16000. Clamping matches what
  dragging already does, so typed and dragged input behave alike.
- A typed unit is ignored: `500`, `500ms` and `500 ms` all mean the same thing. This matters
  specifically because plan A made the fields *print* their unit, so retyping what you just read must
  work.
- On a millisecond parameter, note values parse: `1/8`, `1/4T`, `1/2d`, `3/16`, case-insensitively.
  **The conversion is one-shot at commit** — `1/8` at 120 BPM writes 250 ms and the parameter stays an
  ordinary free-running time. It does not become tempo-synced, and a later tempo change does not move
  it. *Rejected:* switching the parameter into a live tempo-synced mode, which is a real system of its
  own (per-parameter sync state, preset serialization for it, the audio thread reading tempo per block,
  the label printing `1/8` instead of ms, and a defined way back to free mode) and belongs in its own
  plan. *Also rejected:* keeping the note string on display while the value stays fixed ms — display
  state that must be invalidated on drag, preset load, host automation and tempo change, with nothing
  enforcing it stays truthful.
- BPM comes from plan A's `TempoSource::getBpmOrFallback()`, read on the message thread at commit.

- [x] Wire `onReturnKey`, `onEscapeKey` and `onFocusLost` on the field to commit / cancel / commit.
- [x] Implement the parse-clamp-commit path, including the refuse-and-stay-open branch.
  - **The unit has to be recovered from what the parameter prints.** A parameter owns its unit as a display *string*, not as a `ParameterFormats::Unit`, so the popup matches the string back to the enum. An unrecognised suffix falls back to `Normalised` — a plain number. Nothing in the plan anticipated needing this inverse, and it is the one place the parameter-owns-its-presentation design leaks.
- [x] ~~Manual verification: type a plain number, a number with its unit, an out-of-range number, `1/8`, `1/4t`, `1/2D`, and `abc`. Confirm the host shows one automation event per commit.~~ **Lifted to `2026-08-24_typed-input-d-harmonic-bank.md` § 5.3.**
  - **The behaviour half is already covered by `ParameterPopupComponentTests`**, which asserts every case in that list on real parameters. What genuinely remains is the **automation-event half**, which needs a DAW: nothing here can observe what a host records.
- [x] Commit.

## Chapter 5 — documentation

- [x] Write the three new `docs/human-documentation/` docs. Record in `ParameterPopupComponent.md`: the graph exclusion **and its stated reason**; the three rejected triggers; the rejected in-place and shared-entry surfaces; and the rejected tempo-sync behaviour.
  - **Seven existing docs were stale too**, none of them named by the plan: `KnobComponent.md`, `TextLabelDraggableComponent.md`, `BaseInteractiveComponent.md`, `ParameterRegistry.md`, `Components/_module.md`, `Units/_module.md` and `structure.md`.
- [x] `docs/conventions.md` — right-click on a parameter control is taken by the popup; Enter/Escape/click-away commit semantics as a plugin-wide rule for typed fields; `ParameterEditable` recorded alongside `LayoutParticipant` in the component-family entry.
- [x] `docs/glossary.md` — "parameter popup" as the project's name for the I5 surface.
- [x] `docs/plugin-vision.md` §4.6 — replace the "*leaning Shift+click … finalize in-interface*" note with the settled trigger, and record that the popup's value-editing half now exists.
- [x] `docs/lessons.md` — ~~anything learned about JUCE focus behaviour inside a host~~.
  - **Nothing was learned about that, because nothing exercised it.** Writing one anyway would have been inventing a finding. The lesson recorded instead is the real one this chapter produced: a class holding a `unique_ptr` to a forward-declared type needs **both** its constructor and its destructor out of line, and MSVC's error text names only the destructor.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py` both clean.
- [x] Commit.

---

## Known issues

- **Two manual passes are outstanding and now live in `2026-08-24_typed-input-d-harmonic-bank.md` § 5.2 and § 5.3**: the
  raise gesture with window-edge clamping, and the one-automation-event-per-commit check in a DAW.
- **The popup has no outside-click watcher.** It dismisses on Enter, Escape, or the field losing
  focus — so a click elsewhere works only through focus loss. `MenuListComponent` has an
  `OutsideClickWatcher` for exactly this and could lend its shape if the manual pass says it is
  needed.
- **Two popups can exist at once.** Each raiser owns its own, so right-clicking a second control
  without dismissing the first would leave both up. Focus loss makes that unlikely in practice
  rather than impossible.
- **The unit is recovered by string-matching `getLabel()`**, which holds only because
  `ParameterFormats` is the only thing that sets labels today. A parameter labelled from anywhere
  else parses as a plain number, silently.
- **The popup's fixed size is authored against the widest range string that exists now.** A longer
  range line or a longer parameter name would overflow rather than resize it — and the
  widest-value screenshot baselines cover the *fields*, not the popup. **Plan D is where this
  bites**, since 1024 harmonics mean names like `Harmonic 1024 Volume`.
- **`onFocusLost` committing is settled for one consumer.** If plan D's bars want different
  behaviour, the choice should be revisited plugin-wide rather than per owner.

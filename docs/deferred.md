# Deferred

Things that are **known, understood, and deliberately not being worked on**. This is not a backlog of
everything outstanding — a plan's own "Known issues" section holds that while the plan is live. An item
arrives here only once the developer has looked at it and decided *not now*, which is what separates it
from something merely unfinished.

Each entry records what it is, **why it was deferred**, and what a future fix has to survive. That last
part is the reason the file exists: the reasoning behind a decision not to act decays exactly as fast as
the reasoning behind an action, and is less likely to be reconstructable from the code.

Created 2026-08-23, at the close of the anchor-AHDSR plan.

---

## The envelope graph's time axis scrolls infinitely far right

**Status:** deferred 2026-08-23 — *"not enough of a bug to tackle now, but might be something we fix
later down the line."*

`AhdsrGraphComponent::viewStartMs` is clamped at zero but has no upper bound, so Shift+wheel keeps
scrolling into empty axis forever. The scrollbar's track grows to follow it, so the thumb shrinks toward
nothing rather than stopping. The fit action is the only way back.

**Why it is not simply "add a clamp".** The obvious bound — the envelope's own total — is a *moving*
bound: it changes whenever a stage duration changes. A view clamped to it would get dragged backwards
the moment a user zoomed in on the release tail and then shortened the decay, which is exactly the
yanking that `getViewRange()`'s stretching `extentMs` was designed to avoid. Declining that bad bound is
what left the axis unbounded; it was never a positive decision that unbounded is correct.

**What a fix has to survive:** the bound must not move when the envelope shortens under a scrolled-away
view. A limit expressed as *how much empty axis may follow the envelope* is the shape most likely to
work, since it is relative to the content rather than an absolute end.

---

## The null tester cannot render a release tail

**Status:** noted 2026-08-23 as work to do later, with a settled shape.

The null-test fixture format sends a **note-on and never a note-off**, so every audio baseline covers
attack, hold, decay and sustain — and none of them covers **release**, which is the most stateful part of
the envelope and the part with the most recently changed voice-lifetime logic behind it. The release is
currently guarded by unit tests alone.

**The agreed addition:** give a test case a **fade-out length** — the amount of time the runner keeps
rendering *after* the note is released. A case would then specify its note duration and its fade-out
tail, and the baseline would capture the whole envelope rather than its first four stages.

**Why this shape rather than "send a note-off at time T":** a fade-out length says what the test is *for*
— capturing the tail — where a raw note-off timestamp leaves the tail's length implicit and easy to get
wrong when a release time changes. It also gives the runner something to validate: a fade-out shorter
than the release means the baseline silently truncates the thing it was added to test.

---

## `AhdsrConfig`'s own padding is never read

**Status:** noted 2026-08-23. Watch it as the modulator rack fills up.

`AhdsrConfig` names `AhdsrCard_Padding` (6 px on all four edges), but `AhdsrComponent` does not override
`getPaddingKey()`, so `PanelComponent`'s forwarding wins and the card actually uses `AhdsrPanel`'s
`Panel_Padding` — **3 px top, zero on the other three sides**. That is why the envelope graph runs
edge-to-edge across the card instead of sitting inside a 6 px band. The authored 6 px is a config field
that silently does nothing.

**Why it was not just fixed.** Honouring the intended padding moves every child in the card and changes
how it looks; that is a design decision rather than a bug fix, and the card currently looks acceptable.

**The developer's stated concern, which is the reason this is written down:** *"the interface looks OK
now, but I'm scared how it will look once we start adding actual modulation cards to the right."* The
anchor card sits alone in the dock today, so an edge-to-edge graph reads as deliberate. Once real
modulator cards sit beside it in the rack, the anchor card will be compared against neighbours that do
have padding — and an inconsistency that currently reads as a style may start reading as a mistake.

**So the trigger for revisiting is the first real modulator card, not a date.** At that point decide
deliberately whether the anchor card gets its 6 px band back, or whether the dead `paddingKey` is deleted
because edge-to-edge is what is actually wanted.

---

## The Overtone locked slot's phase-advance control

**Status:** deferred 2026-09-05, during the lower-bar grilling session — *"We might do a phase advance
implementation later but for now randomization and just standard phase is all that is required, defer
this as I like the idea, I just need to see how the interface looks before implementation of this
feature is added, to see if that module does not become too cluttered."*

§22.8's original sketch gave the Overtone generator's locked "basics" slot four controls: master phase,
phase randomization, **progressive per-note phase offset**, and harmonic count. The third is deferred;
the slot ships with three.

**What it would do.** Not an offset applied directly — that is what the Phase control already is. It is
a per-note *advance*: a counter increments on each note-on so that successive notes start progressively
further into the cycle, making repeated notes stop sounding identical without the randomness of the
Randomization control. Deterministic where randomization is not, which also makes it null-testable
without a seed.

**Why it is deferred, and why that reason is not "no time".** The developer wants to look at the
assembled module before adding to it. Three controls sit as three ~56 px columns in the slot's ~169 px
of content; a fourth drops every column to ~42 px. So the deferral is a legibility judgement waiting on
evidence, and the evidence is the interface existing — which plan 1 of the lower-bar set produces.

**What a future implementation has to survive.**

- **It is a per-voice-tail control, not a cook control.** Like randomization, its value differs per note,
  so it applies at note-on after the shared cook — not in `recookArrays()`. Putting it in the cook would
  make every note identical, which is the exact opposite of its purpose.
- **The counter needs a defined reset.** Never resetting means the advance is a function of how long the
  session has been open, which is not reproducible and would break null testing. All-notes-off, a preset
  load, and render start are the candidate reset points; none has been chosen.
- **It interacts with Randomization.** Both offset the same per-note phase. Decide whether they sum, or
  whether one supersedes the other, before either is wired — two independent offsets on one quantity is
  the kind of thing that reads fine in code and is incomprehensible at the interface.
- **The clutter question is the gating one.** If the answer is that a fourth column does not fit, the
  honest options are a different home for it (the pop-out editor the locked slot does not currently
  have) or dropping it — not shrinking every column to make room.

---

## The global scale step has no way to express "reacts to height"

**Status:** deferred 2026-09-10 — *"IDK how the implementation is done and if we will be in trouble if in
the future we do need a component that reacts to height or even only to height and never width, maybe
this means a redesign is needed later."*

`GlobalScaleManager` holds **one float**, derived from `editorWidth / Constants::width` alone since
2026-09-10, and `BaseComponent::layoutRow()` applies it as a single uniform `AffineTransform::scale()`
to every fixed-axis child. There is no per-axis step and no second step, so a component that wants to
respond to the window's height has nothing to read — `updateFromEditorWidth()` is not handed one.

**Why the height ratio was dropped rather than kept as a fallback.** The tab area became vertically
scrollable in the same session, so a window too short for its contents already had an answer; leaving
the old `min(widthRatio, heightRatio)` in place meant such a window both scrolled *and* shrank, which is
one question answered twice. Nothing outside the tab area flexes with the window's height today — the
tab row, the separator, the dock and the keyboard strip are all authored pixel heights — so there is
currently nothing for a height ratio to protect.

**What a fix has to survive.** Three constraints, and the third is the one that makes this a redesign
rather than a parameter:

- **One application point.** A uniform scale cascades to children for free, so two levels of the tree
  each computing a step would multiply their factors. That is why there is one number and one
  `layoutRow()` (settled 2026-07-12), and any per-axis scheme has to keep that property.
- **A non-uniform scale is not the answer.** Scaling x and y by different factors distorts type, circles
  and stroke widths — knobs stop being round. Whatever "reacts to height" means, it is not
  `AffineTransform::scale(sx, sy)` with `sx != sy`.
- **It must not re-create the double answer.** A height-driven step and a vertical viewport over the
  same region will disagree; whichever arrives has to say which region it governs, rather than being
  editor-wide the way this one is.

**The likely shape, not a decision:** the step becomes *per region* rather than editor-wide — a scrolled
region takes its step from width, and a region that must fit without scrolling takes its own from
whichever of its axes binds. That keeps one factor per component while letting two regions differ.

---

## The on-control overlay does not say which modulator it belongs to

**Status:** deferred 2026-09-23 — reported as "assignments are not drawn after loading an earlier
state", then withdrawn as a misunderstanding of how modulator focus works.

The overlay a control draws shows the assignment of the **focused** modulator only, so a control with
an assignment from a modulator that is not focused draws nothing — which is indistinguishable on
screen from having no assignment at all. Nothing was broken by the load; the modulator the assignment
belongs to simply was not the armed one.

**Why it is not being fixed now.** The answer is an interface decision rather than a code one: it needs
a mark that reads as "assigned, but by someone else" without competing with the band the focused
modulator draws, and that is a question for the interface design once it settles rather than one to
answer with a colour picked in isolation.

**What a fix has to survive.** The overlay's current meaning has to stay unambiguous: whatever marks a
non-focused assignment must not be mistakable for a focused one at a glance, or the overlay stops
answering the question it exists for. It also has to survive a control carrying assignments from
several modulators at once, which is the ordinary case rather than an edge one.

---

## The OvertoneEngine SIMD optimisation

**Status:** deferred 2026-10-06 — *"benchmark only for now"*, since all three lags were Debug-only and vanished in the Release VST3.

The 10–20× rewrite of the harmonic loop (per-voice chunked render, AVX2 split accumulators, per-chunk control reads) waits until the Release benchmark shows a problem, most likely once the harmonic effects chain lands.

**What a fix has to survive:** the algorithm and its sound stay exactly as they are — same two-pole recurrence in `double` — because the developer likes the sound and only wants it faster.

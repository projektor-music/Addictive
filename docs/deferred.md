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

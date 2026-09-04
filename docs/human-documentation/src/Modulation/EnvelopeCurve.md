# EnvelopeCurve.h

## Related docs
- Sibling constants-and-ranges file whose header-only, no-owner reasoning this file follows: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- Where its three tension parameters are registered: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- [`docs/conventions.md`](docs/conventions.md) — "Code comments" (the three-surface split this file's contracts follow), and the flat per-tab section-folder rule (why `src/Modulation/` exists only now).
- [`docs/glossary.md`](docs/glossary.md) — **tension** and **shape**, which are two names for this file's one number.

## Role
A header-only class -- a named scope with a deleted constructor, never instantiated -- holding the single bend function every envelope stage is both drawn with and rendered from, plus its closed-form inverse.

## Design reasoning

**The file exists to have exactly one implementation of the curve, and that is its whole justification.** Two things read a stage's shape: the DSP that produces the sound, and the painter that draws the graph. If they ever disagree, the graph lies about what you are hearing — the single worst failure mode an envelope editor has, and one that no test on either side alone would catch. So the curve depends on neither, and both call in. A second implementation on either side would be a defect even if it were correct the day it was written.

**The function.** For a stage phase `t` in `[0,1]` and a shape `s` in `(0,1)`:

```
y(t, s) = t*(1 - s) / (s + t - 2*s*t)
```

Four properties earned it the job: the endpoints are exact, `s = 0.5` is exactly linear and every `s` in range is monotone, `y(0.5) = 1 - s` so the curve's midpoint height *is* the parameter, and it is its own inverse in its second argument — solving for `s` returns the same expression with `y` where `s` stood. Together those mean dragging the curve needs no solver, no iteration and no approximation: one divide answers both "how high is this curve here" and "what shape passes through here".

**Rejected: the exponential-recurrence envelope** (`level += (target - level) * coeff`, the classic one-multiply-one-add analog-style shape). It is marginally cheaper per sample and it is what most synths do. It lost on two counts. It has **no closed-form inverse**, so a dragged point must be solved for numerically. And its curve depends on sample rate through the coefficient, so the painter would have to reproduce the DSP's rate-dependent state to draw the same line — reintroducing exactly the two-implementations problem this file exists to remove. The rational bend costs one divide per sample and buys exact, rate-independent agreement between what is drawn and what is heard. At 32 voices that is 32 divides per sample, negligible beside the 512-harmonic recurrence already running per voice.

**The formula is not written the way it is stated, and the difference is load-bearing** (found during implementation, 2026-08-23). The plan specified `t(1-s)/(s + t - 2st)` and claimed its endpoints were exact "by construction rather than by floating-point luck". Transcribed literally, that claim is false: measured over 400 shapes in `float`, `y(1, s)` fails to equal exactly 1 for **232 of them**, because numerator and denominator are two independently rounded expressions that merely ought to agree. The implementation instead factors the denominator so the two *share* a term:

```
rising = t * (1 - s)
y      = rising / (s * (1 - t) + rising)
```

Algebraically identical — `s(1-t) + t(1-s)` expands to `s + t - 2st`. Numerically it is not: at `t = 1` the other denominator term is exactly zero, so the division is a value by itself and returns exactly 1; at `t = 0` the numerator is a literal zero. Both hold under any rounding mode, and stay true even if the compiler contracts the multiply-add into an FMA. Measured against the same 400 shapes, this form is exact at both endpoints for all of them, exact for `y(0.5, s) = 1 - s` for all of them, and bit-exact linear at `s = 0.5`. **The point generalizes past this file:** an "exact by construction" claim about floating point is a claim about a particular *arrangement* of the arithmetic, not about the identity it computes.

**The inverse is well conditioned in one direction only** (also found 2026-08-23, when the first version of the test suite failed). In exact arithmetic the map is its own inverse both ways round. In `float` it is not symmetric in practice:

- **Point to shape to redraw** — the graph's actual round trip, where the user drops a handle, a shape is stored, and the curve is redrawn — reproduces the dropped height to within **8e-06**.
- **Shape to height to shape** — recovering an authored shape from the height it renders to — is ill conditioned near phases 0 and 1, where the height barely moves as the shape does, so rounding is amplified back out. Worst measured error **0.165**, a sixth of the whole range.

Only the first direction is something the plugin does, so only the first is tested, and the header states the second as a caller warning rather than leaving it to be discovered. The first version of the test asserted the wrong direction, and would have been either brittle or meaningless.

**Clamping is what makes the arithmetic total, not a defensive habit.** `minShape`/`maxShape` (0.001 / 0.999) keep a shape strictly inside `(0,1)`, and every function clamps `phase` to `[0,1]` too. With both clamps in place the denominator `s(1-t) + t(1-s)` has two non-negative terms of which at least one is always positive, so it can never be zero — which is what lets each function *promise* a finite result instead of checking for one. Without the clamps the corners are genuine `0/0`: at `phase = 1` with `height = 1`, every possible shape passes through the asked-for point, so there is no answer to return. `shapeForPoint()` therefore clamps its *result* as well as its arguments, and always returns a shape that is legal to store.

**`shapeForPoint()` calls `apply()` rather than restating its arithmetic.** The involution means one implementation can answer both questions, and routing through it is what stops the two from drifting apart — the same argument that put the curve in its own file, applied one level down.

**The class knows nothing about stages.** The curve always runs 0 to 1; a stage that falls maps that progression onto its own levels itself. Nothing here knows a stage's direction, duration, or start and end levels. The consequence the graph must respect is that a falling stage's mid-handle height has to be converted back to a normalised 0..1 progression before `shapeForMidpointHeight()` sees it.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**Created 2026-08-23**, as the second chapter of the anchor-AHDSR work and the first file in `src/Modulation/`. Two things changed between the plan and the code, both recorded above and both found by implementing rather than by reading: the denominator's factoring (the plan's literal formula does not have the exactness the plan claims for it), and the one-directional conditioning of the inverse (the plan's test specification asserted the direction that does not hold).

**The folder is new too.** `src/Modulation/` did not exist before this file. Per the flat per-tab layout convention, a section folder is created when its section is first built rather than scaffolded speculatively — `Mix/` and `Effects/` remain uncreated for the same reason.

## Open questions / friction with Plugin-vision

- **`minShape`/`maxShape` are authored, not derived.** 0.001 and 0.999 are far enough from the endpoints to keep the arithmetic total and near enough to look extreme on screen, but nothing has yet checked how they feel at the end of a real drag. The approval gate at the end of the interface phase is the first chance to judge that.
- **This file names the number `shape`; the parameters name it `tension`.** Both are in the codebase now (`ampEnvAttackTension` versus `EnvelopeCurve::apply`'s `shape` argument). The split is deliberate — a *tension* is what the user adjusts, a *shape* is what the maths takes — but it is one concept under two names, which is exactly the kind of thing that reads as an inconsistency to someone meeting it later. Recorded in the glossary rather than resolved.
- **Nothing consumes it yet.** Until the DSP and the graph both call in, the property this file exists to guarantee — that the drawn line and the heard envelope agree — holds by construction rather than by verification. Its unit tests compile it and pin its maths; they cannot check that agreement itself.

## Reference

All members are `static constexpr` data and `static` functions of `class EnvelopeCurve`, whose constructor is deleted.

- `constexpr float linear = 0.5f` — the shape value producing an exactly straight line.
- `constexpr float minShape = 0.001f` / `constexpr float maxShape = 0.999f` — the shape bounds; what keeps the arithmetic total rather than a matter of taste.
- `float apply(float phase, float shape)` — the curve's height at `phase`. Exact at both endpoints, monotone, clamps both arguments. One divide; intended for per-sample-per-voice use.
- `float shapeForPoint(float phase, float height)` — the shape whose curve passes through the given point. Delegates to `apply()`, since the map is its own inverse, and clamps its result into the legal shape range.
- `float shapeForMidpointHeight(float height)` — `shapeForPoint(0.5f, height)`, which is `1 - height`. The mid-handle drag, the only one the graph offers.

## Source files

**Documents this file:**
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)

**Related — source for files this doc refers to:**
- [`src/Tests/UnitTests/EnvelopeCurveTests.cpp`](src/Tests/UnitTests/EnvelopeCurveTests.cpp)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)

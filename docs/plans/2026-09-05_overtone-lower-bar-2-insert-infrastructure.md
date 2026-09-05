# Overtone lower bar — 2 of 4: insert infrastructure

## ⛔ DO NOT START THIS PLAN YET

This is the **second** of a four-plan set written in one grilling session on 2026-09-05. The order is
fixed and this plan depends on the first having landed:

1. `2026-09-05_overtone-lower-bar-1-frame-and-locked-slot.md` — **do this one first**
2. **this plan**
3. `2026-09-05_overtone-lower-bar-3-floating-windows.md`
4. `2026-09-05_overtone-lower-bar-4-remap-insert.md`

All four share a date, so "the most recently touched plan is active" cannot distinguish them. Plan 1
is active until its own Status section says otherwise.

## Status

**NOT STARTED.** Written 2026-09-05.

- **Blocked on:** plan 1, which creates `HarmonicChainComponent` and the cook/tail pipeline this plan
  extends.
- **One decision to confirm before Chapter 1** — see "The proving effect" below.

---

## What this plan builds, and why it comes before floating windows

Everything an insert chain needs except the effects themselves and the windows their editors live in:
the parameter blocks, the domain state describing which effect sits where and in what order, the
compact slot face, the effect picker, and drag-to-reorder.

It comes before the floating-window plan because none of it needs a window. The compact face carries
the target toggles and the depths, and those are the controls that make the chain *readable* — which
is the half the developer said they would judge visually.

---

## The proving effect — confirm before starting

**The problem.** With no effect types in the library, no slot can ever be occupied, so the face this
plan builds cannot be seen on screen or tested end-to-end — only in isolation against a stub.

**Recommendation: ship one effect with this plan — `Scatter`.** Per-harmonic phase randomization: each
harmonic draws its own offset on top of its drawn phase, scrambling the waveform while leaving the
spectrum identical. It is the right first effect for three reasons:

- It has **no parameters of its own** beyond the three depths already on the face, so it needs no
  floating editor and is fully usable before plan 3 exists.
- It is the home the grilling session already designated for per-harmonic scrambling, when the locked
  slot's randomization was settled as one-roll-per-note. §22.8 lists a "random" harmonic effect as a
  candidate, and this is it.
- It exercises all three targets honestly — phase primarily, but scattering volume and ratio are both
  meaningful and prove the target machinery rather than stubbing it.

**The alternative** is to build the face with nothing placeable, verify it against a test-only stub,
and see it on screen for the first time in plan 4. That is cheaper by one small effect and worse by a
whole plan's worth of feedback delay.

**This adds an effect type to the library and so is the developer's call, not the planning session's.**
Confirm before Chapter 1. Everything else in this plan is unaffected either way.

---

## Decisions this plan inherits

From the 2026-09-05 grilling session; full reasoning in `docs/plugin-vision.md` §22.8.

- **Parameter blocks are identities, not chain positions.** `osc1_ins2_*` names a block an effect
  *owns*; chain order is separate domain state. This is what makes reordering automation-safe, and it
  was the developer's own correction to the planning session's assumption.
- **Naming is frozen now, allocation is not.** Parameters carry the oscillator index from the start
  (`osc1_…`) because renaming later breaks saved automation, but only oscillator 1's blocks are
  created, since only oscillator 1 exists.
- **The slot face is header + three columns of toggle-over-depth.** The toggle earns its place over
  "just set depth to 0" by preserving the depth value across an A/B.
- **Targets are volume / phase / ratio** — the three domain arrays, not §22.8's ambiguous
  "volume / pitch / frequency".
- **Drag-to-reorder is built now**, with a keyboard equivalent per §10.
- **Empty slots stay in place as grey "+" dummies** and the signal passes through them.

---

## Files to be touched

**Created**

| File | What it is |
|---|---|
| `src/Generate/Overtone/Inserts/HarmonicInsert.h` | The abstract insert: targets, depths, `apply()` into the cook |
| `src/Generate/Overtone/Inserts/HarmonicInsertType.h` | The library enum + display names + factory |
| `src/Generate/Overtone/Inserts/ScatterInsert.h/.cpp` | The proving effect, if confirmed |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | The compact face (occupied and empty states) |
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | Column widths, toggle sizes, dummy styling |
| `src/Tests/UnitTests/HarmonicChainStateTests.cpp` | Block ownership, order list, add/remove/reorder |
| `src/Tests/UnitTests/InsertSlotTests.cpp` | Face wiring: toggles, depths, buttons, empty state |
| `src/Tests/UnitTests/InsertReorderTests.cpp` | Reorder keeps parameter bindings intact |
| `docs/human-documentation/src/Generate/Overtone/Inserts/*.md` | Mirrored docs for the new folder |
| `docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md` | Mirrored doc |

**Modified**

| File | Change |
|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | 5 blocks × (3 depths + 5 generic params) for oscillator 1 |
| `src/Core/Parameters/DomainStateConfigs.h` | `osc1_chain_occupant` and `osc1_chain_order` entries |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | The cook walks the order list and applies each insert |
| `src/Generate/Overtone/Units/HarmonicChainComponent.h/.cpp` | Owns five `InsertSlotComponent`s; drag handling |
| `src/Graphics/Configs/ConfigKeys.h` | `InsertSlotType`, panel + colour keys |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | Registration, getter, setter |
| `docs/structure.md`, `docs/glossary.md`, `docs/conventions.md` | New folder, new terms, the block-identity rule |

---

## Chapter 1 — parameter blocks and chain domain state

The chapter that makes reordering safe. Everything else in the plan sits on top of the split it
establishes: **a block is an identity that owns parameters; a position is where that block currently
sits in the processing order.** Conflating the two is what would have made a reorder move automation
onto the wrong effect, which the developer flagged during the grilling session.

**Design pattern.** Fixed pre-allocated parameter blocks plus an indirection table in domain state.
Chosen over §4.3's shared claimed pool because the patcher needs a pool to bound an unbounded canvas,
whereas this topology is already a fixed 5-per-oscillator grid — a pool would add indirection to bound
something already bounded, and would make parameter identity depend on placement order.

### Parameters (APVTS)

Per block *b* in 1..5, for oscillator 1:

| ID | Range | Default |
|---|---|---|
| `osc1_ins{b}_depthVol` | 0 .. 100 % | 0 |
| `osc1_ins{b}_depthPhs` | 0 .. 100 % | 0 |
| `osc1_ins{b}_depthRat` | 0 .. 100 % | 0 |
| `osc1_ins{b}_p1` … `_p5` | 0 .. 1 normalised | per effect |

Five generic params per block is the authored budget. An effect maps its own controls onto `p1..p5`
and declares their display names and ranges; the APVTS entry stays generic so the count is fixed at
instantiation, which is what VST3 requires. 5 blocks × 8 = **40 parameters** for oscillator 1.

Depths are APVTS because they are exactly the continuous per-target amounts a producer automates.

### Domain state

| ID | Kind | Elements | Meaning |
|---|---|---|---|
| `osc1_chain_occupant` | Float (enum-as-float) | 5 | Which `HarmonicInsertType` block *b* holds; 0 = empty |
| `osc1_chain_order` | Float (int-as-float) | 5 | Block ids in processing order, right → left |

Both are domain state rather than APVTS under the tier rule: they are topology, not values a producer
automates — the same argument §4.3 makes for the patcher's cable graph.

`osc1_chain_order` holds **block ids**, so a reorder permutes this array and touches no parameter at
all. That is the entire mechanism, and it is worth stating plainly in the code comment: a reader who
does not see why the indirection exists will be tempted to remove it.

### Checkboxes

- [ ] **Tests first.** `src/Tests/UnitTests/HarmonicChainStateTests.cpp`:
  - [ ] A fresh registry has all five blocks empty and the order list as the identity permutation.
  - [ ] Placing an effect in block 3 sets only `osc1_chain_occupant[2]`.
  - [ ] Removing an effect clears its occupant and **leaves its depths untouched** (so re-placing the
        same effect type restores the settings — decide and document if this is wanted; if not,
        removal must clear them and the test asserts that instead).
  - [ ] Permuting `osc1_chain_order` leaves every occupant entry and every depth parameter unchanged
        — the automation-safety claim, tested directly.
  - [ ] Both entries round-trip through serialization.
- [ ] Declare the 40 parameters in `ParameterConfigs.h`.
- [ ] Declare the two domain-state entries in `DomainStateConfigs.h`.
- [ ] `run_unit_tests.py` green; existing null cases still bit-identical (nothing consumes any of this
      yet, so any drift here is a bug in the declaration).
- [ ] Commit.

---

## Chapter 2 — the insert abstraction and the engine's chain walk

`HarmonicInsert` is the interface every harmonic effect implements. It is deliberately narrow: an
insert transforms the three cooked arrays in place and declares which targets it can reach.

```cpp
class HarmonicInsert
{
public:
    virtual ~HarmonicInsert() = default;

    /** Which of the three targets this effect can reach. Ungettable targets grey out on the face. */
    [[nodiscard]] virtual TargetMask supportedTargets() const = 0;

    /** Display names for whichever of p1..p5 this effect uses; empty for the ones it does not. */
    [[nodiscard]] virtual juce::StringArray parameterNames() const = 0;

    /**
        Transforms the cooked arrays in place.

        Called from the audio thread inside the cook, so it must not allocate, must not lock, and
        must not look anything up by name. Depths are already resolved and passed in; an insert never
        reads a parameter itself.
    */
    virtual void apply(CookedArrays& arrays, const InsertDepths& depths,
                       const InsertParams& params) const = 0;
};
```

The engine's cook grows a middle stage. It becomes: copy domain state → walk the order list applying
each occupied block → apply the locked slot's phase and count → done. **The locked slot stays last**,
which is the signal order settled in the grilling session.

**Real-time contract.** `apply()` runs on the audio thread inside `recookArrays()`, which only runs
when the dirty check fires. Insert objects are constructed on the message thread when an effect is
placed and handed to the engine through a mechanism that does not tear — the simplest correct option
is a fixed array of pre-constructed instances (one per library type per block) with the occupant
selecting which is live, avoiding any audio-thread lifetime question. Do not allocate in `apply()`.

**Dirty check.** `ChainInputs` gains the 40 depth/param values and the two domain-state versions.
Note the consequence: touching any insert parameter re-cooks and, if phase or ratio moved, retunes
every sounding voice. That is the intended behaviour and it is the same cost tuning changes already pay.

### Checkboxes

- [ ] **Tests first.** Extend `OvertoneCookTests.cpp`:
  - [ ] An empty chain cooks to exactly the same arrays as plan 1 produced (the identity case).
  - [ ] A block at depth 0 is a no-op regardless of what the effect does.
  - [ ] Two blocks apply in the order the order list gives, not in block-id order — assert with an
        effect whose operations do not commute.
  - [ ] The locked slot's phase and count apply **after** every insert.
- [ ] Add `HarmonicInsert.h` and `HarmonicInsertType.h`.
- [ ] Add `ScatterInsert` (if confirmed) with its own unit cases: same spectrum, different waveform;
      depth 0 is identity; scatter is per-harmonic, not per-note.
- [ ] Extend the cook to walk the order list; extend `ChainInputs`.
- [ ] `run_unit_tests.py` green; add a null case with Scatter engaged and a fixed seed.
- [ ] Commit.

---

## Chapter 3 — the slot face

`InsertSlotComponent` has two states and draws both: **empty** (a grey "+" dummy) and **occupied**
(header plus three columns).

```
  empty                        occupied
+-------------------+        +----------------------------+
|                   |        | Scatter            [^][x]  |  20px header
|         +         |        +----------------------------+
|                   |        | [VOL] [PHS] [RAT]          |  latching toggles
+-------------------+        | 100%   45%    0%           |  draggable depths
                             +----------------------------+
                                ~58px  ~58px  ~58px
```

The toggles are latching `ButtonTextComponent`s — the pattern `OutputSectionComponent` already uses
for mute and invert, so no new component type. The depths are `TextLabelDraggableComponent`s. A target
the current effect cannot reach is **greyed and non-interactive**, which is §22.8's "only applicable
ones enabled".

**The header's pop-out button is new.** `HeaderComponent` already builds close, minimize and preset
browser as optional config-declared children; the pop-out is a fourth of the same kind. Adding it here
rather than in plan 3 keeps plan 3 about windows. **It is inert until plan 3** — for Scatter, which has
no parameters of its own, there is nothing for it to open, so it should be **absent** rather than
present-and-dead: an effect declares whether it has an expanded editor, and the header builds the
button only if it does.

Clicking an empty slot opens a flat effect list built on `MenuDropdownComponent`/`MenuListComponent`.
§4.3 specifies exactly that for adding effects, so this reuses it rather than inventing a picker — and
inherits the menu-placement fixes from the 2026-09-03 round, including the one where a narrow anchor
collapsed every row to "...". **Test the menu against this slot's real anchor width**, which is the
specific failure that round found.

### Checkboxes

- [ ] **Tests first.** `src/Tests/UnitTests/InsertSlotTests.cpp`:
  - [ ] An empty slot draws the dummy and opens the picker on click.
  - [ ] Picking an effect writes the occupant and the face switches to occupied.
  - [ ] A toggle latches, writes domain state, and **preserves its depth** across off→on.
  - [ ] An unsupported target is greyed and does not respond to clicks.
  - [ ] The picker menu renders full row text **at this slot's real anchor width**, not at a
        comfortable test width.
  - [ ] The remove button clears the occupant and returns the face to the dummy state.
- [ ] Add the pop-out button as a fourth optional `HeaderComponent` child, built only when the effect
      declares an expanded editor.
- [ ] Build `InsertSlotComponent` and `InsertSlotConfig`.
- [ ] Screenshot baselines: empty slot, occupied slot, slot with a greyed target.
- [ ] Commit.

---

## Chapter 4 — drag to reorder

Dragging a slot's header moves its block to a new position, permuting `osc1_chain_order`. Because
parameters bind to blocks, nothing about the automation changes — which is the whole reason the
indirection in Chapter 1 exists.

**Interaction.** Press on an occupied slot's header and drag horizontally; the dragged face follows
the pointer, the other slots shuffle to show the drop position, and the flow path re-renders on drop.
Dropping outside the bar cancels. Empty slots are valid drop positions.

**§10 requires a keyboard equivalent.** The slot header's menu carries "move left" / "move right",
which permutes the same array. That is not a lesser fallback — it is the accessible path, and it must
land in this chapter rather than being deferred, per §10's build-early anti-retrofit principle.

### Checkboxes

- [ ] **Tests first.** `src/Tests/UnitTests/InsertReorderTests.cpp`:
  - [ ] A reorder permutes `osc1_chain_order` and changes **no** occupant entry and **no** parameter.
  - [ ] Processing order follows the order list after a reorder (assert with non-commuting effects).
  - [ ] "move left" on the leftmost insert slot is a no-op, not a wrap.
  - [ ] A cancelled drag leaves the order list untouched.
- [ ] Implement the drag in `HarmonicChainComponent` (it owns the slots, so it owns the shuffle).
- [ ] Add "move left" / "move right" to the slot header menu.
- [ ] Screenshot baseline of a mid-drag state if the harness can hold one; otherwise note it as
      **not headless-testable** and say so explicitly rather than skipping quietly.
- [ ] Update `docs/structure.md`, the mirrored docs, and `docs/conventions.md` with the
      block-identity-vs-position rule — it is a convention, not a local detail, and §4.3's patcher
      will face the same question.
- [ ] `check_comments.py` and `check_doc_links.py` at 0.
- [ ] Commit.

---

## Known issues

*(Append anything found during implementation.)*

- An effect with its own parameters cannot expose them until plan 3 lands. `Scatter` sidesteps this by
  having none; the next effect will not.
- Whether removing an effect clears its depths or leaves them for re-placement is called out as an
  open sub-decision in Chapter 1 and needs an answer before that chapter's tests are written.

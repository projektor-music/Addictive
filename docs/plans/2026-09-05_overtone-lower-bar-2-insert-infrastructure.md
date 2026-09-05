# Overtone lower bar — 2 of 4: insert infrastructure

## Plan order

This is the **second** of a four-plan set written in one grilling session on 2026-09-05. The order is
fixed and this plan depends on the first having landed:

1. `2026-09-05_overtone-lower-bar-1-frame-and-locked-slot.md` — **do this one first**
2. **this plan**
3. `2026-09-05_overtone-lower-bar-3-floating-windows.md`
4. `2026-09-05_overtone-lower-bar-4-remap-insert.md`

All four share a date, so "the most recently touched plan is active" cannot distinguish them. This
plan's own Status section is the authority on where it stands.

## Status

**FINISHED 2026-09-05.** All four chapters implemented, tested and committed.

- **Plan 1 is finished** — `EffectsStripComponent` and the cook/tail pipeline this plan extends both
  landed and are committed.
- **Both open decisions are settled** (2026-09-05, by the developer) — see "Settled before Chapter 1"
  below. Nothing in this plan is waiting on an answer.
- **Chapter 1:** forty APVTS parameters (five blocks × three depths + five generic), the two chain
  domain-state entries, and `HarmonicChainState` — the one implementation of the block/position
  split. Nine unit cases, both halves neutered and watched to fail.
- **Chapter 2:** `HarmonicInsert` and `HarmonicInsertType`, the engine's chain walk as the pure
  static `cookHarmonicArrays()`, the forty cached parameter pointers and the grown `ChainInputs`.
  Six new cook cases against a non-commuting test stub, three neuterings.
- **Chapter 3:** the groundwork it turned out to need (insert metadata moved off `HarmonicInsert`
  onto `InsertDescription`/`InsertLibrary`; the target toggles' domain-state entry), then
  `InsertSlotComponent` and its config, the header's pop-out button and runtime title. Six unit
  cases, three screenshot baselines.
- **Last completed:** Chapter 4. The strip stopped painting placeholders and took five real slots,
  one per block; drag-to-reorder on a slot's header; and a right-click "Move left" / "Move right"
  menu. Six reorder cases plus a mirroring case in the layout suite, verified by three neuterings —
  one of which showed the reorder suite asserting through the very function it was testing, now
  restated as literals. Full unit suite green, every screenshot passing (six re-approved), all six
  null baselines bit-identical, both checkers at 0.
- **Next:** nothing in this plan. `2026-09-05_overtone-lower-bar-3-floating-windows.md` is the next
  of the set. **Read this plan's Known issues first.**
- **Not done, and deliberately:** the bar has still never been seen or heard outside the test
  harness. That judgement was owed before this plan started and is owed more now.
- **Drift noticed:** `HarmonicGlobalsConfig` and `EffectsStripConfig` have no mirrored docs, which
  breaks the one-doc-per-file rule. Left from plan 1 rather than fixed here — see Known issues.

---

## What this plan builds, and why it comes before floating windows

Everything an insert chain needs except the effects themselves and the windows their editors live in:
the parameter blocks, the domain state describing which effect sits where and in what order, the
compact slot face, the effect picker, and drag-to-reorder.

It comes before the floating-window plan because none of it needs a window. The compact face carries
the target toggles and the depths, and those are the controls that make the chain *readable* — which
is the half the developer said they would judge visually.

---

## Settled before Chapter 1

Two things were open when this plan was written. Both are now answered and neither is to be reopened.

**The shipping effect is the remap insert — plan 4 — and it is the only effect this set adds.** The
planning session floated a small parameter-free `Scatter` insert as a way to see an occupied slot one
plan earlier. That is **rejected**: the remap has been the effect designated to ship with the demo
since `docs/plugin-vision.md` was written, it is named as such twice there and again in this set's own
plan 4, and its behaviour was designed in detail during the grilling session. Adding a second effect
type to the library to shorten a feedback gap is not a trade the planning session gets to make.

The consequence is accepted deliberately: **this plan's slot face is verified against a test-only
stub insert, and the first effect a user can actually place appears in plan 4.** The stub exists only
in `src/Tests/`, never in the shipping library.

**Removing an effect clears that block's three depths to 0.** In the developer's words, *"the depth
knobs are part of the effect, so they die with the now removed effect, otherwise we would have a depth
of nothing being applied which makes no sense."* A depth is not a property of the slot, it is a
property of the effect occupying it, and a value describing an effect that is gone is meaningless
state. This does **not** contradict the face's target toggles preserving depth across an off→on — the
effect is still there in that case, which is exactly the difference.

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
| `src/Generate/Overtone/Inserts/HarmonicChainState.h/.cpp` | The block/position split: occupant, order, place/remove/reorder |
| `src/Generate/Overtone/Inserts/HarmonicInsert.h` | The abstract insert: targets, depths, `apply()` into the cook |
| `src/Generate/Overtone/Inserts/HarmonicInsertType.h` | The library enum + display names + factory |
| `src/Generate/Overtone/Inserts/InsertLibrary.h` | What the UI may know about an effect type, and the interface a slot holds |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | The compact face (occupied and empty states) |
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | Column widths, toggle sizes, dummy styling |
| `src/Tests/UnitTests/EffectsStripStateTests.cpp` | Block ownership, order list, add/remove/reorder |
| `src/Tests/UnitTests/InsertSlotTests.cpp` | Face wiring: toggles, depths, buttons, empty state |
| `src/Tests/UnitTests/StubHarmonicInsert.h` | A test-only insert so the chain can be exercised before plan 4 |
| `src/Tests/UnitTests/StubInsertLibrary.h` | A test-only library, so an occupied face can be built before plan 4 |
| `docs/human-documentation/src/Generate/Overtone/Inserts/_module.md` | The folder's module doc |
| `src/Tests/UnitTests/InsertReorderTests.cpp` | Reorder keeps parameter bindings intact |
| `docs/human-documentation/src/Generate/Overtone/Inserts/*.md` | Mirrored docs for the new folder |
| `docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md` | Mirrored doc |

**Modified**

| File | Change |
|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | 5 blocks × (3 depths + 5 generic params) for oscillator 1 |
| `src/Core/Parameters/DomainStateConfigs.h` | `osc1_chain_occupant` and `osc1_chain_order` entries |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | The cook walks the order list and applies each insert |
| `src/Generate/Overtone/Units/EffectsStripComponent.h/.cpp` | Owns five `InsertSlotComponent`s; drag handling |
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

- [x] **Tests first.** `src/Tests/UnitTests/EffectsStripStateTests.cpp`:
  - [x] A fresh registry has all five blocks empty and the order list as the identity permutation.
  - [x] Placing an effect in block 3 sets only `osc1_chain_occupant[2]`.
  - [x] Removing an effect clears its occupant **and resets its three depths to 0** — settled
        2026-09-05, see "Settled before Chapter 1". The depths belong to the effect, not the slot.
        Extended to the five generic parameters too, by the same reasoning.
  - [x] Permuting `osc1_chain_order` leaves every occupant entry and every depth parameter unchanged
        — the automation-safety claim, tested directly. Widened to snapshot **every** host parameter,
        not just this chain's forty.
  - [x] Both entries round-trip through serialization.
  - [x] Two cases the list did not ask for: the order list stays a permutation however it is
        shuffled, and an out-of-range block is ignored rather than corrupting the chain.
- [x] Declare the 40 parameters in `ParameterConfigs.h` and register them in `ParameterRegistry.cpp`.
- [x] Declare the two domain-state entries in `DomainStateConfigs.h`.
- [x] Add `HarmonicChainState` — the place/remove/reorder operations the tests above need. Not in the
      files table; see Known issues.
- [x] `run_unit_tests.py` green; `tests/audio/overtone_tests.json` still bit-identical at RMS
      0.000000 across all six cases.
- [x] Commit.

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

- [x] **Tests first.** Extend `OvertoneCookTests.cpp`:
  - [x] An empty chain cooks to exactly the same arrays as plan 1 produced (the identity case).
  - [x] A block at depth 0 is a no-op regardless of what the effect does — **and the same block at a
        raised depth does run**, so the case is a skip rather than a stub that never worked.
  - [x] Two blocks apply in the order the order list gives, not in block-id order — asserted with an
        effect whose operations do not commute, and with an explicit check that the two orders are
        distinguishable at all.
  - [x] The locked slot's phase and count apply **after** every insert — two separate cases, since
        the phase offset and the count truncation could be moved independently.
  - [x] One case the list did not ask for: a corrupt order list is skipped rather than indexed.
- [x] Add `HarmonicInsert.h` and `HarmonicInsertType.h`.
- [x] Add `StubHarmonicInsert` under `src/Tests/` — a deliberately non-commuting test insert (so the
      order-list cases below can actually detect a wrong order). It is test-only and is never
      registered in `HarmonicInsertType`.
- [x] Extend the cook to walk the order list; extend `ChainInputs`.
- [x] `run_unit_tests.py` green; all six existing null cases still bit-identical at RMS 0.000000.
      **No new null case here** — nothing placeable exists until plan 4, and the stub is test-only.
- [x] Commit.

---

## Chapter 3 — the slot face

`InsertSlotComponent` has two states and draws both: **empty** (a grey "+" dummy) and **occupied**
(header plus three columns).

```
  empty                        occupied
+-------------------+        +----------------------------+
|                   |        | Remap              [^][x]  |  20px header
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
rather than in plan 3 keeps plan 3 about windows. **It is inert until plan 3** — so an effect declares
whether it has an expanded editor, and the header builds the button only if it does, making the button
**absent** rather than present-and-dead for an effect that has nothing to open.

Clicking an empty slot opens a flat effect list built on `MenuDropdownComponent`/`MenuListComponent`.
§4.3 specifies exactly that for adding effects, so this reuses it rather than inventing a picker — and
inherits the menu-placement fixes from the 2026-09-03 round, including the one where a narrow anchor
collapsed every row to "...". **Test the menu against this slot's real anchor width**, which is the
specific failure that round found.

### Checkboxes

- [x] **Groundwork the chapter turned out to need**, committed separately:
  - [x] Move `supportedTargets()`/`parameterNames()` off `HarmonicInsert` onto `InsertDescription`,
        reached through the new `InsertLibrary` interface. The face is on the message thread and the
        engine's instances are private and audio-thread-owned, so nothing on screen could ask one.
  - [x] Declare `osc1_chain_target_enable`, the strided per-block target toggles no earlier chapter
        had storage for, and have the engine mask a disengaged target's depth to exactly 0.
- [x] **Tests first.** `src/Tests/UnitTests/InsertSlotTests.cpp`:
  - [x] An empty slot draws the dummy and opens the picker on click — asserted as **no children at
        all**, since an invisible control would still take that click.
  - [x] Picking an effect writes the occupant and the face switches to occupied.
  - [x] A toggle latches, writes domain state, and **preserves its depth** across off→on.
  - [x] An unsupported target gets **no controls at all** — painted, not disabled; see Known issues.
  - [x] The picker menu renders full row text **at this slot's real anchor width**, not at a
        comfortable test width.
  - [x] The remove button clears the occupant and returns the face to the dummy state — and the slot
        survives, which `PanelComponent::close()` would not have allowed.
- [x] Add the pop-out button as a fourth optional `HeaderComponent` child, plus a runtime title and
      per-instance visibility, since whether an effect has an editor cannot live in a config key.
- [x] Build `InsertSlotComponent` and `InsertSlotConfig`.
- [x] Screenshot baselines: empty slot, occupied slot, slot with a greyed target.
- [x] Commit.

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

- [x] **Tests first.** `src/Tests/UnitTests/InsertReorderTests.cpp`:
  - [x] A reorder permutes `osc1_chain_order` and changes **no** occupant entry and **no** parameter.
  - [x] Processing order follows the order list after a reorder (asserted with non-commuting effects).
  - [x] "move left" on the leftmost insert slot is a no-op, not a wrap — and "move right" on the
        rightmost, since the two ends are separate code paths.
  - [x] A cancelled drag leaves the order list untouched.
  - [x] Two cases the list did not ask for: an empty slot is a valid drop position, and an empty
        slot's header cannot be grabbed because there is none.
  - [x] A mirroring case in `EffectsStripLayoutTests`, stated with literals — see Known issues.
- [x] The strip takes five real `InsertSlotComponent`s, one per block, replacing the painted
      placeholders. Its placeholder painter and its two placeholder colour keys were deleted.
- [x] Implement the drag in `EffectsStripComponent` (it owns the slots, so it owns the shuffle).
- [x] Add "move left" / "move right" to the slot header menu, opened by right-click.
- [x] Screenshot baseline of a mid-drag state: **not takeable, and not skipped quietly.** The drag
      lives in mouse state, and the harness renders one idle component with no pointer — there is
      nothing to pose. Six existing baselines were re-approved for the real slots instead.
- [x] `docs/conventions.md` already carries the block-identity-vs-position rule, added in Chapter 1.
      `docs/structure.md`, the mirrored docs and the glossary updated here.
- [x] `check_comments.py` and `check_doc_links.py` at 0.
- [x] Commit.

---

## Known issues

*(Append anything found during implementation. This plan is finished; what is here is the first
input to whatever comes next.)*

**From Chapter 4, 2026-09-05.**

- **The drop target is the POINTER's slot, not the dragged face's centre**, which is not what this
  chapter describes. The face-centre version was written first and needs the centre reconstructed
  from a grab offset and a slot width; the two round in opposite directions, so a drop made exactly
  on a slot's centre landed one position out. Caught by the test, not by inspection.
- **The reorder suite was asserting through the function it was testing.** Its landing positions
  compared against `positionForSlotIndex()`, so neutering that mapping left the suite green. Now
  stated as literals, with the mapping itself asserted separately in the layout suite. This is the
  documented anti-pattern, produced again — worth expecting rather than assuming it is behind us.
- **The move menu is not a keyboard path.** §10's keyboard navigation does not exist, so what shipped
  is a pointer-driven right-click menu that will become keyboard-reachable when it does. The chapter
  called it "the accessible path"; today that would overclaim.
- **Right-click on a slot HEADER is now spent.** §22.6's per-parameter popup owns right-click on
  parameter controls; this is deliberately on the header, which is not one. Anything later wanting a
  slot context menu has to live inside this one.
- **The strip's placeholder colours and painter were deleted**, since every slot now draws its own
  empty state. Two `StateColorType` keys and three `EffectsStripConfig` fields went with them.
- **The insert slot's panel palette was wrong on first render** — `Background_2` where the locked
  slot uses `Background_1` — and the five insert slots came out visibly lighter than the locked one
  beside them. Only the screenshot showed it; nothing about the code said the two had to agree.
- **Six screenshot baselines were re-approved**, including the generator composition. They are the
  first pictures of the bar with real slots in it.
- **The slot's panel still resolves a hover colour nothing reaches.** The selected one now has an
  obvious use — marking the grabbed slot during a drag — and is still unused.

**From Chapter 3, 2026-09-05.**

- **"Greyed and non-interactive" is not what shipped: an unreachable target is ABSENT.** Nothing in
  the widget library has a disabled state, and adding one means a fourth `StateColorConfig` state on
  every config that has colours — a cross-cutting change for three labels. The column is painted as a
  dim label instead, which is also stronger: a control that exists but ignores clicks can be
  re-enabled by accident, and one that was never built cannot.
- **The chapter needed two things earlier chapters had not provided**, both committed ahead of the
  face: the insert metadata was on `HarmonicInsert` where the UI cannot reach it, and the target
  toggles had no storage at all. Neither was foreseen by the plan.
- **`PanelComponent` gained a protected `getHeader()`.** A slot has to retitle its header and rewire
  its close button, and the member was private. Read-only: nothing but `PanelComponent` may create,
  destroy or position the header.
- **`ButtonTextComponent` gained `getLabel()`**, so an owner holding several buttons from one shared
  config can address them by what they say rather than by child order.
- **Nothing places an `InsertSlotComponent` yet.** The strip still paints its five placeholders, so
  none of this is visible in the running plugin until Chapter 4 wires the strip to own five slots.
- **`HarmonicGlobalsConfig` and `EffectsStripConfig` have no mirrored docs**, which violates the
  one-doc-per-source-file rule. Left from plan 1; `InsertSlotConfig` has one, so the gap is now
  visible by contrast.
- **The occupied face's screenshots are posed through a test-only stub library.** Nothing about them
  is evidence that a real effect will look right, only that the face's own layout does.
- **Four more feel values, authored and untuned**: the slot's toggle height 14, depth height 18,
  column gap 4 and plus size 12 — the first three copied from the locked slot so the two line up.

**From Chapter 2, 2026-09-05.**

- **The chain walk is a pure static, not a method, and the chapter's sketch did not say so.** The
  cooked arrays are private and nothing reports them, so the ordering rules could only be asserted by
  handing the arithmetic its inputs directly. The rejected alternative — a test-only accessor onto
  the cooked arrays — would have made an intermediate stage of the chain observable from outside the
  engine, which the engine's own comment says must never happen. Same call plan 1 made, same reason.
- **The zero-depth skip is the WALK's rule, not the effect's.** `HarmonicInsert` therefore carries no
  neutrality requirement, and the stub is deliberately depth-independent so a walk that stopped
  skipping cannot hide behind an effect that fades itself out. Worth knowing before writing the
  remap: it never has to handle depth 0.
- **`InsertTargets` is three named booleans where the plan wrote `TargetMask`.** There are exactly
  three targets, they are not a growing set, and every consumer asks by name — a mask would buy only
  bit arithmetic. Recorded because "mask" is what a reader of the plan will look for.
- **`parameterNames()` is implemented with no consumer**, deliberately: the effect is the only thing
  that can say what its five anonymous values mean, and leaving the method out would mean the
  interface changing under the first effect that needed it.
- **A corrupt order list is tolerated, not repaired.** A duplicated entry runs one effect twice and
  drops another. The walk skips out-of-range entries and does nothing else; if a repair path is ever
  wanted, the walk is the wrong place for it.
- **Two files the table missed again**: `HarmonicInsert.h`'s value types are in that file rather than
  anywhere else, and `StubHarmonicInsert.h` was added to the table during Chapter 1's rewrite but the
  `_module.md` for the new folder was not. Plan 1's warning about the table still stands for
  Chapters 3–4.
- **The engine now reads forty atomic floats plus two domain-state versions once per block** in the
  dirty check. Cheap, but it is new per-block work that did not exist before and it is unconditional
  — the dirty check runs whether or not anything is placed.

**From Chapter 1, 2026-09-05.**

- **`HarmonicChainState` is not in the "Files to be touched" table**, and it had to exist: the
  chapter reads as declarations-plus-tests, but its own test list needs place, remove and reorder
  operations that write to both registries, and writing those inside the test file would have tested
  nothing real. Plan 1's Known issues warned that the table misses files; re-read it against
  Chapters 2–4 rather than trusting it.
- **Removing an effect resets the block's five generic parameters as well as its three depths.** The
  developer's rule was stated about the depths; a parameter describing a control that belongs to an
  effect which is no longer there is the same case, and leaving them would mean a newly placed effect
  inheriting the previous one's settings through a channel the depths no longer offer.
- **`DomainStateRegistryTests` carries a hard-coded entry count** that fails whenever the layout
  grows — by design, and it fired here. Updated from 10 to 12.
- **The occupant's range ceiling is authored at 63 rather than derived from the insert library.**
  Deriving it would invert the layering (`Core/` including `Generate/`), so `HarmonicInsertType` must
  carry a `static_assert` against it in Chapter 2 — the entry's declared range is what silently
  clamps a saved occupant on load, and a clamped occupant reads as an effect the user placed and
  cannot get back.
- **The aliasing null case fails and did before this chapter.** Its own name says it REQUIRES a
  hand-flipped `frequencyOffsetAliasingEnabled`, which ships `false`. Not touched.
- **Nothing reads either chain entry yet.** The class is fully tested against no consumer, so the
  first real check of the topology is Chapter 2's chain walk.

- **Nothing placeable exists until plan 4.** The slot face, the picker and the reorder are all verified
  against a test-only stub in this plan, and are seen occupied on screen for the first time when the
  remap insert lands. This is the accepted cost of the remap being the one effect that ships.
- An effect with its own parameters cannot expose them until plan 3 lands, which is the remap's case
  exactly — so plan 3 is a hard prerequisite for plan 4 rather than a nicety.

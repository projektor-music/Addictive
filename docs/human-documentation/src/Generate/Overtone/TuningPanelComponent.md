# TuningPanelComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- Base class: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md); the row mechanism: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- The component it wraps: [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md).
- Its parent: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The mechanism that replaced its own scaling logic: `docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`.
- [`docs/lessons.md`](docs/lessons.md) — three 2026-07-12 entries, all about this file.

## Role
A headerless, fixed-size panel holding the oscillator's two pitch units, stacked and top-anchored: [`MusicalScaleComponent`](docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md) above, [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) below it, and whatever height is left over kept empty.

## Design reasoning

**It exists to make a hand-written stack survive a `layoutRow()` call.** Without the wrapper, [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) would be a direct row member and `layoutRow()`'s cross-axis handling would decide its vertical placement — silently changing the split. With it, the row sees **one opaque member**, and the split stays an internal, hand-written concern. That is the whole reason the class exists: it is a *seam*, not a widget.

**It is invisible by palette, not by special-casing.** Its five `TuningPanel_*` `StateColorType` roles point at `ColorManager::Transparent`, which means "don't draw." No painting code knows this panel is invisible — see [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md). It also reuses existing colour types, so no skin-JSON surface was touched to add it.

**The reserved bottom half was filled on 2026-09-05, and filling it INVERTED the panel.** The reserved space existed for exactly this unit, and the developer asked for scale *above* tuning — so the tuning unit moved down into the slot that had been held for the new one, rather than the new one going into it. The stack now reads bottom-up as the pitch pipeline: the tuning unit's octave, semitone, cent and coarse-pitch offsets reach a played note **before** the scale unit's correction snaps it, which is the order [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) actually applies them in.

**Neither unit stretches, at any panel height.** Both are placed at their own authored 60px, read from the components rather than from literals, so the panel's leftover height is a known empty band beneath the pair rather than something one of them silently absorbs. At the default editor size that band is roughly 180px.

**Nobody explicitly chose to leave it empty at the bottom.** Top-anchoring is the minimal reading of "move the tuning component down" and it matches what the panel already did, but centring the pair, or letting the panel shrink to its content, were never put to the developer. It is trivially retunable, and the `TuningPanelComponent` screenshot baseline is where a change to it would show.

**`resized()` reads each child's own fixed height rather than a literal**, so the stack stays correct if either unit's authored size ever changes — the number lives in one place per unit.

**It overrides neither `getFixedWidth()` nor `getFixedHeight()`, and that is the point.** [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md)'s default — forwarding the config values verbatim — is exactly right, and the header says so explicitly, contrasting itself with "an earlier version of this class." The panel's row-claimed size is a plain authored constant. Whatever global downscale step its parent's `layoutRow()` applies to it **cascades to its entire subtree automatically**, because a JUCE component's transform affects everything painted inside it. So `resized()` positions `TuningComponent` in this panel's own *logical* (unscaled) bounds, and **no starvation or step logic is needed here at all**.

> That last paragraph is the residue of a five-commit reversal. The class is much simpler than it was, and the simplicity is the fix — see History.

**`PanelComponent::resized()` runs last**, for the same child-visibility reason as [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).

## History & evolution

**New to this repository** (`8c07679`, 2026-07-09), created as Chapter 2 of the resizes plan and committed as a whole chapter at the developer's direction. It was the **first fixed-size panel** — [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md) gained optional trailing `fixedWidth`/`fixedHeight` fields in the same commit, defaulting to `nullopt` so none of the six existing call sites changed.

### The five-commit arc that ended in a reversal

This is the clearest abandoned-approach/successor pair in the folder, and every step is recorded:

1. **`8c07679`** — born fixed on **both** axes (200×120), with `getFixedWidth()`/`getFixedHeight()` overrides.
2. **`3bd0dec`** — became **fixed width, flexible height** (`fixedWidth=200`, `fixedHeight=nullopt`), so it stretches to fill the row's cross axis instead of centering or starving at a frozen 120px. This was the behaviour change that chapter existed for.
3. **`dbd5f0a`** — started **propagating its internal scale step outward** through `getFixedWidth()`, so row siblings could reclaim the width a shrunk `TuningComponent` freed. Needed a `height == 0` guard: a fresh instance's height is 0 both during its constructor and during the first `layoutRow()` pass, and treating that as maximal starvation floored the step every time. **Caught by a screenshot-baseline regression, not by reasoning.**
4. **`6c29b75`** — split the step computation in two. `getFixedWidth()` runs *before* the row assigns this pass's width, so it can only check height (checking its own width would be circular); `resized()` runs *after* both axes are known and has no such excuse. Sharing one helper between them had silently dropped width-based starvation entirely. *The general lesson: when a helper exists to avoid circularity for one caller, check whether that constraint applies to the others before reusing it.*
5. **`62b413a`** — **the whole local mechanism was deleted.** Propagating a step outward meant the parent's `layoutRow()` treated an already-shrunk value as an ordinary authored size and applied *its own* step on top. Two ~0.7 factors compound to ~0.5, three to ~0.34; the developer observed `TuningComponent` rendering at roughly **0.2× against an intended 0.5× floor**. The fix was not a better calculation but **removing the layer**: `BaseComponent::selectScaleStep()`/`effectiveScaleStep()` and `layoutRow()`'s per-child accounting all went, leaving one editor-wide step applied at exactly one point per component.

**So the current class is the post-reversal shape**: no overrides, no step computation, `resized()` a plain unconditional `removeFromTop()`. Its tests (`TuningPanelComponentTests.cpp`, added at `dbd5f0a` with a real [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) integration case confirming [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) absorbs exactly the freed width) were rewritten to trigger through `GlobalScaleManager` instead, and the `TuningComponent_Starved` screenshot baseline was repurposed — reproducing **byte-for-byte identical** to the approved image.

**A screenshot-testing wrinkle worth knowing:** this panel's own screenshot entry renders through a `FixedSizeHarness` — a resizable wrapper whose `resized()` runs a real `layoutRow()` pass — because the screenshot runner force-`setSize()`s entries, which would otherwise defeat the very fixed-size behaviour under test.

### The reserved slot was filled, inverted (2026-09-05)

The panel gained a second child and two more constructor references. [`MusicalScaleComponent`](docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md) needs a `DomainStateRegistry` and a `DomainStateWatcher` — its four values are domain state polled through a watch — where this panel previously took only a `ParameterRegistry`; both were threaded through from [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md), which already held them for its other three children.

**Two of its own tests had to stop indexing `getChildren()[0]`.** Both the transform case and the cascade case reached the tuning unit by index, which silently started meaning the scale unit. They now find it by type. That is a small thing and worth recording anyway: an index into a child list is a positional assumption with nothing enforcing it, and adding a sibling is exactly the change that breaks one without any compiler or test naming the real cause.

## Open questions / friction with Plugin-vision

- **The reserved half assumes the scale component belongs *inside* the generator.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §5 lists the scale component among the **shared lane components** that persist across an oscillator type switch — which, under §5's own model, would put it on the lane rather than in a generator-owned panel. This panel currently holds space for it inside `Generate/Overtone/`. The broader ownership question (lane-owned versus generator-owned with carry-over rules) is undecided until V1 planning — see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- **The 50/50 split is hand-written.** It is a `removeFromTop(child's fixed height)` with the remainder implicitly reserved; nothing enforces that the reserved half stays equal, or that a future scale component fits it.
- **Invisible-by-palette is untested against skins.** A user skin cannot currently set anything to `Transparent` (the import map omits it), so a skin cannot accidentally reveal this panel — but it also cannot deliberately restyle it. That is a consequence of the unresolved skin-alpha question.

## Reference

- `TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry)` — constructs `TuningComponent` with `ConfigKeys::TuningComponent`, adds it, then calls `applyFixedSizeFromConfig()`.
- `void resized() override` — `tuningComponent->setBounds(bounds.removeFromTop(*tuningComponent->getFixedHeight()))`, then `PanelComponent::resized()` last.
- `std::unique_ptr<TuningComponent> tuningComponent` *(private)* — the wrapped component; the remainder of the panel is reserved, not occupied.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

*Deliberately **not** present (and previously were): `getFixedWidth()`/`getFixedHeight()` overrides, `currentInternalStep()`/`outerWidthClaimStep()` helpers, and any scale-step computation — all removed at `62b413a`.*

## Source files

**Documents this file:**
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)

**Related — source for files this doc refers to:**
- `src/Core/Managers/GlobalScaleManager.h`
- `src/Core/Managers/GlobalScaleManager.cpp`
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.

# MusicalScaleComponent

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md).
- The config this pairs with: [`docs/human-documentation/src/Graphics/Configs/Units/MusicalScaleConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/MusicalScaleConfig.md).
- The arithmetic it presents: [`docs/human-documentation/src/Core/MusicalScale/MusicalScale.md`](docs/human-documentation/src/Core/MusicalScale/MusicalScale.md).
- Where its five values live: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md), read through [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The sibling unit it stacks with: [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md), inside [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md).
- The unit whose domain-state polling idiom this copies: [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- The widget its two menus are: [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **Key / Scale / Mode**.

## Role
The per-oscillator musical scale unit: which key an oscillator is tuned to, which interval collection and rotation its pitches are corrected into, and which of the tuning controls below it are corrected along with them.

## Design reasoning

**It lives in `Graphics/Units/` rather than beside one generator**, because every future oscillator type needs the same three settings. That is the same move [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) made on 2026-09-03, and this unit was placed here from the start rather than being moved later.

**Two controls, not three: Scale and Mode share one nested menu, and Key gets its own.** A collection with several rotations is a folder that opens them; one with a single rotation is a leaf.

The real win is not the saved space. §8 S5 specifies three separate selectors and says "Mode is a dependent list, disabled for Chromatic and Whole Tone" — the merge makes that disabled state **stop existing**. There is nothing to grey out, because a one-rotation collection is simply not a folder. The data model is untouched: key, collection and rotation stay three separate domain-state entries, so a future per-axis broadcast is unaffected and only the presentation merges.

*Rejected: three separate selectors* — the vision's literal shape, and the one that matches a future "set all" popup most directly. Four controls in 200×60 alongside the toggle is tight, and Mode needs a real dead state for one-rotation collections. *Rejected: a flat named-scale list* (Major, Minor, Dorian…) — what Serum and Ableton do, and what §8 S5 explicitly rejects, because it discards the orthogonal structure and makes a future broadcast non-granular.

**"Off" is the first scale entry and the default.** The unit does nothing until the user picks a collection, which was the developer's stated requirement. This diverges from §8 S5, which makes Diatonic the default. The Key selector stays live while Off rather than being greyed — the same no-dead-controls philosophy the nested menu exists for. Someone can set the key first and pick a collection afterwards.

**A scale leaf's id encodes both axes as `"<scale>:<mode>"`.** `MenuDropdownComponent::onSelect` hands back exactly one leaf id, and one selection has to set two domain-state entries — so the id carries both. `"1:5"` is Diatonic Aeolian; a single-rotation collection's leaf is `"<scale>:0"`; Off is `"0:0"` and sits outside any folder.

The alternative — a menu that fires when a folder is opened, so the folder could set the collection and the leaf the rotation — **does not exist and should not**. [`MenuListComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md) documents opening a folder as *navigation, never selection*, and that is the right rule: a user browsing through folders would otherwise be changing state as they looked.

**The key menu's ids are stored indices (`"0"`…`"11"`), not note names.** Renaming a key — flats instead of sharps, say — must not change what a preset means.

**Three rows that are equal thirds of the padded content, with no authored row height anywhere.** This is the one place the unit's config deliberately does not author a pixel. The tuning unit stacked directly below divides its own left column exactly this way, so the two land on one row pitch **by construction** rather than by two numbers somebody keeps equal. Authoring a `rowHeight` here would create a second source of truth for a relationship whose entire point is that it matches.

*Rejected: two 30px rows* — bigger hit targets, but the pitch would line up with nothing and the toggle would shrink to a checkbox, introducing a second toggle idiom inside one oscillator. *Rejected: two columns with stacked descriptors* — reads as its own block, but leaves the scale menu roughly 95px, which ellipsizes "Major (Ionian)": the exact failure the 2026-09-03 menu-width work fixed.

**All three rows are a descriptor and a control, so the two toggles begin exactly where the two menus above them do.** The descriptor column is what every row shares, and lining the controls up on it is what makes the unit read as one stack rather than as two menus with a bar underneath. The third row's control band is then split evenly between the two toggles — a division rather than two authored widths, for the same reason the rows themselves are: the pair has to fill the band exactly, and two numbers that must sum to it are two numbers that can drift apart from it.

The toggle ran the unit's full content width for one day, narrowed only by a wide side margin. That margin was doing layout's job; the descriptor column and the even split now do it structurally, so the margin went back to `EdgeConfig(2, 1)` — identical to the labels and menus, with the 2px between the two toggles being their adjacent margins meeting, which is how every gap in this codebase is made.

**The two toggles are LOCKS, not bypasses: lit means the control above is corrected by the scale.** "Coarse" decides whether continuous coarse pitch is folded into the snap. "Freq" decides whether the played note keeps the pitch the scale gave it while `frequencyOffset` spreads the partials above it. Both default lit.

The row is labelled LOCK rather than BYPASS, and that was a real fork: the developer asked for a BYPASS label over toggles they described as *locking*, which are inverses. Naming it LOCK keeps today's polarity and default-on; naming it BYPASS would have flipped both entries' defaults and inverted the engine's reads. **A control whose label and colour disagree is worse than either choice made consistently**, so the label follows the behaviour rather than the other way round.

**What "Freq" actually does is the developer's own answer, not one of the two offered.** `frequencyOffset` is an additive Hz shift applied to *every* harmonic, the fundamental included — so it drags the sounding pitch off its scale note as soon as it is non-zero. With the lock on, harmonic 1 alone is exempt: the note stays exactly where the scale put it, and every partial above it still spreads by the full offset. In the developer's words, the sound stops being harmonic either way; what this decides is whether the **pitch** goes with it.

**The lock does nothing at all while the collection is Off**, because there is no key to lock to. That is not a special case bolted on — it is the same rule `snap()` already follows, and it is what keeps a scale-less patch bit-identical to one built before any of this existed. All four pre-existing null baselines, including the one with `frequencyOffset` active, stayed at RMS 0.000000 across the change.

**Everything is domain state read by POLLING, seeded before the watches are registered.** Exactly the idiom [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) established: a watch never fires on registration — it starts from the entry's current version and reports the *next* change — so a unit rebuilt over an already-chosen scale would otherwise open showing Off, and the first poll would never correct it because nothing had changed. Writes go through `DomainStateRegistry::set()` and nothing else.

**The stored rotation is wrapped where it is read, in the refresh as well as in the model.** One mode range is declared across every collection, so a rotation chosen on a seven-rotation collection survives a switch to a five-rotation one — and a unit that trusted the raw value would ask its menu for a leaf that does not exist and open with a blank trigger.

## Testing

`MusicalScaleComponentTests`, ten cases, written before the component.

**The load-bearing case compares its row height against `TuningComponent`'s own**, not against 19 or 20. The two units stack, are the same authored size, and divide their content into the same number of rows; a case asserting a number would pass while they drifted apart. It asserts the two content *bands* are identical first — which is what their two padding keys holding the same values actually buys — and the row height second.

**A selection is driven through the dropdown's own `onSelect` callback rather than by opening the list and clicking a row.** That is the exact `std::function` the dropdown invokes at the end of a real selection, so it covers the handler and its two writes; what it does not cover is the menu machinery between a click and that call, which `MenuListComponent`'s own suites already own. This is worth stating because the 2026-09-03 testing round found a crash where *no test ever drove a leaf selection at all* — the seam is safe to take here specifically because the crash was a handler that rebuilt its own menu, and this one writes domain state and rebuilds nothing.

Three screenshot baselines: the default (Off, toggle lit), a collection engaged on **the widest label the menu can put on a trigger** — "Major (Ionian)", which is where it has the least room — and the toggle unlit. That last one is the only place in the suite an *unlatched* `ButtonTextComponent` is photographed in this unit, because this is the only toggle in the plugin that defaults to on.

## History & evolution

**Created 2026-09-05**, as Chapter 5 of the per-oscillator musical scale plan, after the model, the domain-state entries and the engine's use of them already existed and were tested. Placed into the panel by Chapter 6 the same day.

**`MenuDropdownComponent` gained `setSelectedId()` for this.** It accepted an initial id at construction and a user click, and had nothing in between — which is exactly what a component whose value lives in polled domain state needs. The new setter ignores an id naming no leaf, where `setNodes()` clears the selection in the same situation; the two differ because the situations do, and that asymmetry is recorded at the setter itself.

## Open questions / friction with Plugin-vision

- **Chromatic is absent, and D4's trigger for its return is custom-scale work.** If Scala import starts, Chromatic stops being an identity and has to come back as a real collection — see [`docs/human-documentation/src/Core/MusicalScale/MusicalScale.md`](docs/human-documentation/src/Core/MusicalScale/MusicalScale.md).
- **The scale broadcast (§8 S2) has no infrastructure**, and this unit is deliberately shaped so it stays cheap: three orthogonal entries, so a broadcast can set one axis without touching the others.
- **The descriptor column is `TuningComponent::labelBandWidth()`, not this unit's own number (2026-09-11).** It authored 48px until then while the tuning unit computed 56, so the two stacked units were 8px apart at every width — they could only ever have agreed by coincidence, and nothing reported it because each unit's own layout suite was correct about itself. *Rejected:* re-tuning the 48 to 56, which drifts again the moment either unit's padding changes. *Rejected:* one shared constant in `ConfigFactory`, which makes the two agree on a number rather than on a derivation. The direction is forced — the tuning unit's split is near its floor, its value field having to fit "-100 ct" and its descriptor "Semitone".
- **Whether the pair reads right in the real generator row is the half no suite can answer**, and is owed to the developer as a manual check.

## Reference

**Public**
- `MusicalScaleComponent(ConfigKeys::MusicalScaleType, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, builds all seven children, binds them, resolves all five handles, seeds from the registry, then registers five watches at divisor 4. Both references must outlive this component.
- `~MusicalScaleComponent()` — `watcher.unwatchAll(this)`. Required rather than tidy: the watcher outlives this component.
- `void paint(juce::Graphics&)` — fill then outline on `getBorderBounds()`, the same pair the tuning unit draws, which is what makes the two read as one stack.
- `void resized()` — three rows, each derived from the content's full height rather than by removing a fixed height three times, so integer division cannot strand a pixel at the bottom; the last row absorbs the remainder, which is the point of deriving them. Every row takes the shared descriptor column off its left, and the lock row splits what remains evenly between its two toggles.
- `getFixedWidth()` / `getFixedHeight()` / `getPaddingKey()` — passthroughs to the config.
- `static std::vector<MenuNode> buildScaleNodes()` — the scale menu's whole tree. Folder-versus-leaf is driven off `MusicalScale::modeCount()`, so adding a collection cannot produce a folder with one child. Public and static because it is a pure function of the model, and because a dropdown vends no view of its own tree for a test to assert against.
- `static std::vector<MenuNode> buildKeyNodes()` — twelve entries, each id its own index.
- `static juce::String scaleLeafId(MusicalScale::Scale, int mode)` — the `"<scale>:<mode>"` encoding, in one place rather than spelled out at each site that builds or parses it.

**Private**
- `void refreshFromState()` — pushes all five values back to the controls. Called from every watch and once from the constructor as the seed. Writes nothing back: the dropdowns' setter does not fire `onSelect` and the toggle is set with `dontSendNotification`, so a refresh cannot loop into a write.
- `void applyScaleSelection(const juce::String& id)` — parses a leaf id and writes both entries. A no-op for an id that does not parse, which no leaf this class builds can produce — silently selecting Off would be a worse answer than doing nothing.

## Source files

**Primary:**
- [`src/Graphics/Units/MusicalScaleComponent.h`](src/Graphics/Units/MusicalScaleComponent.h)
- [`src/Graphics/Units/MusicalScaleComponent.cpp`](src/Graphics/Units/MusicalScaleComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Units/MusicalScaleConfig.h`](src/Graphics/Configs/Units/MusicalScaleConfig.h)
- [`src/Core/MusicalScale/MusicalScale.h`](src/Core/MusicalScale/MusicalScale.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)

## The scale menu is rebuilt when the key moves (2026-09-30)

Rotation labels name their root note in the current key, so `refreshFromState()` rebuilds the menu's nodes whenever the key differs from `labelledKey`, and only then, since a rebuild on every poll would close an open menu.

## Keyboard navigation (2026-10-04)

- Both menus carry Title Case titles for screen readers.

# PluginEditor

## Related docs
- Its processor: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- Singletons it bootstraps: [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md), [`docs/human-documentation/src/Core/Managers/FontManager.md`](docs/human-documentation/src/Core/Managers/FontManager.md), [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md), [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md).
- What it lays out: [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md), [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4 "Interface Layout" (LOCKED) — the design this file is an early sketch of.

## Role
The plugin window: bootstraps the global managers, owns the tab panels and top bar, and is the single place the editor-wide scale and the persisted window size are updated.

## Design reasoning

**It is the application's composition root.** Four singletons are touched here and essentially nowhere else:
[`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md) and [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md) are woken
in the constructor, the **default skin is loaded from embedded binary data** (so it works in every build
configuration and after deployment, with no installed file to find), and
[`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) loads the user's preferences. Everything below
this class assumes those are already populated.

**It holds no config members of its own** — and the header says why: every panel references a config owned
by the [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) singleton, which outlives the editor. This is the payoff of the key-based config
system; an earlier design had the editor owning config objects and passing them down.

**[`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) is updated first in `resized()`, before any child layout**, and this ordering is a
hard requirement rather than a tidiness preference: the cascade of child `resized()` calls that follows
reads `getScale()` to decide what to render at, so a stale value would be used for a whole pass. It is
temporal coupling the type system cannot express, which is why it carries a comment.

**The restored window size is clamped explicitly**, because a programmatic `setSize()` **bypasses the resize
constrainer** — `setResizeLimits()` only governs user drags. So a hand-edited or corrupted `settings.json`,
or a size saved on a larger monitor, would otherwise open the editor outside its own limits. The clamp is
`jlimit` against `Constants::min/maxWidth/Height`.

**Settings are saved on every `resized()` call, including continuously during a live drag** — a deliberate
trade, documented in place. JUCE has no clean "resize gesture ended" callback; `settings.json` is tiny, and
never losing the latest size to a crash or host-kill mid-drag was judged worth the repeated small writes.
Flagged in-code as revisitable with a debounce if it ever costs anything.

**Tabs are visibility toggles, not a tab component.** Four [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)s each set one panel visible
and the other three hidden. There is no `TabList`/`Tab` widget — the 2025 component taxonomy planned one and
it was never built, because plain visibility switching covers what the interface actually needs today.

**`getSettingsFile()` is `static` and shared by both users** — the constructor's `load()` and `resized()`'s
`save()` — so the two cannot disagree about where preferences live. It resolves to
`<userApplicationDataDirectory>/Addictive/settings.json`.

**`paint()` is deliberately empty.** `mainPanel` covers the whole editor and paints its own background, so
the editor drawing anything itself would be overdrawn immediately.

**`FontManager::cleanup()` is called from the destructor**, giving JUCE font objects a defined release point
rather than leaving them to static-destruction order.

## History & evolution

**Its layout has been rewritten repeatedly as the config system matured.** The tab panels once took long
inline argument lists, then a `const PanelConfig&` (`c4901a0`), then a `ConfigKeys::PanelType` key
(`a7d2200`) — this file changed with each, and the "editor owns no config members" note is the residue of
the last of those.

**The resizes work added both of its most important behaviours.** `2daaa59` introduced
[`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) and the `resized()` ordering requirement, and the
window-size persistence arrived with [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md)
(`c6665ed`) — which is *why* that manager exists at all.

**`presetBrowser` was wired in at `a7d2200`/`717ba34`**, along with the icon-button and menu-dropdown systems
it is built from.

**The generator has always been provisional here.** It is held as `testGenerator`, a single hardcoded
[`OvertoneComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md), and positioned by four raw offsets — untouched by the `layoutRow()` work that rationalized layout *inside*
the generator. So the newest layout machinery stops at this file's boundary. **Those four offsets were
named in `Constants.h` on 2026-07-26** (`generatorOffsetX`/`OffsetY`/`WidthReduction`/`HeightReduction`),
which makes the geometry readable but changes nothing about it — including its asymmetry: the generator is
offset `5`/`25` from the top-left yet gives up `100`/`150` of the panel's size, so the space left on its
right and bottom is much the larger share. Naming a value is not endorsing it.

## Open questions / friction with Plugin-vision

- ~~**`settingsPanel` is orphaned, and the reason is a decision that hasn't been reached yet.**~~ **Resolved
  2026-08-08 — the member is deleted.** It had been declared and constructed with `ConfigKeys::TabPanel`,
  then never added to a parent and never laid out. It was *not* abandoned work: a settings panel is **gated
  on an inventory that does not exist yet** — built "only if we find an actual use for it **and enough
  features to populate it well**," since "it would be strange to have that tab for one or 2 settings." That
  call comes once a list of settings, menu actions, constants and other resources has been made; **that list
  then decides both how the information is structured and whether a settings panel is the right shape for it
  at all.** The *decision* is still open; the *member* was not load-bearing to it — re-adding is one line,
  whereas a constructed-but-orphaned `unique_ptr` reads as an oversight and invites someone to "fix" it by
  wiring it up. The full reasoning now lives in [`docs/plugin-vision.md`](docs/plugin-vision.md) §22.9, so
  the deletion did not take the idea with it.
- ~~**A stale in-code comment describes a mechanism that no longer exists.**~~ **Resolved 2026-07-26.**
  `resized()`'s comment had attributed the ordering requirement to `BaseComponent::effectiveScaleStep()`,
  **deleted at `62b413a`** along with `selectScaleStep()`. The requirement itself was always real, so the
  comment was **reworded rather than deleted**: it now states that every `setBounds()` below triggers a
  cascade of child `resized()` calls which read the global step, so the step must already reflect this
  pass's size — without naming a function that no longer exists. The four matching references in
  `GlobalScaleManager.h` were closed in the same pass.
- ~~**Layout is hardcoded pixels, and this file is the last place that is true.**~~ **Resolved 2026-07-26.**
  The `28`px tab row, `80`px tab buttons, `2`px gaps and `0.6f` divider were named in Chapter 4.2; the
  generator's `5, 25, -100, -150` offsets followed in 4.3's extraction sweep, which was the last set of bare
  literals in `resized()`. **They live in `Constants.h` rather than a config because `PluginEditor` resolves
  none** — it is a `juce::AudioProcessorEditor`, not a `BaseComponent`, so there is nothing for it to read
  from. That is a **stated exception, not a pattern to copy**: a component that does resolve a config puts
  values like these on it. Whether `PluginEditor` should have a config of its own is a separate, unanswered
  design question, deliberately not settled by naming these.
  - Worth keeping: this is structurally the **same gap `HarmonicEditor` had** before 4.3 gave it a config —
    a component with authored values and nowhere to put them — one level up, and it is the one instance the
    awarding rule does not resolve, because the blocker is the base class rather than whether it deserves one.
- ~~**`headerHeight = 28` is declared but never read.**~~ **Resolved 2026-07-26.** All five sites — the
  `removeFromTop()` tab row and the four tab panels' `setBounds(0, …)` — now read
  `Constants::headerHeight`, and the unread member is gone. The duplication was worse than "a decorative
  member": the tab row's height and the panels' Y offset are the *same* quantity, so five independent
  literals could have drifted into an overlap or a gap with nothing to catch it. `modulatorDividerPercentage`
  moved to [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) in the same pass. Both are
  there rather than on a config only because this editor resolves none — see that file's Design reasoning.
- **This is a sketch of §4, not an implementation of it.** [`docs/plugin-vision.md`](docs/plugin-vision.md)
  §4 is LOCKED and specifies eight oscillator lanes, a Mod Matrix tab, a persistent modulator panel with two
  tiers, and an always-visible keyboard strip. Here there are four empty tab panels, one modulator panel, and
  one hardcoded generator. The gap is expected — but it means this file will be substantially rewritten, and
  little of its current structure should be treated as settled.
- **`mixPanel`/`effectPanel`/`matrixPanel` are empty shells** whose only behaviour is being shown and hidden.

## Reference

Every member of `AddictiveAudioProcessorEditor`, one line each, grouped by role.

**Lifecycle and JUCE overrides**
- `AddictiveAudioProcessorEditor(AddictiveAudioProcessor&)` — wakes [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)
  and [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md), loads the embedded
  default skin, loads user settings, constructs every child, wires the four tab callbacks, clamps and
  applies the restored window size, sets resize limits, and assembles the component tree under `mainPanel`.
- `~AddictiveAudioProcessorEditor() override` — calls `FontManager::getInstance().cleanup()`.
- `void paint(juce::Graphics&) override` — empty; `mainPanel` paints the background.
- `void resized() override` — updates `GlobalScaleManager` **first**, then lays out the tab row, preset
  browser, tab panels, generator and modulator panel, and finally writes the current size back to
  [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) and saves.

**Private helpers**
- `static juce::File getSettingsFile()` — `<userApplicationDataDirectory>/Addictive/settings.json`, shared
  by the constructor's load and `resized()`'s save so the two cannot disagree.
- ~~`void initialize()`~~ — **deleted 2026-07-26.** It was declared and never defined or called, so calling
  it would have been a link error. Removed during the Chapter 3 comment pass rather than given an invented
  doc block.

**Owned components** *(private)*
- `std::unique_ptr<PanelComponent> mainPanel` — the full-window background, and parent of everything else.
- `generatePanel`, `mixPanel`, `effectPanel`, `matrixPanel` — the four `ConfigKeys::TabPanel` panels, one
  per tab. (A fifth, `settingsPanel`, was deleted 2026-08-08 — see Open questions.)
- `std::unique_ptr<PanelComponent> modulatorPanel` — the persistent lower third.
- `generateTabButton`, `mixTabButton`, `effectTabButton`, `matrixTabButton` — labelled "GENERATE", "MIX",
  "EFFECT", "ASSIGN"; each shows one panel and hides the other three.
- `std::unique_ptr<PresetBrowserComponent> presetBrowser` — sized from its config's `getFixedWidth()` and
  handed the tab row's **full** height. It used to be inset here via a `getVerticalOffset()` the editor
  read and applied; since 2026-08-07 the browser carries that inset as its own margin, so reducing the
  slot here would apply it twice.
- `std::unique_ptr<OvertoneComponent> testGenerator` — the single hardcoded generator instance.

**Other private fields**
- `AddictiveAudioProcessor& audioProcessor`
- *(`headerHeight` and `modulatorDividerPercentage` moved to [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) on 2026-07-26.)*
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Core/Managers/GlobalScaleManager.h`](src/Core/Managers/GlobalScaleManager.h)
- [`src/Core/Managers/GlobalScaleManager.cpp`](src/Core/Managers/GlobalScaleManager.cpp)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.h`](src/Generators/OvertoneGenerator/OvertoneComponent.h)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.cpp`](src/Generators/OvertoneGenerator/OvertoneComponent.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)

# PluginEditor

## Related docs
- Its processor: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- Singletons it bootstraps: [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md), [`docs/human-documentation/src/Core/Managers/FontManager.md`](docs/human-documentation/src/Core/Managers/FontManager.md), [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md), [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md).
- What it lays out: [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md), [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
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

**It owns the plugin's only [`DomainStateWatcher`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md), and that placement is the point of it** (added 2026-08-27). The watcher is a ~60 Hz poll timer over the
domain-state registry's version counters, and holding it here means the timer exists only while a window
does — a closed or headless instance runs none. It is held by value rather than behind a `unique_ptr`,
since it has no reason to be absent while the editor exists, and is declared after `audioProcessor`
because it is constructed from the registry that reference reaches.

**There is deliberately no accessor for the watcher**, and its first consumer did not need one. Since
2026-08-27 the watcher is handed down the same construction chain the registries already travel —
into `OvertoneComponent`, and from there into the output module, which registers one watch per
toggle. Constructor injection all the way down means there is still exactly one route to it.

**It wires the preset browser's Init preset row to the processor (2026-09-03).** One line, and the only place the two halves of that feature meet: [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md) knows a row was chosen and nothing about what resetting means, while [`AddictiveAudioProcessor`](docs/human-documentation/src/PluginProcessor.md) knows what a default is and nothing about menus. Capturing the processor by reference is safe by construction — it outlives its editor.

**The vertical layout is an order of removals, and the order is the design.** The tab row comes off
the top; the keyboard strip, the separator and the dock come off the bottom; the tab area is whatever
is left. Defining the tab area as the remainder is what makes everything else incompressible -- a
shrinking window can only ever cost the tab area, and never has to negotiate with a fixed-height
dock. Taking the dock off the *bottom* is also what pins its bottom edge when it minimizes, so the
direction its config declares falls out of the layout rather than out of a second rule agreeing with
it.

**The keyboard strip is reserved and draws nothing**, exactly as the dock's own assign bar is. Taking
its height now is what stops everything above it shifting when the keyboard arrives; adding it later
would move every boundary in the editor at once.

**Only the generate tab has a viewport.** The other three hold nothing that can outgrow the window
yet, so they keep their existing structure. That makes the four tab panels no longer interchangeable,
which is a real cost and a deliberate one: whoever fills the mix tab has to add its viewport then.

**The layout is two pure statics, `verticalRegionsFor()` and `generatorBoundsIn()`**, called by
`resized()` rather than inlined into it. Nothing could reach this arithmetic before -- every
screenshot entry renders one component in isolation -- so it shipped a 26 px panel overlap, a 30 px
dead strip and a 125 px dead band with every baseline green. A static can be swept across every
height the window allows without an editor, a processor or a message thread; constructing a real
editor for a test would instead read the developer's saved window size off disk.

**The dock's cards hang from its bottom edge, not from the assignment bar (2026-09-22).** Measuring
downward from the bar makes the gap below a card depend on that card's height, so the authored spacing
only held at the one global scale step where the card was its full size; measuring up from the dock's
bottom makes `modulatorCardBottomGap` and `modulatorRackBottomGap` mean what they say at every step.
The rack is given the same top as the anchor card and its own smaller gap, so it reads as the surface
the cards sit on, and the LFO card sits at y = 0 inside it — which is what lines its top and bottom
edges up with the envelope's rather than leaving the two a card-offset apart.

### The editor owns which tab is selected, not the buttons

Each tab button's `onClick` used to swap the four panels' visibility itself, and nothing ever set a
button's toggle state — so the Select colours declared on `TabButton_Background`, `TabButton_Outline`
and `TabButton_Text` were never resolved and no tab was ever lit. `selectTab()` now does both halves
together: it shows one panel and lights one button.

**Why the buttons were not simply made latching instead.** A latch is per button, so four latching
buttons can all be lit at once and nothing stops them — the state that has to be exclusive lives
across the four, which is exactly what one owner is for. Clicking the already-lit tab would also
unlight it while its panel stayed up, since a latch toggles rather than selects. `TabButton` stays
non-latching in `ConfigFactory` for those two reasons, and `setToggleState()` works on a non-latching
button by design: the gate is on the click only.

The tab the editor opens on is stated by one `selectTab(Tab::Generate)` call rather than by which
children happened to be added visible, so there is one place the opening tab is decided and no way
for the lit button and the shown panel to disagree at startup.

### The rack is inset on three sides so the two cards' edges are level

`layoutModulatorDock()` gave the rack the anchor card's own top and placed the LFO card at 8px from
the left and zero from the top, so the LFO's top edge sat above the envelope's and its bottom below.
The rack now starts one `modulatorRackInset` above the anchor card's top and the card is placed at
that inset on both axes; the rack's bottom gap is the same number, so the inset is taken once at each
end and the two cards' top and bottom edges land exactly on each other.

**Why the rack moved rather than the card.** The card's position is inside the rack's coordinates, so
an inset applied only to the card pushes it down without giving it room — the rack had to grow upward
by the same amount for the gap to be a gap rather than a shove.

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

**The modulator dock has a fixed height, and the tab panels absorb every resize** (settled 2026-08-23).
`resized()` takes `Constants::modulatorPanelHeight` off the bottom of the editor **first**, and the tab
panels take the whole of what is left. The developer's reason is about the future rather than today's
layout: *"make the modulation panel have a fixed height... this means we will not have to worry about
resizing issues with the modulators later."* Modulator cards are themselves fixed size, so a container
that also cannot change height means the two never have to negotiate — a whole class of problem removed
rather than a tidier arrangement.

**The cost is that the editor's minimum height stops being a free choice.** The dock and the tab row are
both incompressible, so `Constants::minHeight` is now *derived* — `headerHeight + modulatorPanelHeight +
minTabAreaHeight` — rather than authored as `height / 2`. It rose from 350 to 528 as a direct consequence.
An authored minimum would silently stop holding the first time the dock's height changed.

**What that replaced was subtly broken, and nothing could have reported it.** The old code derived both
regions from `Constants::modulatorDividerPercentage`: it computed one number as a *height*
(`bounds.getHeight() × 0.6`) and then used it as the modulator panel's absolute *Y* without adding
`headerHeight`. At the 1300×700 reference that put the tab panels at 28–430 and the modulator panel at
404–670 — a **26 px overlap** and a **30 px dead strip** along the bottom of the editor. It rendered
without complaint for as long as it existed, because every screenshot entry renders one component in
isolation and this file's own arithmetic was exercised by nothing. `ModulatorDockLayoutTests` now guards
the identity that replaced it. The percentage constant was deleted rather than left as a constant nobody
honours.

**The dock's three zones are laid out by `layoutModulatorDock()`, not inline in `resized()`.** The dock is
the one part of the editor whose layout does *not* follow from the window size — it is a fixed container
being divided up — and reading that beside the resize arithmetic obscured both. Its zones, top to bottom
and left to right: the panel's own header strip, then a reserved **assignment strip**
(`Constants::modulatorAssignBarHeight`, laid out but deliberately empty, for the future secondary
modulation add-bar), then the **docked anchor AHDSR card** on the left at its config's fixed 420×240, and
the **modulator rack** taking whatever width is left to its right.

**The rack is built empty on purpose.** It exists now so the dock's three zones are established *before*
anything has to fit into them, rather than being carved out later around whatever modulator arrived first.
It is a `ConfigKeys::ModulatorRackPanel` panel in `Background_1` (`#1E2327`) against the dock's
`Background_3` (`#2E3539`) — the established content-panel contrast pair, so it reads as a recess inside
the dock rather than as more of the dock.

**The generator has always been provisional here.** It is held as `testGenerator`, a single hardcoded
[`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md), and positioned by four raw offsets — untouched by the `layoutRow()` work that rationalized layout *inside*
the generator. So the newest layout machinery stops at this file's boundary. **Those four offsets were
named in `Constants.h` on 2026-07-26** (`generatorOffsetX`/`OffsetY`/`WidthReduction`/`HeightReduction`),
which makes the geometry readable but changes nothing about it — including its asymmetry: the generator is
offset `5`/`25` from the top-left yet gives up `100`/`150` of the panel's size, so the space left on its
right and bottom is much the larger share. Naming a value is not endorsing it.

**2026-09-06 — the dead band, and the window that could not shrink.** The generator was offset 25 px
from its tab panel's top and laid out 150 px shorter than it, so the difference -- a constant 125 px
of nothing beneath it -- did not shrink when the window did. At the old minimum height of 528 the tab
area was 199 px and the generator got 49 of it, with 125 px of empty panel below; `PanelComponent`
hides a child pushed above its content top silently, so the controls vanished rather than merely
crowded.

Three things replaced it, and the alternative each one beat is worth keeping:

- **The generator's inset became one `generatorMargin`.** Raising the editor's minimum height instead
  would have fixed the symptom by taking the choice of window size away from the user.
- **The tab area became a `ViewportVerticalComponent`,** holding the generate panel at
  `generatorMinHeight` and scrolling below it. That is what let `minTabAreaHeight` stop being a
  correctness floor and become a usability one -- how much is worth showing, rather than what renders
  without breaking.
- **The dock shrank from 300 to 270 and gained a reserved keyboard strip below it,** which is the
  whole of the minimum height's rise from 528 to 559. The dock's contents had to shrink with it: 20
  of header strip, 28 of assign bar, 8 of card offset and the AHDSR card summed to 296 of the old
  300, so the card went from 240 to 214 in the same commit or JUCE would have clipped it silently.

**2026-09-10 — the dock that never appeared.** `resized()` first asked the dock how tall it wanted to
be, and the panel answered with its own current height. On the editor's first layout pass that is
zero: it asked for zero, was given zero, and stayed at zero for the editor's whole life. The whole-
editor screenshot entry added the same day is what showed it -- the arithmetic suite could not, since
the number it swept was the one being asked for. `getEffectiveHeight()` now takes the height its
owner intends to give it and overrides that only while minimized.

**2026-09-10 — the generate tab that rendered empty.** The tab viewport's viewed component was set
after the constructor's `setSize()`, and that `setSize()` is the only `resized()` an editor is
guaranteed: the host then assigns the same restored size, which changes no bounds and fires nothing.
So `layOutContent()` ran once with nothing to lay out, the generate panel stayed 0x0, and the
generator was handed that panel's bounds. Every screenshot passed throughout, because the harness
forces a layout the host never does. The wiring moved to the moment the viewport is created, and a
unit case now builds a real editor and asserts the generator has a size from construction alone.

**2026-09-10 — the generator went fixed-height, and the viewport started earning its place.** As
shipped, the generator filled whatever height the tab area had, so the viewport only scrolled in the
33 px band between an editor of 528 and one of 559 -- correct, tested, and invisible. The developer
asked for the generator to be fixed size so the scrolling could actually be used.

`OscillatorPanel`'s `PanelConfig` gained a fixed height of **400**, and the editor lays out against
that rather than against `Constants::generatorMinHeight`. 400 is authored, not derived: 223 is the
height below which the generator's rows stop fitting, where this is the height it is meant to be read
at, and it is deliberately above the 341 px the tab area gets at the 1300×700 reference so the
viewport scrolls at the size the plugin is normally opened at.

**The cost, accepted rather than overlooked:** above 410 px of tab area the space below the generator
is empty, and unlike the 125 px band this replaces it *grows* with the window. That stops being empty
when the tab area holds a stack of generators, which is the eight-slot allocation system this
fixedness is the first half of.

**Only the height is fixed.** A fixed width would strand horizontal space with no horizontal viewport
over the tab area able to scroll it back.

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
  **Postscript, 2026-08-23:** the overlap this entry warned about happened anyway, by a different route —
  not two literals drifting apart, but one constant used as a height in one place and as an absolute Y in
  another. Centralising a value stops it from being *duplicated*; it does nothing about it being *misused*,
  and only a test comparing the regions could have caught that.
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
- `void resized() override` — updates `GlobalScaleManager` **first**, then lays out the tab row and preset
  browser, takes the dock's fixed height off the bottom, gives the tab panels the remainder, positions the
  generator, calls `layoutModulatorDock()`, and finally writes the current size back to
  [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) and saves.

**Private helpers**
- `void layoutModulatorDock()` — divides `modulatorPanel` into its three zones: header strip, reserved
  assignment strip, then the docked anchor card on the left with the rack filling the width to its right.
  Reads `modulatorPanel`'s bounds, so it must be called after they are set.
- `static juce::File getSettingsFile()` — `<userApplicationDataDirectory>/Addictive/settings.json`, shared
  by the constructor's load and `resized()`'s save so the two cannot disagree.
- ~~`void initialize()`~~ — **deleted 2026-07-26.** It was declared and never defined or called, so calling
  it would have been a link error. Removed during the Chapter 3 comment pass rather than given an invented
  doc block.

**Owned components** *(private)*
- `std::unique_ptr<PanelComponent> mainPanel` — the full-window background, and parent of everything else.
- `generatePanel`, `mixPanel`, `effectPanel`, `matrixPanel` — the four `ConfigKeys::TabPanel` panels, one
  per tab. (A fifth, `settingsPanel`, was deleted 2026-08-08 — see Open questions.)
- `std::unique_ptr<PanelComponent> modulatorPanel` — the persistent dock along the bottom, at a **fixed**
  `Constants::modulatorPanelHeight` regardless of window size.
- `std::unique_ptr<PanelComponent> modulatorRack` — the darker area inside the dock where every modulator
  other than the anchor envelope will spawn. Laid out and drawn but deliberately empty.
- `generateTabButton`, `mixTabButton`, `effectTabButton`, `matrixTabButton` — labelled "Generate", "Mix",
  "Effect", "Assign"; each shows one panel and hides the other three.
- `std::unique_ptr<PresetBrowserComponent> presetBrowser` — sized from its config's `getFixedWidth()` and
  handed the tab row's **full** height. It used to be inset here via a `getVerticalOffset()` the editor
  read and applied; since 2026-08-07 the browser carries that inset as its own margin, so reducing the
  slot here would apply it twice.
- `std::unique_ptr<AhdsrComponent> ahdsrCard` — the anchor amplitude envelope, docked at the dock's left
  edge. Sized entirely by its own config's fixed pair, so the editor only positions it. Headerless since
  2026-08-23 — see [`AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md).
- `std::unique_ptr<OvertoneComponent> testGenerator` — the single hardcoded generator instance.

**Other private fields**
- `AddictiveAudioProcessor& audioProcessor`
- `DomainStateWatcher domainStateWatcher` — the plugin's only domain-state poll timer, started by its own constructor and stopped by its destructor. No accessor; passed by reference into `OvertoneComponent` at construction. Declared **before** the panels, so every component holding a watch is destroyed while the watcher still exists.
- *(`headerHeight` and `modulatorDividerPercentage` moved to [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) on 2026-07-26; `modulatorDividerPercentage` was then deleted outright on 2026-08-23 when the dock became fixed-height and nothing honoured it any more.)*
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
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
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)

## Why the editor owns the console controller

The console opens into the editor's floating layer and re-lays out the editor's tree, so its controller is declared after that layer and destroyed before it.

## Computer-keyboard notes (2026-10-03)

The editor owns a `QwertyNoteInput` as a key listener, so notes play whichever child has focus, and saves the voice section's toggle per host type through `UserSettingsManager`.

## No corner grip (2026-10-04)

The bottom-right resize grip is gone, because the standalone window's frame and a host's own window frame already resize the editor.

## Keyboard navigation (2026-10-04)

- The editor is the root level, holding the four regions the developer chose: plugin header, tab content, modulation dock and keyboard strip.
- Navigation keys reach the controller only after the focused component declined them, and every mouse press re-seeds the selection through the editor's catch-all `mouseDown`.
- The editor wires the "Keyboard Navigation" entry to one help window, bringing an open one forward instead of stacking another, and titles its regions for screen readers.


## Keyboard navigation wiring (2026-10-04)

The editor applies the stored keyboard-navigation flag to the controller right after building it, and the preset menu's checkbox stores and applies a new one.


## The editor as a NavigationHost (2026-10-04)

The editor implements `NavigationHost`, so parameter popups are parented to it, below the ring, where navigation keys reach them.

## Manual button (2026-10-05)

- The manual button moved into the preset browser so every header's manual button sits and looks the same.

## Right-click (2026-10-05)

- A right-click only closes the tooltip because the developer wanted it to, so chrome's own entries are reached by Alt+Enter.

- 2026-10-23: the editor owns the overtone and modulation preset targets and the three header browsers' bindings, which replace the three Init wirings.

## The Mod Matrix (2026-10-24)

2026-10-24: the Assign tab hosts the Mod Matrix instead of an empty panel.

## Chip drag onto a strip (2026-10-24)

2026-10-24: a chip drags onto a Mod Matrix strip to add its modulator at zero depth, as the developer settled for adding from the tab.

## 2026-10-28 — The modulator rack scrolls sideways

The rack's cards sit in a horizontal viewport with no visible bar, because the developer wants the rack to scroll in the final plugin rather than shrink its cards at narrow widths.

**Live cables for the Mod Matrix (2026-10-29).** The editor hands the Mod Matrix a function listing one `LiveCable` per patch cable, named "<source instance> > <destination instance>", so the add-parameter menu offers only cables that exist.

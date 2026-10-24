# FloatingWindowComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/FloatingLayerComponent.md`](docs/human-documentation/src/Graphics/Components/General/FloatingLayerComponent.md) — the only thing that creates one
- [`docs/human-documentation/src/Graphics/Configs/Components/FloatingWindowConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/FloatingWindowConfig.md) — its sizes and its minimum
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the base, and where `floating` lives
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the title bar
- [`docs/glossary.md#floating-layer`](docs/glossary.md#floating-layer)

## Role
One floating window: a panel hosting arbitrary content, dragged by its title bar and resized from its
bottom-right corner.

## Design reasoning

**It derives `PanelComponent`**, so the header, the border, the padding and the config-driven styling
all come for free — and it sets `setFloating(true)`, which is what that flag was always for. The
header then draws its floating bar style instead of the docked one, which is how a window reads as
lifted off the interface without needing a second palette.

**Composition, not inheritance, for content.** The window holds a `unique_ptr<Component>` and sizes it
to the content band. An editor therefore knows nothing about windows, which keeps the same content
reusable in a different host — a later detach-in-place feature, or an effect editor in the patcher,
would want exactly that.

**The close button asks; it does not act.** `PanelComponent` wires the header's close to its own
`close()`, which detaches and deletes the panel under a non-editor parent — and a window *is* under a
non-editor parent, so it would self-destruct while the layer that owns it still held a `unique_ptr`
to it. The constructor rewires that to `onCloseRequested`, and the layer acts on it — deferred, so the
window is not destroyed inside its own button's click.

**A drag starts on the title bar and nowhere else.** The window listens on its header *and its
children*, so it has to tell a press on the strip from a press on the close button by identity.
Without that, dismissing a window would also have moved it — which reads as the window running away
rather than as a bug. The same rule keeps a drag inside the hosted content from dragging the window
out from under the pointer.

**A press anywhere raises the window, including on the content.** Clicking a window is what says
"work in this one"; requiring the title bar for that would make the window you are editing sink
behind one you are not.

**Drag and resize use the vendored JUCE helpers** — `juce::ComponentDragger` and
`juce::ResizableCornerComponent` with a `ComponentBoundsConstrainer` — rather than hand-rolled
arithmetic. The constrainer is what makes a resize below the minimum *clamp* instead of inverting the
window, and it is the part this class can get wrong, so it is what the tests drive.

**No constrainer is passed to the drag.** Keeping the title bar reachable is the *layer's* rule,
applied in the layer's coordinates against the layer's bounds; a constrainer here would clamp against
this window's parent with a second, disagreeing set of limits. The layer re-clamps in
`childBoundsChanged()` instead.

**The grip sits against the window's own corner, not the content band's.** Inset by the padding it
would leave a strip of border that looks grabbable and is not.

## History & evolution

**Created 2026-09-05**, as the second chapter of the floating-window system. It has no prior form.

**`resized()` chained `PanelComponent::resized()` FIRST, and that was silently wrong.** The reasoning
was that the base's pass places the header and therefore decides the content band, so it had to run
before the content was placed. It does not: `getContentTop()` reads the header's *config* height and
the padding, neither of which needs the pass. What chaining it first actually did was run the base's
child-visibility sweep while the resize grip was still at (0, 0) — above the content top, so it was
hidden as "inside the header" and never shown again. Nothing failed; the grip simply did not draw.
**Only the screenshot said so**, and only after its corner pixels were counted. Chained last now, as
`PanelComponent` requires and as every other panel here does.

## Open questions / friction with Plugin-vision

- **The resize grip is drawn by JUCE's own LookAndFeel, in hardcoded `lightgrey`/`darkgrey`.** Every
  other mark in this plugin comes from the palette, so the grip is the one thing on screen that will
  not follow a skin. Left as-is rather than given a custom painter, since the fix is a LookAndFeel
  override whose scope is bigger than this window.
- **Nothing opens a window with real content yet.** The screenshot baseline hosts a plain placeholder,
  so what it holds is the chrome — the title bar, the border, the padding band and the grip — and
  nothing about how an editor will sit inside one.
- **The keyboard model is built but only half-verified.** Escape closes a focused window, the window
  is a keyboard focus container so tab traversal stays inside it, and the editor's F6 cycles focus in
  and back out. What is *not* verified is that focus actually lands: `grabKeyboardFocus()` does
  nothing without a window peer, and no headless test has one. That round trip is owed a manual
  check.
- **F6 is a feel choice.** It is the platform-conventional "cycle panes within an application" key,
  and nothing depends on which key it is — a DAW that already claims it would be reason to change it.

## Reference

- `FloatingWindowComponent(key, content, title)` — resolves the config, takes the content, builds the
  title bar and the grip, and sets itself floating.
- `~FloatingWindowComponent()` — removes the header mouse listener and destroys the grip before the
  constrainer it points at.
- `onCloseRequested` — fired by the title bar's close button. A request; the window does not own itself.
- `onBroughtToFront` — fired on any press, so the owner can raise it.
- `resized()` — places the content in the content band and the grip in the corner, then chains the base.
- `mouseDown()` — raises the window; starts a drag only if the press was on the title bar itself.
- `mouseDrag()` — moves the window while a title-bar drag is running.
- `getContent()` — the hosted component, or nullptr.
- `getConstrainer()` — the constrainer enforcing the minimum size.
- `isTitleBarEvent()` *(private)* — whether an event began on the strip rather than one of its buttons.
- `config`, `content`, `constrainer`, `dragger`, `resizeGrip`, `draggingFromTitleBar` *(private)*.

## One menu per effect window (2026-10-24)

- 2026-10-24: Detach is offered to the content's accessory first and the window builds its own menu only when it is refused, because the developer wanted an effect window to show one menu rather than two.

## Source files

**Documents this file:**
- [`src/Graphics/Components/General/FloatingWindowComponent.h`](src/Graphics/Components/General/FloatingWindowComponent.h)
- [`src/Graphics/Components/General/FloatingWindowComponent.cpp`](src/Graphics/Components/General/FloatingWindowComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/General/FloatingLayerComponent.h`](src/Graphics/Components/General/FloatingLayerComponent.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Configs/Components/FloatingWindowConfig.h`](src/Graphics/Configs/Components/FloatingWindowConfig.h)

## Keyboard navigation (2026-10-04)

- A navigation level outside the editor's tree, which makes each window a root of its own.
- The level carries a Title Case title, which a screen reader announces as the group's name.

## Detach in the title bar (2026-10-05)

- Detach sits in the floating title bar because the developer wanted it in the header, and the OS window keeps a strip because its native title bar takes no custom buttons.

`setContentSize()` lets the layer open a window at its content's own size, so an effect editor opens with every knob showing.

Since 2026-10-18 its title bar carries the window menu with Detach, replacing setTitleBarAccessories(), because every floating window detaches the same way.

- 2026-10-23: content that is a `TitleBarAccessoryProvider` gets its accessory placed in the header, which lets go of it before the content leaves.

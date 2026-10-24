# EffectWindowContentComponent

Source: [`src/Effects/Canvas/EffectWindowContentComponent.h`](src/Effects/Canvas/EffectWindowContentComponent.h)

## Design reasoning

- Each effect window owns its instance's target, browser and binding, and builds none of them in a screenshot entry.

## One menu per effect window (2026-10-24)

- 2026-10-24: the content adopts its window's Detach or Attach into the preset browser's menu, because the developer wanted an effect window to show one menu rather than two.

## The effect manual button (2026-10-24)

- 2026-10-24: the browser's manual button and Manual entry open the effect's scoped manual, because the developer wanted it to open the effect's own manual section the way the generator's and the dock's do.

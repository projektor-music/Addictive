# CardShadow

The slight shadow down and to the right that free-standing cards cast: oscillator cards, insert cards, the OSC tab's slot boxes, effect faces including Audio In and Out, modulator cards and Mod Matrix strips (developer, 2026-12-06).

## Design reasoning

- Three stacked 10 % black layers offset 1, 2 and 3 px fade the shadow out over 3 px; a blurred `juce::DropShadow` was rejected because its per-paint image blur would run under every meter and knob repaint.
- A component cannot paint outside its own bounds, so the card's parent paints the shadow before its children, reading a component property the card is marked with.
- Generator cards are laid out 3 px narrower than their list so the right-hand shadow has room to show.

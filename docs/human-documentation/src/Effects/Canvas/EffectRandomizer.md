# EffectRandomizer

The Randomization folder's three actions on one effect instance: Randomize, Vary (10, 25 and 50 %) and Random Preset.

## Design reasoning

- It lives in both the effect window's preset menu and the canvas face's header right-click menu, because the developer wanted it reachable on the Effects page itself (2026-12-06); the window-only placement R2 describes was rejected as the only home.
- Mix, Output, Makeup, Auto Gain and Gain Scale never move, so a roll never jumps the effect's loudness or its dry/wet balance.
- Randomize draws over each control's travel, so a skewed control draws the way its knob moves, and draws the mode and option too; Vary leaves modes alone.
- A Filter draws its type first, then its cutoff from the half of the travel the type suits, the one type-conditioned override R5 names.
- Every leaf keeps the menu open, so a roll that did not land can be rolled again at once.
- Locks and undo are not built, since neither system exists yet.

Since 2026-12-06 the folder, the Vary amounts and the preset pick live in Randomization, shared with generators and modulators.

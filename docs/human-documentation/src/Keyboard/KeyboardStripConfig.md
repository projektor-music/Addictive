# KeyboardStripConfig

Source: [`KeyboardStripConfig.h`](src/Keyboard/KeyboardStripConfig.h)

Styles the keyboard strip: its colours, the keys' geometry and the three fixed section widths.

## The lowest note and the caption key (2026-10-03)

The keys start at C-1 (MIDI 12) for more notes, and `scaleCaptionKey` styles the scale section's caption.

## The scale marker (2026-10-04)

`scaleMarkerKey` and `scaleMarkerHeight` replace the two dimmed-key colours, because the keyboard now marks in-scale keys rather than dimming the others.

## The section gap and a centred caption (2026-10-04)

`sectionGap` sets the space either side of the scale divider, and the scale caption uses its own centred `KeyboardHighlightTextLabelStatic` key.

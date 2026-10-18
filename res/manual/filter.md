# Filter {#filter}

### Beginner

A clean filter that removes or boosts part of the spectrum: low pass, high pass, band pass, notch or peak. The face's curve includes Drive and Mix, so at 0 % Mix it lies flat.

### Advanced

*Advanced notes are still to be written.*

### Expert

A zero-delay state-variable filter, so the cutoff can sweep at audio rate from a modulator without zipper noise or blowing up.

## Type {#filter.type}

### Beginner

Chooses what the filter keeps: lows, highs, a band, everything but a band, or a boosted band.

### Advanced

*Advanced notes are still to be written.*

### Expert

Peak boosts or cuts by Peak Gain around the cutoff; the others leave the passband at unity.

## Slope {#filter.slope}

### Beginner

How steeply the filter cuts beyond the cutoff: 6 to 48 dB per octave for Low Pass and High Pass, 12 or 24 for the others.

### Advanced

*Advanced notes are still to be written.*

### Expert

Every 12 dB adds a stage in series and 6 and 18 dB add a gentler one ahead of them; resonance rides on the sharpest stage, so it does nothing at 6 dB.

## Cutoff {#filter.cutoff}

### Beginner

The frequency where the filter starts to act.

### Advanced

*Advanced notes are still to be written.*

### Expert

Cutoff glides smoothly in pitch within each block, so fast automation and modulation stay clean.

## Resonance {#filter.resonance}

### Beginner

Emphasises the frequencies right at the cutoff.

### Advanced

*Advanced notes are still to be written.*

### Expert

At 0 % the filter is perfectly flat up to the cutoff; push it high for a ringing, vocal peak.

## Drive {#filter.drive}

### Beginner

Saturates the sound before it is filtered.

### Advanced

*Advanced notes are still to be written.*

### Expert

At 0 dB the drive stage is skipped entirely, so the filter stays clean until you turn it up.

## Key Track {#filter.keyTrack}

### Beginner

Makes the cutoff follow the note you play.

### Advanced

*Advanced notes are still to be written.*

### Expert

At 100 % the cutoff moves one octave per octave played, pivoting around C3.

## Spread {#filter.spread}

### Beginner

Moves the left and right cutoffs apart for a wider sound.

### Advanced

*Advanced notes are still to be written.*

### Expert

The left channel goes down and the right up by half the spread each, in semitones.

## Peak Gain {#filter.peakGain}

### Beginner

How much the Peak type boosts or cuts around the cutoff.

### Advanced

*Advanced notes are still to be written.*

### Expert

Only the Peak type uses it; at 24 dB its gain is shared between the two stages.

## Mix {#filter.mix}

### Beginner

Blends the filtered sound with the original.

### Advanced

*Advanced notes are still to be written.*

### Expert

Below 100 % the dry signal returns, which softens a steep cut without moving the cutoff.

## Output {#filter.output}

### Beginner

Sets the filter's output level.

### Advanced

*Advanced notes are still to be written.*

### Expert

Use it to match the level after a deep cut or a strong resonance, so a bypass comparison is fair.

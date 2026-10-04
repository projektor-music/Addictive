# Scale {#musicalScale}

### Beginner

Snaps the oscillator's pitch to a key and scale, so transposing never leaves the scale.

### Advanced

*Advanced notes are still to be written.*

### Expert

The snap runs after stepped transposition and before fine detune: its input is the note plus octave and semitone, plus coarse pitch while Coarse is on, and cents never enter it.

## Key {#osc_scale_key}

### Beginner

The scale's root note.

### Advanced

*Advanced notes are still to be written.*

### Expert

An enum entry from 0 to 11, one per semitone starting at C; default 0.

## Scale {#osc_scale_type}

### Beginner

Which scale notes snap to; Off leaves pitch alone.

### Advanced

*Advanced notes are still to be written.*

### Expert

One of Off, Diatonic, Harmonic Minor, Melodic Minor, Pentatonic Major, Pentatonic Minor, Blues and Whole Tone, default Off; a scale with several rotations opens its modes as a submenu, stored separately in `osc_scale_mode`.

## Coarse {#osc_scale_coarse}

### Beginner

When on, sliding Coarse Pitch walks the scale in steps; when off, it glides freely over the snapped note.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default on, that decides whether `coarsePitch` is added before the snap or after it.

## Freq {#osc_scale_freq_offset}

### Beginner

When on, the frequency offset leaves the note itself where the scale put it.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default on, that exempts harmonic 1 from `frequencyOffset` so the pitch holds while every higher partial still shifts; it does nothing while the scale is Off.

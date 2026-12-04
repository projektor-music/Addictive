# Filter {#filter}

### Beginner

A clean filter that removes or boosts part of the spectrum: low pass, high pass, band pass, notch or peak. Use it to darken a sound, thin out its low end, or sweep it for a build-up.

![The Filter window](filter.png)

### Advanced

Modulate Cutoff with an envelope for plucks and squelchy basses, or with an LFO for wobbles. The face's curve includes Drive and Mix, so at 0 % Mix it lies flat.

### Expert

A zero-delay state-variable filter, so the cutoff can sweep at audio rate from a modulator without zipper noise or blowing up.

## Type {#filter.type}

### Beginner

Chooses what the filter keeps: Low Pass keeps the lows, High Pass the highs, Band Pass a band, Notch everything but a band, and Peak boosts or cuts a band.

### Advanced

Low Pass is the classic synth filter for basses and plucks, High Pass clears the low end out of pads and effects, and a moving Notch gives a phaser-like sweep.

### Expert

Low Pass, High Pass, Band Pass, Notch or Peak, default Low Pass; Peak boosts or cuts by Peak Gain around the cutoff, and the others leave the passband at unity.

## Slope {#filter.slope}

### Beginner

How steeply the filter cuts beyond the cutoff: 6 to 48 dB per octave for Low Pass and High Pass, 12 or 24 for the others.

### Advanced

Gentle slopes sound natural, while steep ones remove frequencies decisively, such as clearing the low end under a bass. Resonance does nothing at 6 dB.

### Expert

Default 12 dB; every 12 dB adds a stage in series, 6 and 18 dB add a gentler one ahead of them, and resonance rides on the sharpest stage.

## Cutoff {#filter.cutoff}

### Beginner

The frequency where the filter starts to act; turn it down on a low pass for a darker sound.

### Advanced

It is the control to modulate: an envelope gives each note a bright start that closes down, and an LFO gives wobbles.

### Expert

From 20 Hz to 20 kHz, default 1 kHz, skewed so 1 kHz sits at the centre; it glides smoothly in pitch within each block, so fast automation and modulation stay clean.

## Resonance {#filter.resonance}

### Beginner

Emphasises the frequencies right at the cutoff, for a sharper, more vocal sound.

### Advanced

Push it high with a moving cutoff for squelchy acid lines and whistling sweeps.

### Expert

From 0 to 100 %, default 10 %; at 0 % the filter is perfectly flat up to the cutoff.

## Drive {#filter.drive}

### Beginner

Saturates the sound before it is filtered, for extra grit and warmth.

### Advanced

Drive adds harmonics that the filter then shapes, so a driven low pass sounds thicker than a clean one at the same cutoff.

### Expert

From 0 to 24 dB, default 0; at 0 dB the drive stage is skipped entirely.

## Key Track {#filter.keyTrack}

### Beginner

Makes the cutoff follow the note you play, so high notes do not sound duller than low ones.

### Advanced

Around 50 % keeps a bass's tone balanced across the keyboard, and 100 % makes a resonant peak play in tune with the notes.

### Expert

From 0 to 100 %, default 0; at 100 % the cutoff moves one octave per octave played, pivoting on middle C (MIDI note 60).

## Spread {#filter.spread}

### Beginner

Moves the left and right cutoffs apart for a wider sound.

### Advanced

Combine it with a moving cutoff for a sweep that travels across the stereo field, and keep it at 0 on basses that must stay centred.

### Expert

From -24 to 24 semitones, default 0; the left cutoff goes down and the right one up by half the spread each.

## Peak Gain {#filter.peakGain}

### Beginner

How much the Peak type boosts or cuts around the cutoff.

### Advanced

Boost to sweep a resonant band through a sound, or cut to tame a harsh frequency; the other types ignore it.

### Expert

From -24 to 24 dB, default 6 dB; at a 24 dB slope the gain is shared between the two stages.

## Mix {#filter.mix}

### Beginner

Blends the filtered sound with the original.

### Advanced

Below 100 % the dry signal returns, which softens a steep cut without moving the cutoff.

### Expert

From 0 to 100 %, default 100 %.

## Output {#filter.output}

### Beginner

Sets the filter's output level.

### Advanced

Use it to match the level after a deep cut or a strong resonance, so a comparison with bypass is fair.

### Expert

From -24 to +12 dB, default 0.

# Distortion {#dist}

### Beginner

Adds grit, warmth or destruction by bending the waveform, from gentle saturation to wavefolding. Use it to make a bass growl, a lead cut through, or a pad sound warmer.

![The Distortion window](distortion.png)

### Advanced

Distorting a sound adds new harmonics, so a filter or EQ after it shapes the result far more than one before it; the built-in pre and post cuts cover the most common moves.

### Expert

Twelve modes in five families, run oversampled so harsh settings alias as little as possible.

## Mode {#dist.mode}

### Beginner

Chooses the kind of distortion, grouped as Analog, Pedal, Clipping, Shaping and Folding.

### Advanced

Tube and Tape are warm and forgiving, Overdrive, Distortion and Fuzz are guitar-pedal flavours, Soft Clip and Hard Clip round or square off the peaks, Asymmetric and Rectify add even harmonics and octave-up tones, and Wavefold and Sine Fold fold the wave back on itself for metallic, synthetic overtones.

### Expert

Tube, Tape, Diode, Overdrive, Distortion, Fuzz, Soft Clip, Hard Clip, Asymmetric, Rectify, Wavefold or Sine Fold, default Tube. Tube clips its negative half harder and lower and sags with level, Tape loses top end as Drive rises, Diode bites sharply and unevenly, Overdrive clips only the highs and keeps the lows clean, Distortion is an op-amp clip that narrows its bandwidth as Drive rises, before a darkening tone filter, Fuzz runs starved and lopsided and gates out as notes decay, and Asymmetric clips its top hard and its bottom soft and low.

## Drive {#dist.drive}

### Beginner

How hard the sound is pushed into the distortion.

### Advanced

Modulate it with an envelope so each note starts dirty and cleans up as it fades, or the other way round; with Auto Gain at 100 % the level stays roughly constant as you raise it. Each mode keeps its own sound from Drive alone, so the uneven modes stay uneven and Tape and Distortion darken as you push them.

### Expert

From 0 to 48 dB, default 12 dB.

## Bias {#dist.bias}

### Beginner

Shifts the waveform before it is distorted, making the effect uneven and adding even harmonics.

### Advanced

Small amounts add a warm, tube-like asymmetry, while large ones make the distortion lopsided and buzzy; modulate it for a tone that moves without changing in level.

### Expert

From -100 to 100 %, default 0, added before Drive so its full range moves the curve across the whole input; DC Filter removes the offset it creates.

## Character {#dist.character}

### Beginner

Each mode's own secondary control.

### Advanced

It sets the asymmetry for Tube and Asymmetric, the hardness for Soft Clip, a softer knee below 50 % or a slight fold above it for Hard Clip, the tone for the pedals and the fold offset for the folders, so sweep it after choosing a mode.

### Expert

From 0 to 100 %, default 50 %.

## Pre Low Cut {#dist.preLowCut}

### Beginner

Removes lows before the distortion, for a tighter sound.

### Advanced

Raise it to keep a bass's sub out of the distortion, so the low end stays clean while the upper harmonics growl.

### Expert

From 20 Hz to 2 kHz, default 20 Hz, skewed so 200 Hz sits at the centre, with a fixed 12 dB per octave slope.

## Pre High Cut {#dist.preHighCut}

### Beginner

Removes highs before the distortion, for a smoother sound.

### Advanced

Lower it to tame fizz, since high frequencies going in come out as harsh, dense overtones.

### Expert

From 1 kHz to 20 kHz, default 20 kHz, skewed so 6 kHz sits at the centre, with a fixed 12 dB per octave slope.

## Post Low Cut {#dist.postLowCut}

### Beginner

Removes lows after the distortion.

### Advanced

Use it to clear the muddy low end that heavy distortion builds up.

### Expert

From 20 Hz to 2 kHz, default 20 Hz, skewed so 200 Hz sits at the centre, with a fixed 12 dB per octave slope.

## Post High Cut {#dist.postHighCut}

### Beginner

Removes harsh highs after the distortion.

### Advanced

A post high cut around 5 to 8 kHz turns a fizzy distortion into a warm, amp-like one.

### Expert

From 1 kHz to 20 kHz, default 20 kHz, skewed so 6 kHz sits at the centre, with a fixed 12 dB per octave slope.

## Post Tilt {#dist.postTilt}

### Beginner

Tilts the distorted tone darker or brighter.

### Advanced

It is a quick way to balance a distortion without reaching for an EQ: tilt down for warmth, up for presence.

### Expert

From -12 to 12 dB, default 0; it pivots at 1 kHz, cutting half the gain below and adding half above.

## Mix {#dist.mix}

### Beginner

Blends the distorted sound with the original; the face's curve bends toward a straight line as Mix falls.

### Advanced

Blending a heavily driven signal under the clean one adds bite while keeping the original's body and punch.

### Expert

From 0 to 100 %, default 100 %; the dry signal is delayed to match the oversampling, so blending never smears the phase.

## Output {#dist.output}

### Beginner

Sets the distortion's output level.

### Advanced

Use it to match levels for a fair comparison with bypass.

### Expert

From -24 to +12 dB, default 0.

## Auto Gain {#dist.autoGain}

### Beginner

Turns the output down as Drive goes up, so louder never fools you into thinking better.

### Advanced

Lower it when you want Drive to make the sound louder as well as dirtier, such as for a swell.

### Expert

From 0 to 100 %, default 100 %; at 100 % it divides by the square root of the drive gain.

## DC Filter {#dist.dcFilter}

### Beginner

Removes the offset Bias leaves behind, which keeps the sound centred; leave it on unless you want that offset in the sound.

### Advanced

The offset is inaudible on its own but eats headroom and can thump when a note starts or stops.

### Expert

On or off, default on; a 10 Hz high pass after the shaper.

## Pre Filter {#dist.preFilter}

### Beginner

Turns Pre Low Cut and Pre High Cut on or off together, so the full signal can reach the distortion.

### Advanced

Switch it off to compare the filtered and unfiltered input quickly without losing the cut settings.

### Expert

On or off, default on; off, both cuts leave the path, including Pre Low Cut's 20 Hz floor.

## Post Filter {#dist.postFilter}

### Beginner

Turns Post Low Cut and Post High Cut on or off together, so nothing trims the distorted sound.

### Advanced

Switch it off to compare the filtered and unfiltered result quickly without losing the cut settings.

### Expert

On or off, default on; off, both cuts leave the path, including Post Low Cut's 20 Hz floor.

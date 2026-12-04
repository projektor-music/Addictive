# Compressor {#comp}

### Beginner

Evens out the level: loud parts are turned down, and quiet parts can be lifted up. Use it to make a sound punchier and more consistent, or to duck it under another sound.

![The Compressor window](compressor.png)

### Advanced

A slow attack with a medium release adds punch to plucks and basses, while a fast attack and release flatten a sound into a dense, upfront tone.

### Expert

A feed-forward compressor with downward and upward compression in one curve, four characters and an optional sidechain.

## Graph {#comp.graph}

### Beginner

Shows how input level maps to output level; drag the dots to change the thresholds and ratios.

### Advanced

The threshold dots move sideways, and the ratio dots at the left and right edges move up and down.

## Mode {#comp.mode}

### Beginner

Chooses the character: Clean, Glue, FET or Opto.

### Advanced

Clean stays transparent, Glue gently holds layered sounds together, FET is fast with a bite for aggressive sounds, and Opto is smooth for pads and sustained tones.

### Expert

Default Clean; Glue and Opto measure RMS and Clean and FET peaks, Opto releases fast then slow, and Glue slows its release as it works harder.

## Detector {#comp.detector}

### Beginner

Chooses what the compressor listens to: its own input, the sidechain input, or whichever is louder.

### Advanced

Cable another mixer channel into the second input node and choose Sidechain to duck this sound whenever that one plays, the pumping effect of dance music.

### Expert

Internal, Sidechain or Both, default Internal.

## Threshold {#comp.threshold}

### Beginner

The level above which the sound is turned down; lower it to compress more of the signal.

### Advanced

Watch the graph while a note plays and set the threshold just below the loudest peaks for gentle control, or deep into the sound for heavy squashing.

### Expert

From -60 to 0 dB, default -18 dB.

## Ratio {#comp.ratio}

### Beginner

How strongly the sound above the threshold is turned down.

### Advanced

At 4:1, a sound 4 dB over the threshold comes out 1 dB over; 2:1 is gentle, and 10:1 and above acts like a limiter.

### Expert

From 1:1 to 20:1, default 4:1, skewed so 4:1 sits at the centre.

## Upward Threshold {#comp.upThreshold}

### Beginner

The level below which quiet sound is lifted up.

### Advanced

Use it to bring up the quiet tail of a pluck or the room in a reverb without touching the loud start.

### Expert

From -80 to 0 dB, default -40 dB; the lift is capped at 24 dB and fades out near silence, so noise is never pumped up.

## Upward Ratio {#comp.upRatio}

### Beginner

How strongly quiet sound below the upward threshold is lifted; at 1:1 upward compression is off.

### Advanced

Raise it with a low upward threshold for a dense, sustained sound whose tails hang on as long as its attacks.

### Expert

From 1:1 to 20:1, default 1:1, skewed so 2:1 sits at the centre.

## Attack {#comp.attack}

### Beginner

How fast the compressor reacts when the sound gets louder.

### Advanced

A slower attack lets the start of each note through before the compression grabs it, for more punch.

### Expert

From 0.1 to 300 ms, default 10 ms, skewed so 10 ms sits at the centre.

## Release {#comp.release}

### Beginner

How fast the compressor lets go when the sound gets quieter.

### Advanced

Too fast a release makes the level pump audibly; set it to breathe with the rhythm of the part, or make it pump on purpose for a dance-music feel.

### Expert

From 5 to 3000 ms, default 150 ms, skewed so 150 ms sits at the centre.

## Knee {#comp.knee}

### Beginner

How gently compression starts around the threshold.

### Advanced

A wide knee makes compression less noticeable, and a hard knee of 0 dB makes it grab decisively.

### Expert

From 0 to 24 dB, default 6 dB; compression blends in over that many decibels, Glue keeps at least 6 dB, and FET halves it.

## Detector Low Cut {#comp.detectorLowCut}

### Beginner

Stops low bass from triggering the compressor.

### Advanced

Raise it when a bass-heavy sound pumps too much; it filters only what the compressor listens to, never the sound itself.

### Expert

From 20 to 500 Hz, default 20 Hz, skewed so 100 Hz sits at the centre.

## Stereo Link {#comp.stereoLink}

### Beginner

How much the left and right channels are compressed together.

### Advanced

At 100 % both sides follow the louder one, so the stereo image never shifts; lower it to let a wide sound breathe on each side.

### Expert

From 0 to 100 %, default 100 %.

## Makeup {#comp.makeup}

### Beginner

Turns the compressed sound back up.

### Advanced

Match it to the reduction so a comparison with bypass is fair, since louder always sounds better at first.

### Expert

From -12 to +24 dB, default 0.

## Mix {#comp.mix}

### Beginner

Blends the compressed sound with the original.

### Advanced

Below 100 % this is parallel compression, which keeps the dry signal's attacks while the compressed part adds body.

### Expert

From 0 to 100 %, default 100 %.

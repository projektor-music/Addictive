# EQ {#eq}

### Beginner

An eight-band equaliser for shaping the tone: boost or cut any part of the spectrum, or trim the lows and highs away. Use it to remove mud, add air, or carve room for other sounds.

![The EQ window](eq.png)

### Advanced

Cut narrow and boost wide: a narrow cut removes a harsh ring without dulling the sound, while a wide boost warms or brightens it naturally. The face shows the combined curve, and the numbered band dots live in the pop-out window.

### Expert

Every band runs on the same zero-delay state-variable filter as the Filter, so bands can be swept or modulated smoothly.

## Curve {#eq.curve}

### Beginner

Shows the combined response of every enabled band; drag a numbered dot to move its band.

### Advanced

Drag a dot for frequency and gain, scroll over it for Q, double-click empty space to switch on the nearest unused band, and right-click a dot for its type, slope, placement or Disable.

## Band On {#eq.bandEnabled}

### Beginner

Switches a band on or off; every band starts off, and a band that is off leaves the sound untouched and costs nothing.

## Band Type {#eq.bandType}

### Beginner

Chooses the band's shape: a bell, a low or high shelf, a low or high cut, a notch, a band pass or a tilt shelf.

### Advanced

Use the cuts to clear rumble and fizz, the shelves for broad warmth or air, and a bell for one area. Tilt pivots around the band frequency, cutting half the gain below and adding half above, a one-control way to make a sound darker or brighter.

### Expert

Bell, Low Shelf, High Shelf, Low Cut, High Cut, Notch, Band Pass or Tilt Shelf; band 1 defaults to Low Cut, band 8 to High Cut and the rest to Bell.

## Band Slope {#eq.bandSlope}

### Beginner

How steeply a cut band removes frequencies, from 6 to 48 dB per octave.

### Advanced

A 6 or 12 dB cut sounds natural, while 36 or 48 dB clears a range away completely, such as the lows under a pad.

### Expert

6, 12, 24, 36 or 48 dB, default 12 dB; steeper slopes stack more filter stages in a Butterworth arrangement, and Q still shapes the knee.

## Band Placement {#eq.bandPlacement}

### Beginner

Chooses which part of the stereo signal the band works on: both channels, left, right, mid or side.

### Advanced

Mid and side treat the centre and the width separately, for example to clean the lows from the sides only so the bass stays centred, or to add air to the sides for a wider sound.

### Expert

Stereo, Left, Right, Mid or Side, default Stereo.

## Band Frequency {#eq.bandFreq}

### Beginner

The frequency the band works around.

### Advanced

To find a frequency worth cutting, boost a narrow bell, sweep it until the problem jumps out, then turn the boost into a cut.

### Expert

From 20 Hz to 20 kHz, skewed so 1 kHz sits at the centre; the bands default to 60, 150, 350 and 800 Hz and 1.8, 3.5, 7 and 12 kHz, and a move glides smoothly in pitch.

## Band Gain {#eq.bandGain}

### Beginner

How much the band boosts or cuts.

### Advanced

Only bells, shelves and the tilt use it, and Gain Scale multiplies it, so you can tame or exaggerate the whole curve at once.

### Expert

From -24 to 24 dB, default 0.

## Band Q {#eq.bandQ}

### Beginner

How narrow or wide the band is.

### Advanced

A high Q gives a narrow, surgical band and a low one a broad, gentle one; on a cut, Q above 0.71 adds a resonant bump at the corner, and below it rounds the knee off.

### Expert

From 0.1 to 18, default 0.71, skewed so 1 sits at the centre.

## Output {#eq.output}

### Beginner

Sets the EQ's output level.

### Advanced

Use it to match the level after heavy boosts, so a comparison with bypass is fair.

### Expert

From -24 to +12 dB, default 0.

## Gain Scale {#eq.gainScale}

### Beginner

Scales every band gain at once, from none to double.

### Advanced

At 0 % the boosts and cuts disappear while the cut bands stay, and above 100 % the whole curve is exaggerated; modulate it to fade an EQ move in and out.

### Expert

From 0 to 200 %, default 100 %.

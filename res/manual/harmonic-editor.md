# Harmonic Editor {#harmonicEditor}

### Beginner

The bars set each harmonic's volume and phase; drag across them to draw a spectrum.

### Advanced

*Advanced notes are still to be written.*

### Expert

Each bar edits one element of a 512-element domain-state array, so the whole array is one manual entry.

## Harmonic Volume {#harmonic_volume}

### Beginner

How loud each harmonic is.

### Advanced

*Advanced notes are still to be written.*

### Expert

A 512-element array from 0 to 1, defaulting to `0.67 / (h + 1)` for harmonic index `h`, which is a sawtooth.

## Harmonic Phase {#harmonic_phase}

### Beginner

Where in its cycle each harmonic starts.

### Advanced

*Advanced notes are still to be written.*

### Expert

A 512-element array from 0 to 1 in cycles; harmonics 1, 3, 5 and so on default to half a cycle and the rest to 0.

## Zoom {#harmonicEditor.zoom}

### Beginner

Widens or narrows the bars.

### Advanced

*Advanced notes are still to be written.*

### Expert

The column width in whole pixels, from 5 to 40, default 15; it changes the view only.

## Slope {#harmonicEditor.slope}

### Beginner

Displays the volumes relative to the default sawtooth, so small harmonics are easier to edit.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0 to 1, default 0; the bar shows a blend of the stored value and its position relative to the sawtooth default, snapping to the middle at full slope:

```cpp
const double relative = (paramValue < defaultValue)
    ? 0.5 * (paramValue / defaultValue)
    : 0.5 + 0.5 * ((paramValue - defaultValue) / (1.0 - defaultValue));

double result = (1.0 - slopeAmount) * paramValue + slopeAmount * relative;
```

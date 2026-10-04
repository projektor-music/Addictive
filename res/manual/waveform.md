# Waveform Display {#waveform}

### Beginner

Shows the sound as one drawn cycle, as the measured output, or as a spectrum.

### Advanced

*Advanced notes are still to be written.*

### Expert

The display hosts one view at a time behind the same frame, and only the visible view runs its timer.

## Computed {#waveform.viewComputed}

### Beginner

Shows one cycle of the waveform the harmonics describe.

### Advanced

*Advanced notes are still to be written.*

### Expert

Reconstructs one cycle from the harmonic arrays on a phase axis, applying the same count silencing and phase rotation the engine does; it only reads state.

## Measured {#waveform.viewMeasured}

### Beginner

Shows what the oscillator is actually playing, like an oscilloscope.

### Advanced

*Advanced notes are still to be written.*

### Expert

A triggered trace of the generator's output read from its audio tap; a failed read keeps the previous frame.

## Spectrum {#waveform.viewSpectrum}

### Beginner

Shows how loud each frequency in the output is.

### Advanced

*Advanced notes are still to be written.*

### Expert

A windowed 4096-point FFT of the summed output in dB, from 20 Hz to 22.5 kHz on a log axis, with fast-rising and slow-falling smoothing.

## Scale {#waveform.scale}

### Beginner

Chooses whether the trace fills the view or keeps its true size.

### Advanced

*Advanced notes are still to be written.*

### Expert

Normalised scales to the trace's own peak; Absolute scales to the default sawtooth's peak in the computed view and to full scale in the measured view.

## Time {#waveform.time}

### Beginner

Chooses how many milliseconds the measured view shows.

### Advanced

*Advanced notes are still to be written.*

### Expert

Picks one of the display config's time options as the measured view's window.

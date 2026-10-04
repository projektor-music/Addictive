# Overtone Generator {#overtone}

### Beginner

An additive oscillator: every note is built from up to 512 sine harmonics whose volume, phase and frequency you shape.

### Advanced

*Advanced notes are still to be written.*

### Expert

Each harmonic sounds at the note's frequency times its ratio, plus any frequency offset, and a harmonic at or above half the sample rate is skipped:

```cpp
const double harmonicFrequency = fundamentalFrequency
                                     * ((double) ratios[(size_t) h]
                                        + offsetFor(h, offsetRatio, fundamentalLocked));
```

The note's frequency is `440 * 2^((pitch - 69) / 12)` over the tuned, fractional pitch, computed in `OvertoneEngine`.

# Output {#output}

### Beginner

The oscillator's last stage: its volume, mute, polarity and clipping.

### Advanced

*Advanced notes are still to be written.*

### Expert

Mute, polarity and clipping act on the summed voices, in that order:

```cpp
double OvertoneEngine::clipped(const double sample, const bool hardOn, const bool softOn) noexcept
{
    if (hardOn)
        return juce::jlimit(-1.0, 1.0, sample);

    if (softOn)
        return std::tanh(sample);

    return sample;
}
```

## Volume {#oscVolume}

### Beginner

The oscillator's level.

### Advanced

*Advanced notes are still to be written.*

### Expert

A parameter from -60 to 0 dB, default 0, converted with `juce::Decibels::decibelsToGain` so -60 dB is silence.

## Mute {#osc_mute}

### Beginner

Silences the oscillator.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off; the voices keep running underneath, so unmuting resumes what is playing.

## Invert {#osc_polarity}

### Beginner

Flips the waveform upside down.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off, that multiplies the summed output by -1.

## Hard Clip {#osc_hard_clip}

### Beginner

Cuts off anything louder than full scale.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off, that limits the output to -1..1; it wins over Soft Clip when both are on.

## Soft Clip {#osc_soft_clip}

### Beginner

Rounds off loud peaks smoothly.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off, that passes the output through `std::tanh`.

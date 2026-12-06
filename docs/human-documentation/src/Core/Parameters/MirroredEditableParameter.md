# MirroredEditableParameter

Presents another EditableParameter negated, so a widget shows it as a negative value and drags it the other way.

## Design reasoning

- Built for the keyboard strip's bend-down range (2026-12-06): the developer wanted it to read with a minus sign and drag down for a deeper bend.
- Storage stays positive, because `VoicePool::bendSemitones` multiplies a negative wheel position by the stored range; mirroring the presentation rather than the storage leaves the engine untouched.
- Typing takes the negative number, since the parameter popup clamps typed text to the presented range before converting it.

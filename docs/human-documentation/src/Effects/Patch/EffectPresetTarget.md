# EffectPresetTarget

Source: [`src/Effects/Patch/EffectPresetTarget.h`](src/Effects/Patch/EffectPresetTarget.h)

## Design reasoning

- Parameters are keyed by spec key rather than by set, so a preset loads into any instance of the same type.
- Bypass, position and cables belong to the patch, not to the effect's sound, so a preset never carries them.

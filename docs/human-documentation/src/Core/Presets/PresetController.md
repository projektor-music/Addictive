# PresetController

Source: [`src/Core/Presets/PresetController.h`](src/Core/Presets/PresetController.h)

## Design reasoning

- The asterisk compares owned values against a snapshot taken when the preset was last clean, so moving a value back clears it.

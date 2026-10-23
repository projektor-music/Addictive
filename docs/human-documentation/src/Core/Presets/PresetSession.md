# PresetSession

Source: [`src/Core/Presets/PresetSession.h`](src/Core/Presets/PresetSession.h)

## Design reasoning

- It lives on the processor and is saved with the host session, so each browser shows the same preset after an editor reopen or a host reload.
- An entry node uses `key`, never `id`, so the APVTS never mistakes it for a parameter.

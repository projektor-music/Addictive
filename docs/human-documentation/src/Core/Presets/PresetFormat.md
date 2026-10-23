# PresetFormat

Source: [`src/Core/Presets/PresetFormat.h`](src/Core/Presets/PresetFormat.h)

## Design reasoning

- The stamp is written from day one because, in the developer's words, it "will help us parse old presets in the future".
- A preset from a newer plugin version is refused outright rather than attempted, the accepted trade for being free to change structural maximum-constants between versions.
- The section-partitioned tree was scrapped on 2026-10-23, so the stamp sits on the plain APVTS-plus-domain-state root instead.
- A tree with no component property counts as global, so host sessions saved before the stamp existed still load.

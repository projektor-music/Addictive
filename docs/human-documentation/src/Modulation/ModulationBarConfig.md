# ModulationBarConfig

Source: [ModulationBarConfig.h](src/Modulation/ModulationBarConfig.h)

Layout and colour data for the assignment bar.

- The background bar's fill, outline, stroke width and rounding live here, because the bar is drawn in the padded row this config already insets (2026-10-17 question round).
- The chip margin lifts each chip's bottom 3 px inside its slot, so the background bar shows below every chip (TODO 2026-10-17, later testing).

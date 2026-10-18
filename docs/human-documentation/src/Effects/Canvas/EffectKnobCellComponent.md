# EffectKnobCellComponent

Source: [`src/Effects/Canvas/EffectKnobCellComponent.h`](src/Effects/Canvas/EffectKnobCellComponent.h)

It exists because the effect editor windows had no value readouts, so every knob now carries a draggable value field under its name (TODO 2026-10-18).

It is one shared cell so the nine knob sites cannot drift apart in layout, wiring or manual anchors.

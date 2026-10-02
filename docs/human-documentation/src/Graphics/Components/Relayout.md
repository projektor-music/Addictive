# Relayout

Source: [`Relayout.h`](src/Graphics/Components/Relayout.h)

## Why it exists

A live config edit can change a size no component was told about, so the console's repaint command re-runs every resized() in the tree rather than relying on a resize that never comes.

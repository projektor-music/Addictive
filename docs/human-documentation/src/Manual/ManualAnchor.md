# ManualAnchor

Source: [`ManualAnchor.h`](src/Manual/ManualAnchor.h), [`ManualAnchor.cpp`](src/Manual/ManualAnchor.cpp)

## Why anchors are explicit rather than derived

A derived tree path silently repoints entries when components are reordered, so a widget takes its stored value's ID and every other element gets an explicit anchor from its owner.

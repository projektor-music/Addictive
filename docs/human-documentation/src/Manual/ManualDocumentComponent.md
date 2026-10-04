# ManualDocumentComponent

Source: [`ManualDocumentComponent.h`](src/Manual/ManualDocumentComponent.h), [`ManualDocumentComponent.cpp`](src/Manual/ManualDocumentComponent.cpp)

## Why one renderer serves every surface

The tooltip and the viewer both draw through this component, so the same text can never render two ways.

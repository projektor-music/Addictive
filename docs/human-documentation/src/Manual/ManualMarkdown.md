# ManualMarkdown

Source: [`ManualMarkdown.h`](src/Manual/ManualMarkdown.h), [`ManualMarkdown.cpp`](src/Manual/ManualMarkdown.cpp)

## Why the plugin parses its own Markdown subset

Rendering on skin colours and fonts rules out `WebBrowserComponent`, so the plugin renders a small subset itself and reports everything outside it as a problem rather than guessing.

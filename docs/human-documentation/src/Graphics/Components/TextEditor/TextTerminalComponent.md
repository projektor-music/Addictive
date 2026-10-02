# TextTerminalComponent

Source: [`TextTerminalComponent.h`](src/Graphics/Components/TextEditor/TextTerminalComponent.h) · [`TextTerminalComponent.cpp`](src/Graphics/Components/TextEditor/TextTerminalComponent.cpp)

## Why it is its own widget

A log view needs pinned-to-newest scrolling and a per-line highlight, which neither a label nor a text editor offers, so it is a general widget the console uses rather than console code.

## Why an unpinned view holds still

A user scrolling back to read an older line would lose it if every new line moved the view, so only a pinned view follows the newest line.

## Why it is a read-only text editor

The developer chose a read-only `juce::TextEditor` for its scrollbar, selection and copy over extending the custom-painted terminal, accepting the loss of fill-from-bottom.

# NavigationStep

The arithmetic every navigation value leaf shares, built 2026-10-04.

## Design

- The developer chose that one arrow press moves a continuous value as far as two pixels of that control's own drag would, with Ctrl dividing it by the drag's fine ratio, so keys and drag agree on every control.
- A value whose range steps in whole intervals of at least one moves exactly one interval per press, Ctrl or not, which the developer chose over a pixel step that could skip or stall on an integer.
- Every press is one complete host gesture, so automation records each press.

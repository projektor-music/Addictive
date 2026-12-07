# Addictive — Design Standard

The visual and interaction rules every interface element meets before it is handed to the developer.
Each rule was distilled from a correction the developer had to make; read this file before designing
any UI, and add a rule here in the same session whenever a new correction arrives.

## Spacing and insets

- Text never sits closer than 4 px, to the nearest pixel, to an outline it is drawn inside.
- An icon's glyph sits at least 2 px inside its button's outline.
- A child inside a framed box keeps the same inset on every side.
- Repeated siblings in a container (cards, chips, rows) use one gap, equal to their inset from the container's edge.
- Two outlined elements never touch unless they are meant to read as one element.
- When the window shrinks, empty space is given up first; controls never overlap to save space.

## Alignment

- Labels stacked in a column share one left edge for their text, whatever box each sits in.
- A label and its control share one vertical centre, and a colon's midpoint sits on the control's centre.
- A control starts a fixed gap after its label's text; the label is as wide as its text and the control takes the rest.
- The split between a label column and a control column lines up across units stacked above each other.
- A plot whose axes start at zero starts at its frame's corner.
- A grid split into two groups shows a gap between them and a header over each.
- A header over a group of labels is taller and set in larger text than the labels it groups.
- A divider in one section lines up with the matching gap of the section below it.

## Sizing and consistency

- Controls sharing a row share one height, and controls of one kind in one group share one size.
- Buttons placed side by side have the same size, shape and styling unless the difference carries meaning.
- A fixed-size element is never placed in a slot smaller than itself.
- Buttons in one header strip fill the same square with the same outline; only a glyph's size may differ.
- Every control in the main header shares one height, outline width and gap with the tab buttons.
- A toggle that switches one value sits directly left of that value and shares its outline.
- A graph lines up with the controls stacked under it, edge for edge, with equal gaps above and below it.
- Before choosing sizes, the fixed sizes along a row or column are summed against the space it gets, and a size is changed in the design when they do not fit.
- A grouping, label or accent band exists only when it tells the user something they need.
- Every add button is the modulator rack's painted '+' square, and it opens a plain dropdown.
- A lone menu in a row of controls is no wider than it would be beside a second one.
- Sections stacked in one tab share one width and one left edge.

## Text

- Text is never elided: its box fits the longest text it will hold, or the text wraps to a second line.
- Text is never clipped vertically: a text box is at least its font height plus its padding.
- Labels of one role on one surface share one font and size.
- Labels are Title Case and descriptor labels use `Text_main`, per `conventions.md`.

## Shapes and outlines

- A fill and its outline share one shape, so no background shows outside a rounded outline.
- An outline is drawn wholly inside its element's box.
- Header chrome, bars and the controls inside a card are square; rounding is kept for free-standing cards and chips and for the controls that were asked to keep it.
- Where a header meets its buttons, the two outlines are one line of one width.
- A hover or selected fill stays inside its element's outline.
- A free-standing card casts the slight shadow CardShadow paints, 3 px down and to the right.

## Clipping and overflow

- A handle is drawn at its true position on the line, over the frame if it sits on it, and is never pulled inward to draw whole.
- A curve handle whose segment is too narrow to grab is hidden rather than drawn beside the line.
- A plotted line's stroke stays inside its plot's outline at both ends of its range.
- A fader's thumb stays wholly inside its box at both ends of its travel.
- No child extends past its parent at the minimum, default or maximum window size.
- A menu or popup opens in the direction that has room, and always fully inside the window.
- A menu opened from a header starts right below its button or header, never over it.
- A scrollbar is an overlay and never takes layout width, except under the modulator rack, whose cards leave a reserved strip for it.
- The OSC tab's scrollbar sits beyond its fixed routing strip, at the tab's right edge.
- A horizontal row too short to spare a strip, such as the assignment bar, scrolls from the wheel with no bar.

## Interaction

- A scrolling area scrolls from the wheel anywhere over it, and the innermost area whose content overflows takes the wheel, even at the end of its travel.
- A readout changes the moment a setting it depends on changes.
- Hover never replaces a state indication, per `conventions.md`.
- Pressing the control that opened a menu or popup while it is open closes it, and never reopens it.

## How a design is produced

- A UI plan carries a Layout spec: every element's box, margin, padding, font and text size at the default window size, plus the budget at the minimum size.
- Before a UI plan is called ready, every element in its Layout spec is checked against every rule above, and the spec is fixed rather than the code later.
- After a UI plan's one screenshot run, the screenshots are opened and checked against this file before the work is reported.
- A UI plan's last chapter runs `LayoutLintTests`, which must pass.

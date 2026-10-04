# NavigationRegionComponent

A mouse-transparent level over components that share no parent of their own, built 2026-10-04.

## Design

- The developer chose a root of four regions — plugin header, tab content, modulation dock, keyboard strip — and the first two have no common parent that could be the level, so this component stands in for one.
- Its members are asked for afresh on every query, so a member hidden later simply drops out.

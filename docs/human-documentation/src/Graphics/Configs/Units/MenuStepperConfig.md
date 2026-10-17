# MenuStepperConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Units/MenuStepperComponent.md`](docs/human-documentation/src/Graphics/Units/MenuStepperComponent.md) — the component this styles.

## Role
Style data for `MenuStepperComponent`: the ButtonIcon key both arrows share, the dropdown's key, an optional fixed size per axis and an optional margin.

## Design reasoning

The stepper is a reusable unit with a config, because its arrows' look is worth live editing.

## Reference

- `MenuStepperConfig(buttonIconKey, menuDropdownKey, fixedWidth, fixedHeight, marginKey)` — the last three default to `std::nullopt`.
- `describeFields()` — the five fields, in declaration order.

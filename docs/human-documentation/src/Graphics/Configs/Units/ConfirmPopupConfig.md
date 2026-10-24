# ConfirmPopupConfig

Source: [`src/Graphics/Configs/Units/ConfirmPopupConfig.h`](src/Graphics/Configs/Units/ConfirmPopupConfig.h)

## Purpose

Style data for [`ConfirmPopupComponent`](docs/human-documentation/src/Graphics/Units/ConfirmPopupComponent.md): backdrop colour and opacity, box and button sizes, and the message label and button keys.

## Design reasoning

- The backdrop is black at a config opacity rather than a palette fill, so it dims whatever skin is beneath it.
- Button sizes live here rather than on the button's config, because `ButtonTextComponent` does not forward a fixed size.

## History & evolution

- 2026-10-24: created with `ConfirmPopupComponent`.

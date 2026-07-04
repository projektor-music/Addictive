/*
  ==============================================================================

    StateColorConfig.h
    Created: 3 Jul 2026 7:51:32pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    A named group of up to 3 colors describing one visual role (e.g. "a button's
    background") across interaction states: base, hover, and selected/clicked.

    base is mandatory. hover/select are optional — when omitted, getHover()/getSelect()
    fall back internally (select falls to hover falls to base), so every call site always
    gets back a real, paintable ColorManager::Type without needing to check presence itself.
    This is a visual-only fallback: omitting a state color never changes whether a
    component tracks that interaction state, only what it paints when in it.

    Unlike other configs, StateColorConfig has no `resizable` field — it isn't a rendered
    element with its own bounds, just a color lookup.

    @param base   Color for the resting/default state. Always present.
    @param hover  Color while hovered. std::nullopt falls back to base.
    @param select Color while selected/clicked. std::nullopt falls back to hover, then base.
*/
class StateColorConfig
{
public:
    /**
        @param base   Color for the resting/default state. Always present.
        @param hover  Color while hovered. std::nullopt falls back to base.
        @param select Color while selected/clicked. std::nullopt falls back to hover, then base.
    */
    StateColorConfig(const ColorManager::Type base, const std::optional<ColorManager::Type> hover,
                      const std::optional<ColorManager::Type> select)
        : base(base), hover(hover), select(select)
    {
    }

    [[nodiscard]] ColorManager::Type getBase()   const { return base; }
    [[nodiscard]] ColorManager::Type getHover()  const { return hover.value_or(base); }
    [[nodiscard]] ColorManager::Type getSelect() const { return select.value_or(getHover()); }

private:
    ColorManager::Type base;
    std::optional<ColorManager::Type> hover;
    std::optional<ColorManager::Type> select;
};


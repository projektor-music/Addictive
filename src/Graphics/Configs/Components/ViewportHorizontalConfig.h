/*
  ==============================================================================

    ViewportHorizontalConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

//==============================================================================

/**
    Style/behaviour data for a ViewportHorizontalComponent.

    The viewport has no colour styling of its own; this config currently carries only the
    shared resizes flag, ready for the fixed-vs-flexible layout pass.

    @param resizes Whether the viewport rescales with its parent (true) or keeps a fixed shape (false).
*/
class ViewportHorizontalConfig
{
public:
    /**
        @param resizes Whether the viewport rescales with its parent (true) or keeps a fixed shape (false).
    */
    explicit ViewportHorizontalConfig(bool resizes)
        : resizable(resizes)
    {
    }

    [[nodiscard]] bool isResizable() const { return resizable; }

private:
    bool resizable;
};

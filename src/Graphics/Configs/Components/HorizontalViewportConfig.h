/*
  ==============================================================================

    HorizontalViewportConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

//==============================================================================

/**
    Style/behaviour data for a HorizontalViewport.

    The viewport has no colour styling of its own; this config currently carries only the
    shared resizes flag, ready for the fixed-vs-flexible layout pass.

    @param resizes Whether the viewport rescales with its parent (true) or keeps a fixed shape (false).
*/
class HorizontalViewportConfig
{
public:
    /**
        @param resizes Whether the viewport rescales with its parent (true) or keeps a fixed shape (false).
    */
    explicit HorizontalViewportConfig(bool resizes);
    ~HorizontalViewportConfig();

    [[nodiscard]] bool isResizable() const { return resizable; }

private:
    bool resizable;
};

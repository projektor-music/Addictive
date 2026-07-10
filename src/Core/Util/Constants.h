/*
  ==============================================================================

    Constants.h
    Created: 3 May 2026 6:14:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <array>

//==============================================================================
/*
*/

namespace Constants
{
    constexpr int width = 1300;
    constexpr int height = 700;

    constexpr int minWidth = width / 2;
    constexpr int minHeight = height / 2;
    constexpr int maxWidth = width * 2;
    constexpr int maxHeight = height * 2;

    constexpr float draggableTextLabelSensitivity = 0.0005f;

    constexpr int harmonicAmount = 512;

    // Downscale-only ladder for BaseComponent's starved-fixed-axis scale steps (resizes plan
    // §4.3): when a component's fixed axis doesn't fit its allotted space, it steps down to the
    // largest step here that fits, rendered via a uniform AffineTransform::scale(). This list is
    // NOT the place for a future user-facing global-zoom feature -- that would need its own
    // separate list (with values above 1.0, e.g. 1.5f/2.0f) that this ladder's steps would apply
    // on top of as a *base* scale, since auto-upscaling under an allotted-space rule is circular
    // (flex siblings would shrink to feed fixed ones). See docs/plans/2026-07-06_resizes-implementation.md
    // §4.3's decisions record.
    constexpr std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
}
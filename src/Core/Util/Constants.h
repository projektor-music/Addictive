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
/**
    Compile-time values shared across the whole plugin, in one place so that no two files can
    disagree about them.

    Everything here is constexpr and header-only, so there is no initialization order to
    reason about and no owner: these are facts, not state. Anything that a user, a preset, or
    a host can change is by definition not a constant and belongs in the parameter or
    settings systems instead.

    Units are pixels for the width/height family and dimensionless ratios for the scale
    ladder.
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

    /**
        Downscale-only ladder for the single, editor-wide component scale. GlobalScaleManager
        takes min(editorWidth / width, editorHeight / height) and snaps it DOWN to the largest
        rung here that is <= that ratio (falling back to the floor rung if even that doesn't
        fit); BaseComponent::layoutRow() then renders every fixed-axis child at that one step
        via a uniform AffineTransform::scale().

        Must stay sorted ascending -- the snap-down search walks it in reverse and takes the
        first rung that fits, and treats the first element as the floor.

        Deliberately capped at 1.0, and NOT the place for a future user-facing global-zoom
        feature. That would need its own separate list with values above 1.0 (e.g. 1.5f/2.0f),
        which this ladder's steps would apply on top of as a *base* scale. The two can't share
        one list because they are materially different mechanisms: this one is automatic and
        driven by available space, whereas auto-upscaling from available space is circular --
        growing a fixed component starves its flexible siblings, which changes the very
        measurement the decision came from.
    */
    constexpr std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
}
/*
  ==============================================================================

    ScopedEditorScale.h
    Created: 7 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================
/**
    Drives the editor-wide downscale step for the lifetime of one test case, and puts it back.

    GlobalScaleManager is a singleton with no scoping of its own, so a case that drives it and
    returns leaves every later suite in the whole binary running at that step -- silently, and with
    the failures landing somewhere else entirely. The restore is the point of the type; the
    convenience of naming a step rather than an editor width is secondary.

    **A step is named, not a window size.** The manager takes editor pixels and snaps the resulting
    ratio DOWN to a rung of Constants::componentScaleSteps, so a test asking for a step by hand has
    to reverse that -- which is arithmetic about the ladder rather than about the thing under test.
    Here the requested step is multiplied back into a width, and the snap-down then lands on that
    exact rung.

    Only rungs of the ladder are reachable. Asking for a step that is not one gets the next rung
    below it, exactly as a real editor at that size would -- so a case is never asserting against a
    scale the plugin cannot actually be in.

    Message-thread only, like the manager itself. Non-copyable: two live instances would restore in
    an order neither of them controls.
*/
class ScopedEditorScale
{
public:
    /**
        Drives the step to `step`, or to the next ladder rung below it.

        @param step The editor-wide scale to run this scope at. Values above 1.0 clamp to 1.0, which
                    is the ladder's ceiling -- this mechanism only ever shrinks.
    */
    explicit ScopedEditorScale(const float step)
    {
        // The height is driven alongside the width because the manager takes the SMALLER of the two
        // ratios: leaving the height at its reference would cap every step at 1.0 only for widths
        // above the reference, but a caller asking for 0.5 with a reference height would still get
        // 0.5 -- and a caller asking for 1.0 with a shrunken width would not. Driving both makes the
        // requested step the binding one in every case.
        const float clamped = juce::jlimit(Constants::componentScaleSteps.front(), 1.0f, step);

        GlobalScaleManager::getInstance().updateFromEditorSize(
            (int) std::lround((double) clamped * (double) Constants::width),
            (int) std::lround((double) clamped * (double) Constants::height));
    }

    ~ScopedEditorScale()
    {
        GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
    }

    /** The step actually in force, which is the requested one snapped down to a ladder rung. */
    [[nodiscard]] static float current() { return GlobalScaleManager::getInstance().getScale(); }

    ScopedEditorScale(const ScopedEditorScale&) = delete;
    ScopedEditorScale& operator=(const ScopedEditorScale&) = delete;
};

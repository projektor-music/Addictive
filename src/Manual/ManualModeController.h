/*
  ==============================================================================

    ManualModeController.h
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>

#include "Manual/ManualLevel.h"
#include "Manual/ManualLibrary.h"
#include "Manual/ManualModeOverlayComponent.h"
#include "Manual/ManualTooltipComponent.h"

//==============================================================================

/**
    Owns manual mode: whether it is armed, the level it shows, the overlay and the open tooltip.

    Message thread only.
*/
class ManualModeController  : private juce::ChangeListener
{
public:
    /** Adds the hidden overlay to `editor`; `library` must outlive this; `openInViewer` opens the full manual at an anchor. */
    ManualModeController(juce::Component& editor, ManualLibrary& library,
                         std::function<void(const juce::String& anchor)> openInViewer);

    /** Stops listening to the library and removes the overlay from the editor. */
    ~ManualModeController() override;

    /** Arms or disarms; disarming closes the tooltip; fires onArmedChanged only on a change. */
    void setArmed(bool shouldBeArmed);

    /** Whether manual mode is armed. */
    [[nodiscard]] bool isArmed() const noexcept { return armed; }

    /** Arms when disarmed and disarms when armed. */
    void toggle() { setArmed(! armed); }

    /** Fired with the new state after every arm or disarm. */
    std::function<void(bool armed)> onArmedChanged;

    /** Changes the level the overlay outlines and the tooltip renders, refreshing both. */
    void setLevel(ManualLevel newLevel);

    /** The level the overlay outlines and the tooltip renders. */
    [[nodiscard]] ManualLevel getLevel() const noexcept { return level; }

    /** The library the overlay and the tooltip read. */
    [[nodiscard]] const ManualLibrary& getLibrary() const noexcept { return library; }

    /** The first anchor at or above `component`, up to the editor, documented at the current level; empty when none. */
    [[nodiscard]] juce::String resolveAnchor(juce::Component& component) const;

    /** Shows the tooltip for `component`'s resolved anchor beside it; closes any tooltip and returns false when nothing resolves. */
    bool showEntryFor(juce::Component& component);

    /** The keyboard route: false for plain Return or Space on chrome, else shows the entry, or opens it in the viewer when its tooltip already shows. */
    bool activateFromKeyboard(juce::Component& component, bool alternative);

    /** Closes the tooltip; returns whether one was open. */
    bool closeTooltip();

    /** Closes the tooltip when `component` resolves to the entry it shows, and otherwise shows `component`'s entry as showEntryFor() does. */
    void toggleEntryFor(juce::Component& component);

    /** Whether a tooltip is open. */
    [[nodiscard]] bool isTooltipShowing() const noexcept { return tooltip != nullptr; }

    /** The overlay this controller added to the editor. */
    [[nodiscard]] ManualModeOverlayComponent& getOverlay() noexcept { return *overlay; }

private:
    /** Re-shows the open tooltip's anchor after a reload, or closes it when the anchor is gone. */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    juce::Component& editor;
    ManualLibrary& library;
    std::function<void(const juce::String&)> openInViewer;

    ManualLevel level;
    bool armed = false;

    std::unique_ptr<ManualModeOverlayComponent> overlay;
    std::unique_ptr<ManualTooltipComponent> tooltip;
    juce::String tooltipAnchor;
    juce::Component::SafePointer<juce::Component> tooltipTarget;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualModeController)
};

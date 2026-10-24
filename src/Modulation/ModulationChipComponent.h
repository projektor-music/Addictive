/*
  ==============================================================================

    ModulationChipComponent.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include "Modulation/ModulationChipConfig.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One modulator's grab handle on the assignment bar: its name, filled with its own type accent.

    **A title-only card, deliberately.** The full modulator card lives in the rack; this is the thing
    you press to arm, and anything more on it would be a second place to edit the same modulator. It
    is the compact face of the two-tier strip, applied before the strip exists.

    **Clicking toggles.** A chip click calls ModulationUiState::arm(), which disarms when the
    modulator is already armed -- so one control is both the way in and the way out, and a user who
    armed the wrong modulator presses the same thing again rather than hunting for an exit.

    **Right-clicking opens a removal menu** -- Remove All, then one entry per assignment this
    modulator drives -- and never arms.

    **Dragging it onto a Mod Matrix strip** adds its modulator there; a drag never arms.

    It deliberately does NOT scroll or focus the wide rack. Nothing scrolls yet, and whether a chip
    click should move the rack is a user setting whose default is not being invented here.

    Threading: message thread only.

    Ownership & lifetime: holds the state by reference, registers a listener on it, and deregisters
    in its destructor. The state must outlive it.
*/
class ModulationChipComponent  : public BaseInteractiveComponent,
                                 private ModulationUiState::Listener
{
public:
    /**
        Resolves `key`'s config and binds this chip to one modulator.

        @param key    which chip style to draw with.
        @param state  the editor's modulation state, which this chip both reads and arms through.
                      Must outlive this component.
        @param source which modulator this chip stands for. One not listed draws an empty chip.
    */
    ModulationChipComponent(ConfigKeys::ModulationChipType key, ModulationUiState& state,
                            ModulationSourceId source);

    /** Deregisters this chip's listener, which the state holds as a bare pointer. */
    ~ModulationChipComponent() override;

    /** Which modulator this chip stands for. */
    [[nodiscard]] ModulationSourceId getSource() const noexcept { return source; }

    void paint(juce::Graphics& g) override;

    /** Forwards the config's margin key, so the chip paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

    /** This chip's fixed size per axis, forwarded straight from its config. */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** Arms or disarms this modulator, as a click does. */
    bool activate() override { performClick(); return true; }

    /** Opens the assignment menu, as a right click does. */
    bool activateAlternative() override { showAssignmentMenu(); return true; }

    /** A toggle button, on while this chip's modulator is armed. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

protected:
    /** Remembers whether this press is a right-click, and opens the removal menu when it is. */
    void pressBegan(const juce::MouseEvent& e) override;

    /** Arms this chip's modulator, which disarms it when it was already armed; a right-click does nothing. */
    void clicked() override;

    /** Starts dragging this modulator once the pointer has moved past the threshold, unless the press was a right-click. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /**
        Select while pressed or armed, and rest otherwise -- the latched button's shape, for the same
        reason.

        Armed is a state the chip IS rather than a transient press, and the base's hover branch is
        deliberately left out: paint() applies hover as an opacity boost over whichever fill the
        armed state resolved, so pointing at an armed chip cannot hide that it is armed.
    */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

private:
    /** Repaints, since arming this chip or any other changes what this one draws. */
    void modulationFocusChanged() override;

    /** Fills and opens the removal menu under the chip; does nothing when this modulator drives no target. */
    void showAssignmentMenu();

    /** Removes the assignment onto the target whose number is `id`, or every one of this modulator's for "remove-all". */
    void removeChosen(const juce::String& id);

    // Held by reference so a later style edit is tracked rather than snapshotted, the same way every
    // other configured component holds its config.
    const ModulationChipConfig& config;

    ModulationUiState& state;

    ModulationSourceId source;

    // The label, resolved once at construction: a modulator's name is a fact about its TYPE and
    // cannot change while this chip exists.
    juce::String name;

    std::unique_ptr<MenuListComponent> assignmentMenu;

    // Whether the press in progress is a right-click, so its release does not also arm.
    bool popupPress = false;

    // Whether this press became a drag, so its release does not also arm.
    bool dragStarted = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationChipComponent)
};

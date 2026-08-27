/*
  ==============================================================================

    OutputSectionComponent.h
    Created: 27 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "OutputSectionConfig.h"

//==============================================================================
/**
    The per-oscillator output module: the generator's level control, plus its mute and invert
    toggles.

    Everything an oscillator's signal passes through on its way out, and nothing else. It owns no
    routing control and no routing readout, deliberately: routing stays editable only in the Mixer
    tab, and a second editor of one piece of state is exactly what the plugin's design avoids. Pan
    is absent for a different reason -- the oscillator front-end is mono and the stereo architecture
    is still open, so there is nothing yet for a pan control to mean.

    It is the fourth member of the generator row and keeps the shape the placeholder it replaced
    presented: a FIXED WIDTH and a FLEXING HEIGHT. Both come from the PanelConfig its own config
    names, which PanelComponent already forwards -- so this class deliberately does NOT override
    getFixedWidth()/getFixedHeight(). That mix of fixed and flexible members is what exercises
    layoutRow()'s hard cases, and it has already caught layout bugs a uniform row could not.

    Layout: the descriptor label, the knob and the level readout are one group, centred vertically,
    with the two toggles sharing one row pinned to the bottom edge. Every row height is authored in
    pixels, so the module's slack is a known gap between the group and the toggles rather than
    something the knob silently absorbs.

    `registry` and `domainState` are both held by reference and must outlive this component.
*/
class OutputSectionComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, and builds all four
        children.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        OutputSectionConfig::getPanelKey() rather than being a second constructor argument, the same
        way OvertoneComponent does it.

        Throws if `key` was never registered. Asserts if the output level parameter is missing,
        which is a build-time mistake rather than a runtime condition.
    */
    OutputSectionComponent(ConfigKeys::OutputSectionType key,
                           ParameterRegistry& registry,
                           DomainStateRegistry& domainState);

    ~OutputSectionComponent() override;

    void resized() override;

private:
    const OutputSectionConfig& config;

    /**
        Held so the reference outlives the children built from it, and so the toggles have somewhere
        to write once they are bound.

        Nothing reads `domainState` yet: the two toggles are built and laid out here but are not
        wired to anything, which is the deliberate split between building the module and giving it
        state to drive.
    */
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;

    std::unique_ptr<TextLabelStaticComponent>   levelLabel;
    std::unique_ptr<KnobComponent>              levelKnob;
    std::unique_ptr<TextLabelDraggableComponent> levelValue;

    // One key styles both; only the label text differs, which is per-instance content.
    std::unique_ptr<ButtonTextComponent> muteToggle;
    std::unique_ptr<ButtonTextComponent> invertToggle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OutputSectionComponent)
};

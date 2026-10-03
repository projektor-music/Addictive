/*
  ==============================================================================

    VoiceSectionComponent.h
    Created: 3 Oct 2026 3:02:37pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Keyboard/VoiceCountEditableParameter.h"
#include "Keyboard/VoiceSectionConfig.h"

//==============================================================================

/**
    The keyboard strip's voice section, in three rows: Voices and Legato; Glide and Scaled; then the
    computer-keyboard toggle and Always / Overlap.

    Legato is disabled above one voice, because it only means something in mono. The Always / Overlap
    button flips its own label rather than latching, since one of the two is always chosen.
*/
class VoiceSectionComponent  : public BaseComponent
{
public:
    /** All three references must outlive this. */
    VoiceSectionComponent(ConfigKeys::VoiceSectionType key, ParameterRegistry& registry,
                          DomainStateRegistry& domainStateReference, DomainStateWatcher& watcherReference);

    /** Drops this component's watches. */
    ~VoiceSectionComponent() override;

    /** Three rows of fixed cells, left-aligned, from the config's widths. */
    void resized() override;

    /** Fired with the new state when the user flips the computer-keyboard toggle. */
    std::function<void(bool)> onKeyboardToggled;

    /** Shows whether computer-keyboard notes are on, without firing onKeyboardToggled. */
    void setKeyboardEnabled(bool enabled);

private:
    /** Pushes the three toggles and Legato's enabled state back to the entries; writes nothing. */
    void refreshFromState();

    const VoiceSectionConfig& config;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle voiceCountHandle;
    DomainStateRegistry::Handle legatoHandle;
    DomainStateRegistry::Handle overlapHandle;
    DomainStateRegistry::Handle scaledHandle;

    std::unique_ptr<VoiceCountEditableParameter> voicesEditable;
    std::unique_ptr<ApvtsEditableParameter> glideEditable;

    std::unique_ptr<TextLabelStaticComponent> voicesCaption;
    std::unique_ptr<TextLabelStaticComponent> glideCaption;
    std::unique_ptr<TextLabelStaticComponent> keyboardCaption;
    std::unique_ptr<TextLabelDraggableComponent> voicesField;
    std::unique_ptr<TextLabelDraggableComponent> glideField;
    std::unique_ptr<ButtonTextComponent> legatoButton;
    std::unique_ptr<ButtonTextComponent> scaledButton;
    std::unique_ptr<ButtonTextComponent> overlapButton;
    std::unique_ptr<ButtonIconComponent> keyboardButton;
};

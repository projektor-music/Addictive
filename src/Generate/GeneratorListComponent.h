/*
  ==============================================================================

    GeneratorListComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "Generate/GeneratorAddSlotComponent.h"
#include "Generate/GeneratorListConfig.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Graphics/Components/BaseComponent.h"

class AddictiveAudioProcessor;

//==============================================================================
/** Every held generator stacked, then the '+' slot when another fits. Message thread. */
class GeneratorListComponent final : public BaseComponent
{
public:
    /** Builds a generator per slot, shows the held ones; every reference must outlive this. */
    GeneratorListComponent(ConfigKeys::GeneratorListType key, AddictiveAudioProcessor& processor,
                           DomainStateWatcher& watcher, FloatingLayerComponent* floatingLayer, ModulationUiState* modulation);

    /** Removes the roster watch. */
    ~GeneratorListComponent() override;

    /** The height the held generators and the '+' slot need. */
    [[nodiscard]] int getRequiredHeight() const;

    /** The component of `generator`, or nullptr when not held. */
    [[nodiscard]] OvertoneComponent* generatorFor(int generator) const;

    /** The cards' right edge in this list's coordinates, the shadow's depth inside its own. */
    [[nodiscard]] int getCardRight() const noexcept;

    /** The component of `generator`, held or not. */
    [[nodiscard]] OvertoneComponent& generatorAt(int generator) const;

    /** Called when the required height changes. */
    std::function<void()> onContentChanged;

    /** Fired by a generator's close button and its Remove Generator item; runs the dimmed confirm for `generator`'s removal. */
    std::function<void(int generator)> onRemoveRequested;

    /** Whether the clipboard holds a generator, which offers Paste in the '+' slot's menu. */
    std::function<bool()> canPasteGenerator;

    /** Fired after Paste in the '+' slot's menu added `generator`, so the owner pastes the clipboard into it. */
    std::function<void(int generator, bool withModulation)> onPasteIntoNewGenerator;

    void resized() override;

    /** Paints the generator cards' shadows. */
    void paint(juce::Graphics& g) override;

private:
    /** Watcher callback on the roster: shows and hides generators. */
    void syncWithRoster();

    /** One generator's authored height. */
    [[nodiscard]] static int generatorHeight();

    const GeneratorListConfig& config;
    GeneratorRoster& roster;
    DomainStateWatcher& watcher;

    std::array<std::unique_ptr<OvertoneComponent>, Constants::generatorSlotCount> generators;
    std::unique_ptr<GeneratorAddSlotComponent> addSlot;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GeneratorListComponent)
};

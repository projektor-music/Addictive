/*
  ==============================================================================

    ModulationUiState.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationUiState.h"

#include <set>

#include "Graphics/Configs/ConfigFactory.h"
#include "Modulation/ModulatorRoster.h"

//==============================================================================

namespace
{
    /** What every chip drag's description starts with, so a drop target can tell a chip from any other drag. */
    const juce::String dragPrefix = "modulator:";
}

//==============================================================================

ModulationUiState::Listener::~Listener() = default;

//==============================================================================

ModulationUiState::ModulationUiState(ModulationRouter& routerToUse, DomainStateWatcher& watcherToUse)
    : router(routerToUse), watcher(watcherToUse)
{
}

const std::vector<ModulationUiState::SourceDescription>& ModulationUiState::getSources()
{
    // A function-local static rather than a namespace-scope object, so it cannot be read before it
    // is constructed -- the same arrangement the shipping insert library uses. The anchor envelope
    // comes first because it is the one modulator that is always there.
    static const std::vector<SourceDescription> sources = []
    {
        std::vector<SourceDescription> table { { ModulationSourceId::AmpEnv, "Amp Env", ConfigKeys::ModulatorAccent_AmpEnv } };

        for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
        {
            const auto source = ModulationTargets::lfoSource(instance);
            table.push_back({ source, ModulatorRoster::nameOf(source), ConfigKeys::ModulatorAccent_Lfo });
        }

        for (int instance = 0; instance < Constants::modWheelInstanceCap; ++instance)
        {
            const auto source = ModulationTargets::modWheelSource(instance);
            table.push_back({ source, ModulatorRoster::nameOf(source), ConfigKeys::ModulatorAccent_ModWheel });
        }

        for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
        {
            const auto source = ModulationTargets::envelopeSource(instance);
            table.push_back({ source, ModulatorRoster::nameOf(source), ConfigKeys::ModulatorAccent_AmpEnv });
        }

        return table;
    }();

    return sources;
}

void ModulationUiState::setRoster(const ModulatorRoster* roster) noexcept
{
    modulatorRoster = roster;
}

std::vector<ModulationUiState::SourceDescription> ModulationUiState::getPresentSources() const
{
    if (modulatorRoster == nullptr)
        return getSources();

    std::vector<SourceDescription> present { *findSource(ModulationSourceId::AmpEnv) };

    for (const auto source : modulatorRoster->getOrder())
        if (const auto* description = findSource(source))
            present.push_back(*description);

    return present;
}

void ModulationUiState::sourceRemoved(const ModulationSourceId source)
{
    if (armed != source && focused != source)
        return;

    if (armed == source)
        armed = ModulationSourceId::None;

    if (focused == source)
        focused = ModulationSourceId::AmpEnv;

    notify();
}

const ModulationUiState::SourceDescription* ModulationUiState::findSource(const ModulationSourceId source)
{
    for (const auto& description : getSources())
        if (description.id == source)
            return &description;

    return nullptr;
}

juce::var ModulationUiState::dragDescriptionFor(const ModulationSourceId source)
{
    return dragPrefix + juce::String((int) source);
}

ModulationSourceId ModulationUiState::sourceFromDragDescription(const juce::var& description)
{
    const auto text = description.toString();

    if (! text.startsWith(dragPrefix))
        return ModulationSourceId::None;

    const auto source = (ModulationSourceId) text.substring(dragPrefix.length()).getIntValue();

    return findSource(source) != nullptr ? source : ModulationSourceId::None;
}

//==============================================================================

void ModulationUiState::arm(const ModulationSourceId source)
{
    // Toggling rather than re-arming, which is what makes one chip both the arm and the disarm: a
    // user who armed the wrong modulator presses the same thing again rather than hunting for an
    // exit.
    if (source == armed || source == ModulationSourceId::None)
    {
        disarm();

        return;
    }

    armed = source;
    focused = source;

    notify();
}

void ModulationUiState::disarm()
{
    if (armed == ModulationSourceId::None)
        return;

    // Focus is deliberately left where it is. Leaving armed mode is not a statement about which
    // modulator the user is looking at, and clearing focus would blank every on-control display the
    // moment they finished assigning.
    armed = ModulationSourceId::None;

    notify();
}

void ModulationUiState::setFocused(const ModulationSourceId source)
{
    if (source == ModulationSourceId::None || source == focused)
        return;

    focused = source;

    notify();
}

//==============================================================================

juce::Colour ModulationUiState::getAccent(const ModulationSourceId source) const
{
    const auto* description = findSource(source);

    if (description == nullptr)
        return juce::Colours::transparentBlack;

    // std::nullopt, not a state: an accent is what the type IS, and a hover or press colour on it
    // would make the same modulator read as two different ones depending on where the pointer is.
    return ConfigFactory::getInstance().getStateColorConfig(description->accentKey).getColor(std::nullopt);
}

std::optional<ModulationRouter::AssignmentInfo>
ModulationUiState::focusedAssignmentFor(const ModTarget target) const
{
    if (focused == ModulationSourceId::None || target == ModTarget::None)
        return std::nullopt;

    const int index = router.findAssignment(focused, target);

    if (index < 0)
        return std::nullopt;

    return router.getAssignment(index);
}

void ModulationUiState::registerControl(const Modulatable* control, const ModTarget target)
{
    controls[control] = target;
}

void ModulationUiState::unregisterControl(const Modulatable* control)
{
    controls.erase(control);
}

std::vector<ModTarget> ModulationUiState::getControlledTargets() const
{
    std::set<int> numbers;

    for (const auto& [control, target] : controls)
        if (target != ModTarget::None && ! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
            numbers.insert((int) target);

    std::vector<ModTarget> targets;

    for (const int number : numbers)
        targets.push_back((ModTarget) number);

    return targets;
}

juce::String ModulationUiState::targetLabel(const ModTarget target) const
{
    if (! ModulationTargets::isDepthTarget(target))
        return router.targetName(target);

    const auto* description = findSource(ModulationTargets::depthSourceOf(target));
    const auto base = router.targetName(ModulationTargets::depthBaseTargetOf(target));

    const int occurrence = ModulationTargets::depthOccurrenceOf(target);

    return base + " Depth (" + (description != nullptr ? description->name : juce::String())
         + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : juce::String()) + ")";
}

//==============================================================================

void ModulationUiState::addListener(Listener* listener)
{
    if (listener != nullptr)
        listeners.add(listener);
}

void ModulationUiState::removeListener(Listener* listener)
{
    listeners.remove(listener);
}

void ModulationUiState::notify()
{
    listeners.call([](Listener& listener) { listener.modulationFocusChanged(); });
}

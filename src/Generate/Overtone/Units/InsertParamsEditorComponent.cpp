/*
  ==============================================================================

    InsertParamsEditorComponent.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "InsertParamsEditorComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Generate/Overtone/Inserts/InsertParameterEditable.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int graphHz = 30;
    constexpr int watchDivisor = 4;

    constexpr int contentWidth = 520, contentHeight = 278;
    constexpr int margin = 8;
    constexpr int menuWidth = 120, menuHeight = 24;
    constexpr int graphHeight = 118;
    constexpr int cellWidth = 72, cellHeight = EffectKnobCellComponent::cellHeight;
}

InsertParamsEditorComponent::InsertParamsEditorComponent(const InsertDescription& descriptionToShow, HarmonicChainState& chainToUse,
                                                         ParameterRegistry& registry, DomainStateRegistry& domainStateToUse,
                                                         DomainStateWatcher& watcherToUse, ModulationUiState* modulationToUse,
                                                         const int blockToEdit, const int generatorToEdit)
    : description(descriptionToShow), chain(chainToUse), domainState(domainStateToUse), watcher(watcherToUse),
      modulation(modulationToUse), block(blockToEdit), generator(generatorToEdit)
{
    setNavigationRole(Role::Level);
    setTitle(description.name);

    auto& apvts = registry.getAudioProcessorValueTreeState();

    for (int index = 0; index < (int) description.parameters.size(); ++index)
    {
        auto* parameter = apvts.getParameter(ParameterConfigs::insertParamID(generator, block, index));

        if (parameter == nullptr)
            continue;

        const auto& spec = description.parameters[(size_t) index];

        addCell(std::make_unique<InsertParameterEditable>(*parameter, spec), spec.name,
                ModulationTargets::generatorTarget(generator, ModulationTargets::insertParamTarget(block, index)));
    }

    if (description.showsPhaseDepth)
        if (auto* parameter = apvts.getParameter(ParameterConfigs::insertDepthPhaseID(generator, block)))
            addCell(std::make_unique<ApvtsEditableParameter>(*parameter), "Amount",
                    ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthPhaseTarget(block)));

    rebuildMenus();

    const auto options = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOptionsID));

    watcher.watch(this, options, watchDivisor, [this]
    {
        rebuildMenus();
        repaint(graphBounds());
    });

    paintedParams = chain.readParams(block);

    setBounds(getPreferredBounds());
    startTimerHz(graphHz);
}

InsertParamsEditorComponent::~InsertParamsEditorComponent()
{
    stopTimer();
    watcher.unwatchAll(this);
}

void InsertParamsEditorComponent::addCell(std::unique_ptr<ApvtsEditableParameter> editable, const juce::String& name, const ModTarget target)
{
    KnobCell cell;

    cell.editable = std::move(editable);
    cell.knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, static_cast<EditableParameter&>(*cell.editable));
    cell.name = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, name);
    cell.value = std::make_unique<TextLabelDraggableComponent>(ConfigKeys::EffectEditorValueField, *cell.editable);

    if (modulation != nullptr)
    {
        cell.knob->wireModulation(*modulation, target);
        cell.value->wireModulation(*modulation, target);
    }

    const auto& anchor = description.manualAnchor.isNotEmpty() ? description.manualAnchor : ManualAnchors::insertSlot;

    ManualAnchor::set(*cell.knob, anchor);
    ManualAnchor::set(*cell.value, anchor);

    addAndMakeVisible(cell.knob.get());
    addAndMakeVisible(cell.name.get());
    addAndMakeVisible(cell.value.get());

    cells.push_back(std::move(cell));
}

bool InsertParamsEditorComponent::hasMenus() const
{
    return description.optionChoices != nullptr;
}

void InsertParamsEditorComponent::rebuildMenus()
{
    if (! hasMenus())
        return;

    const std::array<int, insertOptionCount> stored { chain.getOption(block, 0), chain.getOption(block, 1) };

    if (stored == shownOptions && menus[0] != nullptr)
        return;

    shownOptions = stored;

    for (int lane = 0; lane < insertOptionCount; ++lane)
    {
        std::vector<MenuNode> nodes;

        for (const auto& [value, label] : description.optionChoices(lane, stored[0]))
        {
            MenuNode node;
            node.label = label;
            node.id = juce::String(value);
            nodes.push_back(node);
        }

        auto& menu = menus[(size_t) lane];

        menu.reset();

        if (nodes.empty())
            continue;

        const int shown = description.effectiveOption != nullptr ? description.effectiveOption(lane, stored[0], stored[(size_t) lane])
                                                                 : stored[(size_t) lane];

        menu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper, nodes, juce::String(shown));
        menu->onSelect = [this, lane](const juce::String& id) { chain.setOption(block, lane, id.getIntValue()); };

        addAndMakeVisible(menu.get());
    }

    resized();
}

void InsertParamsEditorComponent::timerCallback()
{
    const auto current = chain.readParams(block);

    if (current.values != paintedParams.values)
    {
        paintedParams = current;
        repaint(graphBounds());
    }
}

juce::Rectangle<int> InsertParamsEditorComponent::getPreferredBounds() const
{
    return { 0, 0, contentWidth, contentHeight };
}

juce::Rectangle<int> InsertParamsEditorComponent::graphBounds() const
{
    const int menuRow = hasMenus() ? menuHeight + margin : 0;

    return getLocalBounds().reduced(margin).withTrimmedTop(menuRow).withHeight(hasMenus() ? graphHeight : graphHeight + menuRow + menuHeight + margin);
}

void InsertParamsEditorComponent::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(ColorManager::Background_1));

    if (description.paintPreview != nullptr)
    {
        juce::Graphics::ScopedSaveState saved(g);

        const auto graph = graphBounds();

        g.reduceClipRegion(graph);
        description.paintPreview(g, graph, domainState, chain.readParams(block), block, generator);
    }
}

void InsertParamsEditorComponent::resized()
{
    auto menuRow = getLocalBounds().reduced(margin).removeFromTop(menuHeight);

    for (auto& menu : menus)
    {
        if (menu == nullptr)
            continue;

        menu->setBounds(menuRow.removeFromLeft(menuWidth));
        menuRow.removeFromLeft(margin);
    }

    const auto graph = graphBounds();
    const int rowWidth = (int) cells.size() * cellWidth;

    int x = graph.getCentreX() - rowWidth / 2;

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);

    for (auto& cell : cells)
    {
        auto area = juce::Rectangle<int>(x, graph.getBottom() + margin, cellWidth, cellHeight);

        cell.value->setBounds(area.removeFromBottom(EffectKnobCellComponent::valueHeight));
        cell.name->setBounds(area.removeFromBottom(EffectKnobCellComponent::nameHeight));
        cell.knob->setBounds(area.withSizeKeepingCentre(knobConfig.getFixedWidth().value_or(40), knobConfig.getFixedHeight().value_or(40)));

        x += cellWidth;
    }
}

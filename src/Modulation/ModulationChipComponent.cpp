/*
  ==============================================================================

    ModulationChipComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationChipComponent.h"
#include "Graphics/Components/BoxPainter.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Pixels a press must travel before it is a drag rather than a click; a feel value.
    constexpr int dragThreshold = 5;
}

//==============================================================================

ModulationChipComponent::ModulationChipComponent(const ConfigKeys::ModulationChipType key,
                                                 ModulationUiState& stateToUse,
                                                 const ModulationSourceId sourceToShow)
    : config(ConfigFactory::getInstance().getModulationChipConfig(key)),
      state(stateToUse),
      source(sourceToShow)
{
    if (const auto* description = ModulationUiState::findSource(source))
        name = description->name;

    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setNavigationRole(Role::Leaf);

    assignmentMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuDropdownKey()));
    assignmentMenu->onDismiss = [this] { assignmentMenu->hide(); };

    state.addListener(this);

    applyFixedSizeFromConfig();
}

ModulationChipComponent::~ModulationChipComponent()
{
    state.removeListener(this);
}

//==============================================================================

void ModulationChipComponent::pressBegan(const juce::MouseEvent& e)
{
    dragStarted = false;
    popupPress = e.mods.isPopupMenu();

    if (popupPress)
        showAssignmentMenu();
}

void ModulationChipComponent::clicked()
{
    if (dragStarted)
    {
        dragStarted = false;
        return;
    }

    if (popupPress)
    {
        popupPress = false;
        return;
    }

    // arm() toggles, so this one call is both the arm and the disarm -- there is deliberately no
    // branch here on whether this chip is already the armed one.
    state.arm(source);
}

void ModulationChipComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (popupPress || dragStarted || e.getDistanceFromDragStart() < dragThreshold)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
    {
        dragStarted = true;
        container->startDragging(ModulationUiState::dragDescriptionFor(source), this);
    }
}

std::optional<StateColorConfig::State> ModulationChipComponent::currentState() const
{
    if (isPressed())
        return StateColorConfig::State::Select;

    if (state.getArmed() == source)
        return StateColorConfig::State::Select;

    return std::nullopt;
}

void ModulationChipComponent::modulationFocusChanged()
{
    repaint();
}

void ModulationChipComponent::showAssignmentMenu()
{
    auto& router = state.getRouter();

    std::vector<MenuNode> nodes;

    for (int index = 0; index < router.getAssignmentCount(); ++index)
    {
        const auto info = router.getAssignment(index);

        if (info.source != source)
            continue;

        // A copy is named only when the modulator has more than one on that target, and its id carries the occurrence.
        const int occurrence = router.occurrenceOf(index);
        const auto copy = router.countAssignments(source, info.target) > 1 ? " #" + juce::String(occurrence + 1)
                                                                          : juce::String();

        nodes.push_back({ "Remove " + state.targetLabel(info.target) + copy,
                          juce::String((int) info.target) + ":" + juce::String(occurrence), {} });
    }

    if (nodes.empty())
        return;

    nodes.insert(nodes.begin(), { "Remove All", "remove-all", {} });

    assignmentMenu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        assignmentMenu->hide();
        removeChosen(id);
    });

    if (assignmentMenu->showFor(*this, getLocalBounds()) && Navigable::isKeyboardActivationInProgress())
        assignmentMenu->beginKeyboardNavigation();
}

void ModulationChipComponent::removeChosen(const juce::String& id)
{
    auto& router = state.getRouter();

    if (id == "remove-all")
    {
        // From the top down, because each removal closes its gap and shifts every index above it.
        for (int index = router.getAssignmentCount() - 1; index >= 0; --index)
            if (router.getAssignment(index).source == source)
                router.removeAssignment(index);

        return;
    }

    // Resolved at the click rather than when the menu opened, since a removal elsewhere shifts indices.
    const int index = router.findAssignment(source, (ModTarget) id.upToFirstOccurrenceOf(":", false, false).getIntValue(),
                                            id.fromFirstOccurrenceOf(":", false, false).getIntValue());

    if (index >= 0)
        router.removeAssignment(index);
}

//==============================================================================

void ModulationChipComponent::paint(juce::Graphics& g)
{
    // The border box rather than getLocalBounds(), and never fillAll(): fillAll floods the margin
    // band too, which is the one call that silently defeats the box model.
    const auto border = getBorderBounds().toFloat();

    const bool armed = state.getArmed() == source;

    // The accent at two strengths rather than two colours, because armed is the same modulator
    // turned up rather than a different one. Hover adds to whichever applies, so pointing at an
    // armed chip brightens it instead of replacing what it was saying.
    const float opacity = juce::jlimit(0.0f, 1.0f,
                                       (armed ? config.getArmedOpacity() : config.getRestOpacity())
                                           + (isHovering() ? config.getHoverBoost() : 0.0f));

    const auto accent = state.getAccent(source);

    // Full strength on the outline whatever the fill is doing, so a chip at rest still reads as a
    // thing with an edge rather than as a wash.
    BoxPainter::paint(g, border, accent.withAlpha(opacity), accent, config.getOutlineWidth(),
                      config.getOutlineRounding());

    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont())
                  .withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText(name, getContentBounds(), juce::Justification::centred, true);
}

std::unique_ptr<juce::AccessibilityHandler> ModulationChipComponent::createAccessibilityHandler()
{
    return std::make_unique<ButtonAccessibilityHandler>(*this, [this] { return state.getArmed() == source; });
}

/*
  ==============================================================================

    MenuStepperComponent.cpp
    Created: 17 Oct 2026 6:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "MenuStepperComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

#include <algorithm>

//==============================================================================

namespace
{
    constexpr juce::juce_wchar iconCaretLeft  = 0xE138;
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;

    /** Every leaf id under `nodes`, depth first. */
    void collectLeaves(const std::vector<MenuNode>& nodes, std::vector<juce::String>& leaves)
    {
        for (const auto& node : nodes)
        {
            if (node.isFolder())
                collectLeaves(node.children, leaves);
            else
                leaves.push_back(node.id);
        }
    }
}

MenuStepperComponent::MenuStepperComponent(const ConfigKeys::MenuStepperType key, std::vector<MenuNode> nodesToShow,
                                           const juce::String& selectedId)
    : config(ConfigFactory::getInstance().getMenuStepperConfig(key)),
      nodes(std::move(nodesToShow))
{
    backButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretLeft));
    backButton->setTitle("Previous");
    backButton->onClick = [this] { step(-1); };
    addAndMakeVisible(backButton.get());

    forwardButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretRight));
    forwardButton->setTitle("Next");
    forwardButton->onClick = [this] { step(1); };
    addAndMakeVisible(forwardButton.get());

    dropdown = std::make_unique<MenuDropdownComponent>(config.getMenuDropdownKey(), nodes, selectedId);
    dropdown->onSelect = [this](const juce::String& id)
    {
        // Through a copy, since the owner's handler may rebuild or destroy this stepper.
        if (const auto handler = onSelect)
            handler(id);
    };
    addAndMakeVisible(dropdown.get());
}

void MenuStepperComponent::setNodes(std::vector<MenuNode> newNodes)
{
    nodes = std::move(newNodes);
    dropdown->setNodes(nodes);
}

void MenuStepperComponent::setSelectedId(const juce::String& id)
{
    dropdown->setSelectedId(id);
}

juce::String MenuStepperComponent::getSelectedId() const
{
    return dropdown->getSelectedId();
}

void MenuStepperComponent::step(const int direction)
{
    const auto id = steppedId(nodes, dropdown->getSelectedId(), direction);

    if (id.isEmpty())
        return;

    dropdown->setSelectedId(id);

    if (const auto handler = onSelect)
        handler(id);
}

juce::String MenuStepperComponent::steppedId(const std::vector<MenuNode>& nodes, const juce::String& currentId, const int direction)
{
    std::vector<juce::String> leaves;
    collectLeaves(nodes, leaves);

    if (leaves.empty())
        return {};

    const auto count = (int) leaves.size();
    const auto found = std::find(leaves.begin(), leaves.end(), currentId);

    if (found == leaves.end())
        return direction >= 0 ? leaves.front() : leaves.back();

    const int index = (int) std::distance(leaves.begin(), found);
    return leaves[(size_t) (((index + direction) % count + count) % count)];
}

void MenuStepperComponent::resized()
{
    // Square arrows of the content height, back on the left and forward on the right, each widened by its
    // own margin so the margin spaces it rather than shrinking it; the dropdown takes the middle.
    auto bounds = getContentBounds();
    const int side = bounds.getHeight();

    backButton->setBounds(bounds.removeFromLeft(side + backButton->getTotalMarginWidth()));
    forwardButton->setBounds(bounds.removeFromRight(side + forwardButton->getTotalMarginWidth()));
    dropdown->setBounds(bounds);
}

/*
  ==============================================================================

    ManualTooltipComponent.cpp
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualTooltipComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ManualTooltipComponent::ManualTooltipComponent(ConfigKeys::ManualType key, const ManualLibrary& library,
                                               std::vector<ManualBlock> blocks)
    : config(ConfigFactory::getInstance().getManualConfig(key))
{
    document = std::make_unique<ManualDocumentComponent>(key, library);
    document->setBlocks(std::move(blocks));
    document->onLinkClicked = [this](const juce::String& anchor)
    {
        if (onLinkClicked)
            onLinkClicked(anchor);
    };

    viewport = std::make_unique<ViewportVerticalComponent>(config.getViewportKey());
    viewport->setViewedComponent(document.get(), false);
    addAndMakeVisible(*viewport);

    openButton = std::make_unique<ButtonTextComponent>(config.getTooltipLinkButtonKey(), "Open in Manual");
    openButton->onClick = [this]
    {
        if (onOpenInManual)
            onOpenInManual();
    };
    addAndMakeVisible(*openButton);
}

int ManualTooltipComponent::getPreferredHeight()
{
    const auto inset = outlineInset();
    const auto documentHeight = document->getHeightForWidth(config.getTooltipWidth() - 2 * inset);
    return juce::jmin(config.getTooltipMaxHeight(), documentHeight + config.getTooltipLinkRowHeight() + 2 * inset);
}

void ManualTooltipComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();

    g.fillAll(factory.getStateColorConfig(config.getBackgroundKey()).getColor(std::nullopt));
    g.setColour(factory.getStateColorConfig(config.getTooltipOutlineKey()).getColor(std::nullopt));
    g.drawRect(getLocalBounds().toFloat(), config.getTooltipOutlineWidth());
}

void ManualTooltipComponent::resized()
{
    auto area = getLocalBounds().reduced(outlineInset());

    openButton->setBounds(area.removeFromBottom(config.getTooltipLinkRowHeight()));
    viewport->setBounds(area);
    viewport->layOutContent(document->getHeightForWidth(viewport->getWidth()));
}

int ManualTooltipComponent::outlineInset() const
{
    return (int) std::ceil(config.getTooltipOutlineWidth());
}

juce::Rectangle<int> ManualTooltipComponent::placeBeside(juce::Rectangle<int> anchorArea, juce::Rectangle<int> size,
                                                         juce::Rectangle<int> container, int gap)
{
    const auto width = size.getWidth();
    const auto height = size.getHeight();

    juce::Rectangle<int> placed;

    if (anchorArea.getRight() + gap + width <= container.getRight())
        placed = { anchorArea.getRight() + gap, anchorArea.getY(), width, height };
    else if (anchorArea.getX() - gap - width >= container.getX())
        placed = { anchorArea.getX() - gap - width, anchorArea.getY(), width, height };
    else if (anchorArea.getBottom() + gap + height <= container.getBottom())
        placed = { anchorArea.getX(), anchorArea.getBottom() + gap, width, height };
    else
        placed = { anchorArea.getX(), anchorArea.getY() - gap - height, width, height };

    return placed.constrainedWithin(container);
}

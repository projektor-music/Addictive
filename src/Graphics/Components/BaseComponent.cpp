/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

//==============================================================================

BaseComponent::~BaseComponent()
{
}

int BaseComponent::getFixedWidth() const
{
    if (!frozenWidth.has_value())
        frozenWidth = getWidth();
    return *frozenWidth;
}

int BaseComponent::getFixedHeight() const
{
    if (!frozenHeight.has_value())
        frozenHeight = getHeight();
    return *frozenHeight;
}

void BaseComponent::applyFixedSizeFromConfig()
{
    if (!isResizable())
        setSize(getFixedWidth(), getFixedHeight());
}

void BaseComponent::layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                              juce::FlexBox::Direction direction)
{
    juce::FlexBox flexBox;
    flexBox.flexDirection = direction;

    for (auto* child : children)
    {
        juce::FlexItem item(*child);

        if (child->isResizable())
        {
            item = item.withFlex(1.0f, 1.0f);
        }
        else
        {
            item = item.withFlex(0.0f, 0.0f)
                       .withWidth((float) child->getFixedWidth())
                       .withHeight((float) child->getFixedHeight())
                       .withAlignSelf(juce::FlexItem::AlignSelf::center);
        }

        flexBox.items.add(item);
    }

    flexBox.performLayout(bounds);
}

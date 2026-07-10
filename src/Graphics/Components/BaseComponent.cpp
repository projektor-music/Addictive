/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

#include "Core/Util/Constants.h"

//==============================================================================

BaseComponent::~BaseComponent()
{
}

std::optional<int> BaseComponent::getFixedWidth() const
{
    return std::nullopt;
}

std::optional<int> BaseComponent::getFixedHeight() const
{
    return std::nullopt;
}

void BaseComponent::applyFixedSizeFromConfig()
{
    setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()));
}

float BaseComponent::selectScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                     juce::Rectangle<int> allotted)
{
    const auto fits = [&](float step)
    {
        if (fixedWidth.has_value() && (float) *fixedWidth * step > (float) allotted.getWidth())
            return false;
        if (fixedHeight.has_value() && (float) *fixedHeight * step > (float) allotted.getHeight())
            return false;
        return true;
    };

    for (auto it = Constants::componentScaleSteps.rbegin(); it != Constants::componentScaleSteps.rend(); ++it)
        if (fits(*it))
            return *it;

    return Constants::componentScaleSteps.front();
}

void BaseComponent::layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                              juce::FlexBox::Direction direction, juce::FlexItem::AlignSelf fixedChildAlignment)
{
    const bool isRow = direction == juce::FlexBox::Direction::row || direction == juce::FlexBox::Direction::rowReverse;

    juce::FlexBox flexBox;
    flexBox.flexDirection = direction;

    for (auto* child : children)
    {
        juce::FlexItem item(*child);

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        if (fixedMain.has_value())
        {
            item = item.withFlex(0.0f, 0.0f);
            item = isRow ? item.withWidth((float) *fixedMain) : item.withHeight((float) *fixedMain);
        }
        else
        {
            item = item.withFlex(1.0f, 1.0f);
        }

        if (fixedCross.has_value())
        {
            item = isRow ? item.withHeight((float) *fixedCross) : item.withWidth((float) *fixedCross);
            item = item.withAlignSelf(fixedChildAlignment);
        }
        // A flex cross axis stretches to fill by FlexBox's own default -- nothing to set.

        flexBox.items.add(item);
    }

    flexBox.performLayout(bounds);
}

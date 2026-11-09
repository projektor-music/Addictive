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

void BaseComponent::applyFixedSizeFromConfig()
{
    setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()));
}

void BaseComponent::setNavigationRole(const Role role)
{
    navigationRole = role;
    setWantsKeyboardFocus(role != Role::Transparent);

    // The handler is built lazily from the role, so one built before this call would report the old one.
    invalidateAccessibilityHandler();
}

std::unique_ptr<juce::AccessibilityHandler> BaseComponent::createAccessibilityHandler()
{
    switch (navigationRole)
    {
        case Role::Level:       return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::group);
        case Role::Transparent: return createIgnoredAccessibilityHandler(*this);
        case Role::Leaf:        break;
    }

    return juce::Component::createAccessibilityHandler();
}

void BaseComponent::layoutRow(const std::vector<LayoutParticipant*>& children, juce::Rectangle<int> bounds,
                              juce::FlexBox::Direction direction, juce::FlexItem::AlignSelf fixedChildAlignment)
{
    const bool isRow = direction == juce::FlexBox::Direction::row || direction == juce::FlexBox::Direction::rowReverse;

    juce::FlexBox flexBox;
    flexBox.flexDirection = direction;

    for (auto* child : children)
    {
        juce::FlexItem item(child->asComponent());

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        if (fixedMain.has_value())
        {
            item = item.withFlex(0.0f, 0.0f);
            const float mainSize = (float) *fixedMain;
            item = isRow ? item.withWidth(mainSize) : item.withHeight(mainSize);
        }
        else
        {
            item = item.withFlex(1.0f, 1.0f);
        }

        if (fixedCross.has_value())
        {
            const float crossSize = (float) *fixedCross;
            item = isRow ? item.withHeight(crossSize) : item.withWidth(crossSize);
            item = item.withAlignSelf(fixedChildAlignment);
        }
        // A flex cross axis stretches to fill by FlexBox's own default -- nothing to set.

        flexBox.items.add(item);
    }

    flexBox.performLayout(bounds);
}

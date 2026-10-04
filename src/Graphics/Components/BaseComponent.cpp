/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

#include "Core/Managers/GlobalScaleManager.h"

#include <cmath>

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

    // Read once, outside the loop, and shared by every fixed-axis child. Deriving a step per child
    // instead -- from its own allotted space -- is what previously let two levels of the tree each
    // apply one, multiplying them together.
    const float globalStep = GlobalScaleManager::getInstance().getScale();

    std::vector<float> steps;
    steps.reserve(children.size());

    for (auto* child : children)
    {
        juce::FlexItem item(child->asComponent());

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        const bool hasFixedAxis = fixedWidth.has_value() || fixedHeight.has_value();
        const float step = (hasFixedAxis && child->followsEditorScale()) ? globalStep : 1.0f;
        steps.push_back(step);

        if (fixedMain.has_value())
        {
            item = item.withFlex(0.0f, 0.0f);
            const float mainSize = (float) *fixedMain * step;
            item = isRow ? item.withWidth(mainSize) : item.withHeight(mainSize);
        }
        else
        {
            item = item.withFlex(1.0f, 1.0f);
        }

        if (fixedCross.has_value())
        {
            const float crossSize = (float) *fixedCross * step;
            item = isRow ? item.withHeight(crossSize) : item.withWidth(crossSize);
            item = item.withAlignSelf(fixedChildAlignment);
        }
        // A flex cross axis stretches to fill by FlexBox's own default -- nothing to set.

        flexBox.items.add(item);
    }

    flexBox.performLayout(bounds);

    // Apply each child's chosen step. performLayout() just set every child's bounds to its
    // footprint -- the on-screen rectangle it should occupy, deliberately requested smaller than
    // the child's authored fixed size(s) above for any step < 1.0 -- so each child's current bounds
    // ARE the footprint to hand over.
    for (size_t i = 0; i < children.size(); ++i)
        applyScaledFootprint(*children[i], children[i]->asComponent().getBounds(), steps[i]);
}

void BaseComponent::applyScaledFootprint(LayoutParticipant& child, const juce::Rectangle<int> footprint,
                                         const float step, const FootprintFit fit)
{
    // setTransform()'s semantics (verified against JUCE's own documentation) scale a component's
    // logical bounds *and position* together, relative to its parent's origin -- so to land back on
    // the same footprint, the logical bounds handed to setBounds() must be the footprint divided by
    // `step` on all four components. Under FootprintFit::authoredFixedAxes a fixed axis is taken
    // straight from its authored constant instead, which is that same number exactly
    // (fixed * step / step) without the rounding a real division would introduce; a flexing axis is
    // compensated the same way (footprint / step) so its transformed size still fills the footprint.
    if (step >= 1.0f)
    {
        child.asComponent().setTransform(juce::AffineTransform());
        child.asComponent().setBounds(footprint);
        return;
    }

    // Under `exact` the caller has said its footprint is not round(fixed * step) and means it, so
    // neither axis is allowed to snap back to what the child declares about itself.
    const bool snapFixedAxes = fit == FootprintFit::authoredFixedAxes;
    const std::optional<int> fixedWidth = snapFixedAxes ? child.getFixedWidth() : std::nullopt;
    const std::optional<int> fixedHeight = snapFixedAxes ? child.getFixedHeight() : std::nullopt;

    const float logicalWidth  = fixedWidth.has_value()  ? (float) *fixedWidth  : (float) footprint.getWidth()  / step;
    const float logicalHeight = fixedHeight.has_value() ? (float) *fixedHeight : (float) footprint.getHeight() / step;
    const float logicalX = (float) footprint.getX() / step;
    const float logicalY = (float) footprint.getY() / step;

    child.asComponent().setBounds((int) std::round(logicalX), (int) std::round(logicalY),
                                  (int) std::round(logicalWidth), (int) std::round(logicalHeight));
    child.asComponent().setTransform(juce::AffineTransform::scale(step));
}

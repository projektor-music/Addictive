/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

#include "Core/Util/Constants.h"

#include <cmath>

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

    // Starved-fixed-axis downscale steps (resizes plan §4.3), one per child, indices aligned with
    // `children`/`flexBox.items`. Selected against this row's own `bounds` -- every real call site
    // today has at most one fixed-axis child per row, so `bounds` itself (rather than bounds minus
    // other fixed siblings' claims) is the relevant "allotted" rectangle; see this chapter's Status
    // note for the fuller reasoning. A child with no fixed axis always steps at 1.0.
    std::vector<float> steps;
    steps.reserve(children.size());

    for (auto* child : children)
    {
        juce::FlexItem item(*child);

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        const float step = selectScaleStep(fixedWidth, fixedHeight, bounds);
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
    // footprint -- the on-screen rectangle it should occupy (deliberately requested smaller than
    // the child's authored fixed size(s) above, for any step < 1.0). setTransform()'s doc-verified
    // semantics (this chapter's own checkbox) scale a component's logical bounds *and position*
    // together, relative to its parent's origin -- so to land back on the same footprint, the
    // logical bounds handed to setBounds() must be the footprint divided by `step` on all four
    // components. Fixed axes then resolve to their authored constant (footprint / step ==
    // fixed * step / step == fixed, exactly); a flexing axis is compensated the same way
    // (footprint / step) so its transformed size still fills the footprint. A step of 1.0 clears
    // any previous transform. Stateless -- recomputed fresh every pass, no hysteresis.
    for (size_t i = 0; i < children.size(); ++i)
    {
        auto* child = children[i];
        const float step = steps[i];

        if (step >= 1.0f)
        {
            child->setTransform(juce::AffineTransform());
            continue;
        }

        const auto footprint = child->getBounds();
        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();

        const float logicalWidth  = fixedWidth.has_value()  ? (float) *fixedWidth  : (float) footprint.getWidth()  / step;
        const float logicalHeight = fixedHeight.has_value() ? (float) *fixedHeight : (float) footprint.getHeight() / step;
        const float logicalX = (float) footprint.getX() / step;
        const float logicalY = (float) footprint.getY() / step;

        child->setBounds((int) std::round(logicalX), (int) std::round(logicalY),
                         (int) std::round(logicalWidth), (int) std::round(logicalHeight));
        child->setTransform(juce::AffineTransform::scale(step));
    }
}

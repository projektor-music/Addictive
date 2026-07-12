/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

#include <algorithm>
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

float BaseComponent::effectiveScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                        juce::Rectangle<int> allotted)
{
    if (!fixedWidth.has_value() && !fixedHeight.has_value())
        return 1.0f;

    return std::min(selectScaleStep(fixedWidth, fixedHeight, allotted), GlobalScaleManager::getInstance().getScale());
}

void BaseComponent::layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                              juce::FlexBox::Direction direction, juce::FlexItem::AlignSelf fixedChildAlignment)
{
    const bool isRow = direction == juce::FlexBox::Direction::row || direction == juce::FlexBox::Direction::rowReverse;

    juce::FlexBox flexBox;
    flexBox.flexDirection = direction;

    // Every other fixed-main-axis sibling's own unscaled claim, summed once up front, so a child
    // sharing its row with other fixed-axis siblings shrinks against what's actually left for it
    // -- not against the whole row alone (a follow-up fix, 2026-07-12: with a single fixed-axis
    // child per row, checking its own size against the whole `bounds` was equivalent to checking
    // against its real fair share, since nothing else was competing for the same main-axis space.
    // Once a second fixed-axis sibling joined the same row, each one kept fitting independently
    // against the full row width, so neither shrank to make room for the other -- their combined
    // demand could overflow the row while the flexible siblings between them were squeezed toward
    // zero. This was flagged as a known limitation, not fixed, when §4.3 was implemented -- see
    // this file's own git history / docs/plans/2026-07-06_resizes-implementation.md.)
    int totalFixedMain = 0;
    for (auto* sibling : children)
    {
        const std::optional<int> siblingFixedMain = isRow ? sibling->getFixedWidth() : sibling->getFixedHeight();
        if (siblingFixedMain.has_value())
            totalFixedMain += *siblingFixedMain;
    }

    // Starved-fixed-axis downscale steps (resizes plan §4.3), one per child, indices aligned with
    // `children`/`flexBox.items`. A child with no fixed axis always steps at 1.0.
    std::vector<float> steps;
    steps.reserve(children.size());

    for (auto* child : children)
    {
        juce::FlexItem item(*child);

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        // This child's own fair-share ceiling: the row's main-axis space minus every *other*
        // fixed-main sibling's own unscaled claim (this child's own claim is excluded from the
        // subtraction, so a lone fixed child in an otherwise-flexible row sees the same `bounds`
        // it always has -- existing single-fixed-sibling behavior is unchanged). The cross axis
        // isn't shared the same way (every child gets its own independent cross-axis slot via
        // stretch or its own fixed value), so it's left as `bounds` unmodified.
        juce::Rectangle<int> allotted = bounds;
        if (fixedMain.has_value())
        {
            const int otherFixedMain = totalFixedMain - *fixedMain;
            const int mainAllowance = juce::jmax(0, (isRow ? bounds.getWidth() : bounds.getHeight()) - otherFixedMain);
            if (isRow)
                allotted.setWidth(mainAllowance);
            else
                allotted.setHeight(mainAllowance);
        }

        const float step = effectiveScaleStep(fixedWidth, fixedHeight, allotted);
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

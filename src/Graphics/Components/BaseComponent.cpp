/*
  ==============================================================================

    BaseComponent.cpp

  ==============================================================================
*/

#include "BaseComponent.h"

#include "Core/Managers/GlobalScaleManager.h"
#include "Graphics/Configs/ConfigFactory.h"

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

std::optional<ConfigKeys::EdgeType> BaseComponent::getMarginKey() const
{
    return std::nullopt;
}

std::optional<ConfigKeys::EdgeType> BaseComponent::getPaddingKey() const
{
    return std::nullopt;
}

void BaseComponent::applyFixedSizeFromConfig()
{
    setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()));
}

juce::Rectangle<int> BaseComponent::getBorderBounds() const
{
    return removeEdges(getLocalBounds(), getMarginKey());
}

juce::Rectangle<int> BaseComponent::getContentBounds() const
{
    return removeEdges(getBorderBounds(), getPaddingKey());
}

float BaseComponent::resolveTextHeight(int maxTextHeight) const
{
    // Height alone, never the string's measured width. Fitting to width would size each instance
    // from its own content, so two fields sharing a config would render at different sizes as soon
    // as their values differed in length -- and a single field would resize mid-drag as its value
    // crossed 9 to 10, or gained a minus sign. Overflowing a narrow box is the accepted cost.
    return juce::jmin((float) maxTextHeight, (float) getContentBounds().getHeight());
}

int BaseComponent::getTotalMarginWidth() const
{
    return resolveEdges(getMarginKey()).getLeftAndRight();
}

int BaseComponent::getTotalMarginHeight() const
{
    return resolveEdges(getMarginKey()).getTopAndBottom();
}

juce::BorderSize<int> BaseComponent::resolveEdges(std::optional<ConfigKeys::EdgeType> key) const
{
    if (!key.has_value())
        return {};

    const EdgeConfig& edges = ConfigFactory::getInstance().getEdgeConfig(*key);

    // A transform this component was given by its parent's layoutRow() already scales everything
    // painted inside it, edges included -- scaling here as well would square the step. Only the
    // untransformed case, which renders 1:1, has to scale its own edges. Reading isTransformed()
    // rather than re-deriving layoutRow's own fixed-axis branch means this stays correct whoever
    // applied the transform, and setTransform(identity) resets JUCE's stored transform to null, so
    // layoutRow clearing a step of 1.0 correctly reports as untransformed here.
    const float step = isTransformed() ? 1.0f : GlobalScaleManager::getInstance().getScale();

    const auto scaled = [step](int edge) { return (int) std::round((float) edge * step); };

    return { scaled(edges.getTop()), scaled(edges.getLeft()),
             scaled(edges.getBottom()), scaled(edges.getRight()) };
}

juce::Rectangle<int> BaseComponent::removeEdges(juce::Rectangle<int> bounds,
                                                std::optional<ConfigKeys::EdgeType> key) const
{
    const auto edges = resolveEdges(key);

    // Deliberately not BorderSize::subtractedFrom(), which does not clamp -- an inset wider than
    // its box would hand back a negative size rather than an empty rectangle.
    return { bounds.getX() + edges.getLeft(),
             bounds.getY() + edges.getTop(),
             juce::jmax(0, bounds.getWidth()  - edges.getLeftAndRight()),
             juce::jmax(0, bounds.getHeight() - edges.getTopAndBottom()) };
}

void BaseComponent::layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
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
        juce::FlexItem item(*child);

        const std::optional<int> fixedWidth = child->getFixedWidth();
        const std::optional<int> fixedHeight = child->getFixedHeight();
        const std::optional<int> fixedMain  = isRow ? fixedWidth  : fixedHeight;
        const std::optional<int> fixedCross = isRow ? fixedHeight : fixedWidth;

        const float step = (fixedWidth.has_value() || fixedHeight.has_value()) ? globalStep : 1.0f;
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
    // the child's authored fixed size(s) above, for any step < 1.0). setTransform()'s semantics
    // (verified against JUCE's own documentation) scale a component's logical bounds *and position*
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

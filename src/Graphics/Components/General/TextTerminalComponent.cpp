/*
  ==============================================================================

    TextTerminalComponent.cpp
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#include "TextTerminalComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** The base colour `key` resolves to. */
    juce::Colour baseColour(ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

//==============================================================================

TextTerminalComponent::TextTerminalComponent(ConfigKeys::TextTerminalType key)
    : config(ConfigFactory::getInstance().getTextTerminalConfig(key))
{
}

void TextTerminalComponent::setLines(std::vector<Line> newLines)
{
    const auto added = (int) newLines.size() - (int) lines.size();
    lines = std::move(newLines);

    if (! isPinned())
        scrollOffsetLines = juce::jlimit(0, maxScrollOffset(), scrollOffsetLines + added);

    repaint();
}

void TextTerminalComponent::paint(juce::Graphics& g)
{
    const auto border = getBorderBounds();
    g.setColour(baseColour(config.getBackgroundKey()));
    g.fillRect(border);

    // drawRect contains its stroke inside the rectangle, so the outline never reaches the margin.
    g.setColour(baseColour(config.getOutlineKey()));
    g.drawRect(border.toFloat(), config.getOutlineWidth());

    const auto content = getContentBounds();
    const auto lineHeight = resolveTextHeight(config.getTextHeight());
    const auto pitch = lineHeight + (float) config.getLineSpacing();
    const auto newest = (int) lines.size() - 1 - scrollOffsetLines;
    const auto first = juce::jmax(0, newest - visibleLineCount() + 1);
    const auto count = newest - first + 1;

    if (count <= 0)
        return;

    const auto blockHeight = (float) count * pitch - (float) config.getLineSpacing();
    auto y = config.isFillFromBottom() ? (float) content.getBottom() - blockHeight : (float) content.getY();

    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(lineHeight));
    const auto textColour = baseColour(config.getTextKey());
    const auto highlightColour = baseColour(config.getHighlightKey());

    for (int i = first; i <= newest; ++i)
    {
        const auto& line = lines[(size_t) i];
        g.setColour(line.highlight ? highlightColour : textColour);
        g.drawText(line.text, juce::Rectangle<float>((float) content.getX(), y, (float) content.getWidth(), lineHeight),
                   juce::Justification::centredLeft, true);
        y += pitch;
    }
}

void TextTerminalComponent::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    // Wheel up reads back through older lines, which is a larger offset from the newest.
    const auto step = wheel.deltaY > 0.0f ? wheelLinesPerNotch : -wheelLinesPerNotch;
    const auto offset = juce::jlimit(0, maxScrollOffset(), scrollOffsetLines + step);

    if (offset != scrollOffsetLines)
    {
        scrollOffsetLines = offset;
        repaint();
    }
}

int TextTerminalComponent::visibleLineCount() const
{
    const auto pitch = resolveTextHeight(config.getTextHeight()) + (float) config.getLineSpacing();

    if (pitch <= 0.0f)
        return 0;

    return (int) (((float) getContentBounds().getHeight() + (float) config.getLineSpacing()) / pitch);
}

int TextTerminalComponent::maxScrollOffset() const
{
    return juce::jmax(0, (int) lines.size() - visibleLineCount());
}

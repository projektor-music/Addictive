/*
  ==============================================================================

    ManualDocumentComponent.cpp
    Created: 4 Oct 2026 10:34:37pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualDocumentComponent.h"

#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    juce::Colour colourOf(ConfigKeys::StateColorType key)
    {
        return ConfigFactory::getInstance().getStateColorConfig(key).getColor(std::nullopt);
    }

    std::vector<ManualSpan> plainSpans(const juce::String& text)
    {
        ManualSpan span;
        span.text = text;
        return { span };
    }
}

//==============================================================================

ManualDocumentComponent::ManualDocumentComponent(ConfigKeys::ManualType key, const ManualLibrary& library)
    : config(ConfigFactory::getInstance().getManualConfig(key)), library(library)
{
    // paint() fills every pixel, so nothing behind it repaints while scrolling.
    setOpaque(true);
}

void ManualDocumentComponent::setBlocks(std::vector<ManualBlock> blocksToShow)
{
    blocks = std::move(blocksToShow);
    laidOutWidth = -1;
    layOut(getWidth());
    repaint();
}

int ManualDocumentComponent::getHeightForWidth(int width)
{
    layOut(width);
    return laidOutHeight;
}

std::optional<int> ManualDocumentComponent::getAnchorY(const juce::String& anchor) const
{
    const auto it = anchorYs.find(anchor);
    if (it == anchorYs.end())
        return std::nullopt;
    return it->second;
}

void ManualDocumentComponent::paint(juce::Graphics& g)
{
    g.fillAll(colourOf(config.getBackgroundKey()));
    const auto clip = g.getClipBounds().toFloat();

    for (const auto& piece : pieces)
    {
        // Only what the viewport shows; the whole manual is thousands of pieces.
        if (! piece.area.intersects(clip))
            continue;

        switch (piece.kind)
        {
            case Piece::Kind::Text:
                piece.layout.draw(g, piece.area);
                break;
            case Piece::Kind::Fill:
            case Piece::Kind::Line:
                g.setColour(colourOf(piece.colourKey));
                g.fillRect(piece.area);
                break;
            case Piece::Kind::Image:
                g.drawImage(piece.image, piece.area, juce::RectanglePlacement::stretchToFit);
                break;
        }
    }
}

void ManualDocumentComponent::resized()
{
    layOut(getWidth());
}

void ManualDocumentComponent::mouseMove(const juce::MouseEvent& e)
{
    setMouseCursor(linkAt(e.position) != nullptr ? juce::MouseCursor::PointingHandCursor
                                                 : juce::MouseCursor::NormalCursor);
}

void ManualDocumentComponent::mouseUp(const juce::MouseEvent& e)
{
    if (const auto* link = linkAt(e.position); link != nullptr && onLinkClicked)
        onLinkClicked(link->anchor);
}

const ManualDocumentComponent::LinkArea* ManualDocumentComponent::linkAt(juce::Point<float> position) const
{
    for (const auto& link : links)
        if (link.area.contains(position))
            return &link;
    return nullptr;
}

juce::AttributedString ManualDocumentComponent::attributedFor(const std::vector<ManualSpan>& spans,
                                                              FontManager::Type baseFont, float height,
                                                              ConfigKeys::StateColorType colourKey) const
{
    auto& fonts = FontManager::getInstance();
    juce::AttributedString attributed;
    attributed.setWordWrap(juce::AttributedString::byWord);
    attributed.setLineSpacing((config.getLineSpacing() - 1.0f) * height);

    for (const auto& span : spans)
    {
        const auto type = span.code ? config.getCodeFont()
                        : span.bold ? config.getBoldFont()
                        : span.italic ? config.getItalicFont()
                        : baseFont;
        const auto colour = colourOf(span.linkAnchor.isNotEmpty() ? config.getLinkKey() : colourKey);
        attributed.append(span.text, fonts.get(type).withHeight(height), colour);
    }
    return attributed;
}

void ManualDocumentComponent::collectLinks(const juce::TextLayout& layout, juce::Point<float> origin,
                                           const std::vector<ManualSpan>& spans)
{
    // Each link's character range in the attributed string, which is the spans' text end to end.
    std::vector<std::pair<juce::Range<int>, juce::String>> ranges;
    int offset = 0;
    for (const auto& span : spans)
    {
        const auto length = span.text.length();
        if (span.linkAnchor.isNotEmpty())
            ranges.emplace_back(juce::Range<int>(offset, offset + length), span.linkAnchor);
        offset += length;
    }

    if (ranges.empty())
        return;

    for (int i = 0; i < layout.getNumLines(); ++i)
    {
        const auto& line = layout.getLine(i);
        for (const auto* run : line.runs)
        {
            for (const auto& [range, anchor] : ranges)
            {
                if (! run->stringRange.intersects(range))
                    continue;

                const auto x = run->getRunBoundsX();
                const juce::Rectangle<float> area(origin.x + line.lineOrigin.x + x.getStart(),
                                                  origin.y + line.lineOrigin.y - line.ascent,
                                                  x.getLength(), line.ascent + line.descent);
                links.push_back({ area, anchor });
            }
        }
    }
}

void ManualDocumentComponent::layOut(int width)
{
    if (width == laidOutWidth)
        return;

    laidOutWidth = width;
    pieces.clear();
    links.clear();
    anchorYs.clear();

    // Before its first layout the component has no width, and laying out at one pixel wraps every word.
    if (width <= 0)
    {
        laidOutHeight = 0;
        return;
    }

    int top = 0, left = 0, bottom = 0, right = 0;
    if (const auto key = config.getPaddingKey())
    {
        const auto& edges = ConfigFactory::getInstance().getEdgeConfig(*key);
        top = edges.getTop();
        left = edges.getLeft();
        bottom = edges.getBottom();
        right = edges.getRight();
    }

    const auto contentX = (float) left;
    const auto contentWidth = (float) juce::jmax(1, width - left - right);
    const auto cellPadding = (float) config.getTableCellPadding();
    const auto bodyHeight = config.getBodyTextHeight();
    auto y = (float) top;

    // Lays `spans` out as one text piece at (x, y) and returns its height.
    const auto addText = [this](const std::vector<ManualSpan>& spans, FontManager::Type font, float height,
                                ConfigKeys::StateColorType colourKey, float x, float textY, float textWidth)
    {
        Piece piece;
        piece.kind = Piece::Kind::Text;
        piece.layout.createLayout(attributedFor(spans, font, height, colourKey), juce::jmax(1.0f, textWidth));
        piece.area = { x, textY, textWidth, piece.layout.getHeight() };
        collectLinks(piece.layout, piece.area.getPosition(), spans);
        const auto pieceHeight = piece.layout.getHeight();
        pieces.push_back(std::move(piece));
        return pieceHeight;
    };

    const auto addRect = [this](Piece::Kind kind, juce::Rectangle<float> area, ConfigKeys::StateColorType colourKey)
    {
        Piece piece;
        piece.kind = kind;
        piece.area = area;
        piece.colourKey = colourKey;
        pieces.push_back(std::move(piece));
    };

    for (size_t b = 0; b < blocks.size(); ++b)
    {
        const auto& block = blocks[b];
        if (b > 0)
            y += (float) config.getBlockGap();

        switch (block.kind)
        {
            case ManualBlock::Kind::Heading:
            {
                const auto height = block.headingLevel == 1 ? config.getHeading1TextHeight()
                                  : block.headingLevel == 2 ? config.getHeading2TextHeight()
                                  : config.getHeading3TextHeight();
                if (block.anchor.isNotEmpty())
                    anchorYs[block.anchor] = (int) y;
                y += addText(block.spans, config.getHeadingFont(), height, config.getHeadingKey(),
                             contentX, y, contentWidth);
                break;
            }

            case ManualBlock::Kind::Paragraph:
                y += addText(block.spans, config.getBodyFont(), bodyHeight, config.getTextKey(), contentX, y, contentWidth);
                break;

            case ManualBlock::Kind::BulletList:
            case ManualBlock::Kind::NumberedList:
            {
                // Each item sits inset by listIndent, its marker drawn in the indent.
                const auto indent = (float) config.getListIndent();
                for (size_t i = 0; i < block.items.size(); ++i)
                {
                    const auto marker = block.kind == ManualBlock::Kind::BulletList
                                            ? juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2"))
                                            : juce::String((int) i + 1) + ".";
                    const auto markerHeight = addText(plainSpans(marker), config.getBodyFont(), bodyHeight,
                                                      config.getTextKey(), contentX, y, indent);
                    const auto itemHeight = addText(block.items[i], config.getBodyFont(), bodyHeight,
                                                    config.getTextKey(), contentX + indent, y, contentWidth - indent);
                    y += juce::jmax(markerHeight, itemHeight);
                }
                break;
            }

            case ManualBlock::Kind::CodeBlock:
            {
                // The fill goes in first so the text is drawn over it.
                const auto fillIndex = pieces.size();
                addRect(Piece::Kind::Fill, {}, config.getCodeBackgroundKey());
                const auto textHeight = addText(plainSpans(block.code), config.getCodeFont(), bodyHeight,
                                                config.getTextKey(), contentX + cellPadding, y + cellPadding,
                                                contentWidth - 2.0f * cellPadding);
                pieces[fillIndex].area = { contentX, y, contentWidth, textHeight + 2.0f * cellPadding };
                y += textHeight + 2.0f * cellPadding;
                break;
            }

            case ManualBlock::Kind::Table:
            {
                size_t columns = 1;
                for (const auto& row : block.rows)
                    columns = juce::jmax(columns, row.size());

                const auto columnWidth = contentWidth / (float) columns;
                const auto lineKey = config.getTableLineKey();
                const auto tableTop = y;

                for (size_t r = 0; r < block.rows.size(); ++r)
                {
                    addRect(Piece::Kind::Line, { contentX, y, contentWidth, 1.0f }, lineKey);

                    // The header row is drawn in the bold font.
                    const auto font = r == 0 ? config.getBoldFont() : config.getBodyFont();
                    float rowHeight = 0.0f;
                    for (size_t c = 0; c < block.rows[r].size(); ++c)
                        rowHeight = juce::jmax(rowHeight, addText(block.rows[r][c], font, bodyHeight, config.getTextKey(),
                                                                  contentX + (float) c * columnWidth + cellPadding,
                                                                  y + cellPadding, columnWidth - 2.0f * cellPadding));
                    y += rowHeight + 2.0f * cellPadding;
                }

                addRect(Piece::Kind::Line, { contentX, y, contentWidth, 1.0f }, lineKey);
                for (size_t c = 0; c <= columns; ++c)
                    addRect(Piece::Kind::Line,
                            { juce::jmin(contentX + (float) c * columnWidth, contentX + contentWidth - 1.0f), tableTop,
                              1.0f, y - tableTop + 1.0f },
                            lineKey);
                y += 1.0f;
                break;
            }

            case ManualBlock::Kind::Image:
            {
                const auto image = library.getImage(block.imageFile);
                if (! image.isValid())
                {
                    // A missing image reads as its alt text.
                    y += addText(plainSpans(block.imageAlt), config.getItalicFont(), bodyHeight, config.getTextKey(),
                                 contentX, y, contentWidth);
                    break;
                }

                // Scaled down to the content width, never up.
                const auto scale = juce::jmin(1.0f, contentWidth / (float) image.getWidth());
                Piece piece;
                piece.kind = Piece::Kind::Image;
                piece.image = image;
                piece.area = { contentX, y, (float) image.getWidth() * scale, (float) image.getHeight() * scale };
                y += piece.area.getHeight();
                pieces.push_back(std::move(piece));
                break;
            }
        }
    }

    laidOutHeight = (int) std::ceil(y) + bottom;
}

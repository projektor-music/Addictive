/*
  ==============================================================================

    EffectEditorLayout.cpp
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EffectEditorLayout.h"

#include "Core/Parameters/EffectParameterSpecs.h"

//==============================================================================
EffectEditorLayout::EffectEditorLayout(juce::Component& ownerToUse, const EffectType typeToUse, std::vector<Group> groupsToUse,
                                       const Picture placementToUse)
    : owner(ownerToUse), type(typeToUse), groups(std::move(groupsToUse)), placement(placementToUse)
{
    for (const auto& group : groups)
    {
        titles.push_back(std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, group.title));
        owner.addChildComponent(titles.back().get());
        titles.back()->setVisible(group.toggle == nullptr);
    }
}

void EffectEditorLayout::setCells(std::vector<juce::Component*> cellsByIndex)
{
    cells = std::move(cellsByIndex);
}

int EffectEditorLayout::columnsOf(const Group& group)
{
    const int rows = juce::jmax(1, group.rows);
    return juce::jmax(1, (group.keys.size() + rows - 1) / rows);
}

int EffectEditorLayout::totalColumns() const
{
    int columns = 0;

    for (const auto& group : groups)
        columns += columnsOf(group);

    return juce::jmax(1, columns);
}

int EffectEditorLayout::maxRows() const
{
    int rows = 1;

    for (const auto& group : groups)
        rows = juce::jmax(rows, juce::jmin(juce::jmax(1, group.rows), group.keys.size()));

    return rows;
}

int EffectEditorLayout::knobAreaWidth(const int cellWidth) const
{
    return totalColumns() * cellWidth + juce::jmax(0, (int) groups.size() - 1) * gap;
}

int EffectEditorLayout::knobAreaHeight(const int knob) const
{
    return titleHeight + maxRows() * (knob + cellTextHeight);
}

juce::Rectangle<int> EffectEditorLayout::preferredBounds() const
{
    const int knobsWidth = knobAreaWidth(minCellWidth);
    const int knobsHeight = knobAreaHeight(minKnob);

    if (placement == Picture::Beside)
        return { 0, 0, 2 * padding + minPictureWidth + gap + knobsWidth,
                 2 * padding + topRowHeight + gap + juce::jmax(minPictureWidth, knobsHeight) };

    return { 0, 0, 2 * padding + juce::jmax(knobsWidth, minPictureWidth),
             2 * padding + topRowHeight + gap + minPictureHeight + gap + knobsHeight };
}

void EffectEditorLayout::layout(const juce::Rectangle<int> bounds, const std::vector<TopItem>& topRow,
                                juce::Component* picture) const
{
    auto area = bounds.reduced(padding);

    // The top row: fixed widths first, the menus sharing what is left, one gap between neighbours.
    if (! topRow.empty())
    {
        auto row = area.removeFromTop(topRowHeight);
        area.removeFromTop(gap);

        int fixed = 0, flexible = 0;

        for (const auto& [component, width] : topRow)
        {
            fixed += width;
            flexible += width == 0 ? 1 : 0;
        }

        const int spare = row.getWidth() - fixed - gap * ((int) topRow.size() - 1);
        // A flexible item never takes more than half the row, so a lone menu matches either of two and its list stays narrow.
        const int flexibleWidth = flexible > 0 ? juce::jmax(0, juce::jmin(spare / flexible, (row.getWidth() - gap) / 2)) : 0;

        for (const auto& [component, width] : topRow)
        {
            const auto item = row.removeFromLeft(width > 0 ? width : flexibleWidth);
            row.removeFromLeft(gap);

            if (component != nullptr)
                component->setBounds(item);
        }
    }

    // The picture beside the knobs is a square as tall as the space, but never so wide the knobs lose
    // their minimum width.
    if (placement == Picture::Beside)
    {
        const int widest = area.getWidth() - gap - knobAreaWidth(minCellWidth);
        const int side = juce::jlimit(juce::jmin(minPictureWidth, widest), juce::jmax(minPictureWidth, widest), area.getHeight());
        const auto pictureArea = area.removeFromLeft(side);
        area.removeFromLeft(gap);

        if (picture != nullptr)
            picture->setBounds(pictureArea.withHeight(juce::jmin(side, pictureArea.getHeight())));
    }

    // Knobs grow with the width they are given, and shrink back toward the minimum only as far as the
    // height needs, so the picture above them keeps at least its minimum height.
    const int columns = totalColumns();
    const int groupGaps = juce::jmax(0, (int) groups.size() - 1) * gap;
    const int cellWidth = juce::jmax(minCellWidth, (area.getWidth() - groupGaps) / columns);

    const int heightForKnobs = placement == Picture::Above ? area.getHeight() - gap - minPictureHeight : area.getHeight();
    int knob = juce::jlimit(minKnob, maxKnob, cellWidth - 2 * gap);

    while (knob > minKnob && knobAreaHeight(knob) > heightForKnobs)
        --knob;

    auto knobArea = placement == Picture::Above ? area.removeFromBottom(knobAreaHeight(knob))
                                                : area.removeFromTop(knobAreaHeight(knob));

    if (placement == Picture::Above)
    {
        area.removeFromBottom(gap);

        if (picture != nullptr)
            picture->setBounds(area);
    }

    // Integer division can leave a few pixels over, split evenly either side.
    int x = knobArea.getX() + juce::jmax(0, knobArea.getWidth() - knobAreaWidth(cellWidth)) / 2;
    const int cellHeight = knob + cellTextHeight;

    for (size_t index = 0; index < groups.size(); ++index)
    {
        const auto& group = groups[index];
        const int groupColumns = columnsOf(group);

        const juce::Rectangle<int> titleRow(x, knobArea.getY(), groupColumns * cellWidth, titleHeight);
        titles[index]->setBounds(titleRow);

        if (group.toggle != nullptr)
            group.toggle->setBounds(titleRow);

        // Left to right, then down, so a group reads in the order its keys are listed.
        for (int position = 0; position < group.keys.size(); ++position)
        {
            const int row = position / groupColumns, column = position % groupColumns;
            const int tableRow = EffectParameterSpecs::indexOf(type, group.keys[position]);

            if (! juce::isPositiveAndBelow(tableRow, (int) cells.size()) || cells[(size_t) tableRow] == nullptr)
                continue;

            cells[(size_t) tableRow]->setBounds(x + column * cellWidth, knobArea.getY() + titleHeight + row * cellHeight,
                                                cellWidth, cellHeight);
        }

        x += groupColumns * cellWidth + gap;
    }
}

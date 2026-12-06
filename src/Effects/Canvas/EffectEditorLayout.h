/*
  ==============================================================================

    EffectEditorLayout.h
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <utility>
#include <vector>

#include "Core/Parameters/EffectConfigs.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"

//==============================================================================
/**
    The arrangement every effect window shares: a row of menus and toggles across the top, the effect's
    picture, and its knobs in titled groups chosen per effect type.

    It scales with the window. Knobs grow with the width up to maxKnob and the picture takes every pixel
    the knobs leave, so a bigger window shows a bigger picture and bigger knobs, while the preferred size
    is the smallest one at which nothing overlaps.

    Message thread only. Holds its owner by reference and adds the group titles to it as children.
*/
class EffectEditorLayout
{
public:
    /** One titled block of knobs, filled column by column, `rows` knobs tall. */
    struct Group
    {
        juce::String title;
        juce::StringArray keys;
        int rows = 2;

        /** A toggle switching the whole group, shown in place of the title so it sits on the knobs it switches; null shows the title. */
        juce::Component* toggle = nullptr;
    };

    /** Whether the picture spans the width above the knobs, or stands square to their left. */
    enum class Picture { Above, Beside };

    /** One top-row item: its component, and its fixed width, or 0 to share the space left over up to half the row. */
    using TopItem = std::pair<juce::Component*, int>;

    /** Builds a title per group as a child of `owner`; `owner` must outlive this. */
    EffectEditorLayout(juce::Component& owner, EffectType type, std::vector<Group> groups, Picture placement = Picture::Above);

    /** The editor's knob cells by table row; a missing or null cell leaves its place empty. */
    void setCells(std::vector<juce::Component*> cellsByIndex);

    /** Places `topRow`, `picture` and every grouped cell inside `bounds`, which is the editor's whole area. */
    void layout(juce::Rectangle<int> bounds, const std::vector<TopItem>& topRow, juce::Component* picture) const;

    /** The smallest size at which nothing overlaps: every knob at minKnob and the picture at its minimum. */
    [[nodiscard]] juce::Rectangle<int> preferredBounds() const;

    static constexpr int padding = 8, gap = 8, topRowHeight = 24, titleHeight = 20,
                         minCellWidth = 72, cellTextHeight = 40, minKnob = 40, maxKnob = 72,
                         minPictureHeight = 110, minPictureWidth = 240;

private:
    /** How many knob columns `group` needs. */
    [[nodiscard]] static int columnsOf(const Group& group);

    /** The knob columns of every group together. */
    [[nodiscard]] int totalColumns() const;

    /** The tallest group's knob rows. */
    [[nodiscard]] int maxRows() const;

    /** The width every group needs at cell width `cellWidth`, gaps between groups included. */
    [[nodiscard]] int knobAreaWidth(int cellWidth) const;

    /** The height the groups need with knobs of `knob` pixels. */
    [[nodiscard]] int knobAreaHeight(int knob) const;

    juce::Component& owner;
    const EffectType type;
    const std::vector<Group> groups;
    const Picture placement;

    std::vector<std::unique_ptr<TextLabelStaticComponent>> titles;
    std::vector<juce::Component*> cells;
};

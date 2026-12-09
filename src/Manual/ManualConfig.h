/*
  ==============================================================================

    ManualConfig.h
    Created: 4 Oct 2026 10:29:30pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"
#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Style and layout data for every manual surface: the document's colours, fonts and spacing, the
    viewer's header, sidebar and OS-window size, and manual mode's tooltip and outlines.
*/
class ManualConfig
{
public:
    /**
        @param backgroundKey              Key for the fill behind a manual document.
        @param textKey                    Key for body text.
        @param headingKey                 Key for heading text.
        @param linkKey                    Key for link text.
        @param codeBackgroundKey          Key for the fill behind a code block.
        @param tableLineKey               Key for the lines around and between table cells.
        @param bodyFont                   Font for body text.
        @param boldFont                   Font for bold text and a table's header row.
        @param italicFont                 Font for italic text.
        @param codeFont                   Font for inline code and code blocks.
        @param headingFont                Font for headings.
        @param bodyTextHeight             Height in pixels of body, list, table and code text.
        @param heading1TextHeight         Height in pixels of a # heading.
        @param heading2TextHeight         Height in pixels of a ## heading.
        @param heading3TextHeight         Height in pixels of a ### heading.
        @param lineSpacing                Distance between wrapped lines as a multiple of the text height.
        @param blockGap                   Vertical gap in pixels between blocks.
        @param listIndent                 Left inset in pixels of list items and of each sidebar depth step.
        @param tableCellPadding           Inset in pixels of every table cell and of a code block's text.
        @param viewportKey                Key for every scrolling viewport the manual uses.
        @param viewerSidebarWidth         Width in pixels of the viewer's contents sidebar.
        @param viewerSidebarRowHeight     Height in pixels of one sidebar row.
        @param viewerSidebarButtonKey     Key for a sidebar row.
        @param viewerSidebarBackgroundKey Key for the sidebar's fill.
        @param viewerOsWindowWidth        Width the viewer's OS window opens at.
        @param viewerOsWindowHeight       Height the viewer's OS window opens at.
        @param tooltipWidth               The manual tooltip's fixed width in pixels.
        @param tooltipMaxHeight           The tallest the tooltip grows before it scrolls, in pixels.
        @param tooltipGap                 Gap in pixels between the tooltip and the element it explains.
        @param tooltipOutlineKey          Key for the tooltip's outline.
        @param tooltipOutlineWidth        Width in pixels of the tooltip's outline.
        @param tooltipLinkButtonKey       Key for the tooltip's "Open in Manual" button.
        @param tooltipLinkRowHeight       Height in pixels of the row that button sits in.
        @param overlayOutlineKey          Key for the outlines manual mode draws; its Hover colour marks the hovered element.
        @param overlayOutlineWidth        Width in pixels of an outline.
        @param overlayHoverOutlineWidth   Width in pixels of the hovered element's outline.
        @param overlayRefreshHz           How many times a second the outlines are recomputed.
        @param paddingKey                 Key for the inset between a document's edge and its text, or std::nullopt for none.
    */
    ManualConfig(ConfigKeys::StateColorType backgroundKey,
                 ConfigKeys::StateColorType textKey,
                 ConfigKeys::StateColorType headingKey,
                 ConfigKeys::StateColorType linkKey,
                 ConfigKeys::StateColorType codeBackgroundKey,
                 ConfigKeys::StateColorType tableLineKey,
                 FontManager::Type bodyFont,
                 FontManager::Type boldFont,
                 FontManager::Type italicFont,
                 FontManager::Type codeFont,
                 FontManager::Type headingFont,
                 float bodyTextHeight,
                 float heading1TextHeight,
                 float heading2TextHeight,
                 float heading3TextHeight,
                 float lineSpacing,
                 int blockGap,
                 int listIndent,
                 int tableCellPadding,
                 ConfigKeys::ViewportVerticalType viewportKey,
                 int viewerSidebarWidth,
                 int viewerSidebarRowHeight,
                 ConfigKeys::ButtonTextType viewerSidebarButtonKey,
                 ConfigKeys::StateColorType viewerSidebarBackgroundKey,
                 int viewerOsWindowWidth,
                 int viewerOsWindowHeight,
                 int tooltipWidth,
                 int tooltipMaxHeight,
                 int tooltipGap,
                 ConfigKeys::StateColorType tooltipOutlineKey,
                 float tooltipOutlineWidth,
                 ConfigKeys::ButtonTextType tooltipLinkButtonKey,
                 int tooltipLinkRowHeight,
                 ConfigKeys::StateColorType overlayOutlineKey,
                 float overlayOutlineWidth,
                 float overlayHoverOutlineWidth,
                 int overlayRefreshHz,
                 std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), textKey(textKey), headingKey(headingKey), linkKey(linkKey),
          codeBackgroundKey(codeBackgroundKey), tableLineKey(tableLineKey), bodyFont(bodyFont),
          boldFont(boldFont), italicFont(italicFont), codeFont(codeFont), headingFont(headingFont),
          bodyTextHeight(bodyTextHeight), heading1TextHeight(heading1TextHeight),
          heading2TextHeight(heading2TextHeight), heading3TextHeight(heading3TextHeight),
          lineSpacing(lineSpacing), blockGap(blockGap), listIndent(listIndent),
          tableCellPadding(tableCellPadding), viewportKey(viewportKey),
          viewerSidebarWidth(viewerSidebarWidth), viewerSidebarRowHeight(viewerSidebarRowHeight),
          viewerSidebarButtonKey(viewerSidebarButtonKey),
          viewerSidebarBackgroundKey(viewerSidebarBackgroundKey), viewerOsWindowWidth(viewerOsWindowWidth),
          viewerOsWindowHeight(viewerOsWindowHeight), tooltipWidth(tooltipWidth),
          tooltipMaxHeight(tooltipMaxHeight), tooltipGap(tooltipGap), tooltipOutlineKey(tooltipOutlineKey),
          tooltipOutlineWidth(tooltipOutlineWidth), tooltipLinkButtonKey(tooltipLinkButtonKey),
          tooltipLinkRowHeight(tooltipLinkRowHeight), overlayOutlineKey(overlayOutlineKey),
          overlayOutlineWidth(overlayOutlineWidth), overlayHoverOutlineWidth(overlayHoverOutlineWidth),
          overlayRefreshHz(overlayRefreshHz), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey() const { return textKey; }
    [[nodiscard]] ConfigKeys::StateColorType getHeadingKey() const { return headingKey; }
    [[nodiscard]] ConfigKeys::StateColorType getLinkKey() const { return linkKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCodeBackgroundKey() const { return codeBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTableLineKey() const { return tableLineKey; }
    [[nodiscard]] FontManager::Type getBodyFont() const { return bodyFont; }
    [[nodiscard]] FontManager::Type getBoldFont() const { return boldFont; }
    [[nodiscard]] FontManager::Type getItalicFont() const { return italicFont; }
    [[nodiscard]] FontManager::Type getCodeFont() const { return codeFont; }
    [[nodiscard]] FontManager::Type getHeadingFont() const { return headingFont; }
    [[nodiscard]] float getBodyTextHeight() const { return bodyTextHeight; }
    [[nodiscard]] float getHeading1TextHeight() const { return heading1TextHeight; }
    [[nodiscard]] float getHeading2TextHeight() const { return heading2TextHeight; }
    [[nodiscard]] float getHeading3TextHeight() const { return heading3TextHeight; }
    [[nodiscard]] float getLineSpacing() const { return lineSpacing; }
    [[nodiscard]] int getBlockGap() const { return blockGap; }
    [[nodiscard]] int getListIndent() const { return listIndent; }
    [[nodiscard]] int getTableCellPadding() const { return tableCellPadding; }
    [[nodiscard]] ConfigKeys::ViewportVerticalType getViewportKey() const { return viewportKey; }
    [[nodiscard]] int getViewerSidebarWidth() const { return viewerSidebarWidth; }
    [[nodiscard]] int getViewerSidebarRowHeight() const { return viewerSidebarRowHeight; }
    [[nodiscard]] ConfigKeys::ButtonTextType getViewerSidebarButtonKey() const { return viewerSidebarButtonKey; }
    [[nodiscard]] ConfigKeys::StateColorType getViewerSidebarBackgroundKey() const { return viewerSidebarBackgroundKey; }
    [[nodiscard]] int getViewerOsWindowWidth() const { return viewerOsWindowWidth; }
    [[nodiscard]] int getViewerOsWindowHeight() const { return viewerOsWindowHeight; }
    [[nodiscard]] int getTooltipWidth() const { return tooltipWidth; }
    [[nodiscard]] int getTooltipMaxHeight() const { return tooltipMaxHeight; }
    [[nodiscard]] int getTooltipGap() const { return tooltipGap; }
    [[nodiscard]] ConfigKeys::StateColorType getTooltipOutlineKey() const { return tooltipOutlineKey; }
    [[nodiscard]] float getTooltipOutlineWidth() const { return tooltipOutlineWidth; }
    [[nodiscard]] ConfigKeys::ButtonTextType getTooltipLinkButtonKey() const { return tooltipLinkButtonKey; }
    [[nodiscard]] int getTooltipLinkRowHeight() const { return tooltipLinkRowHeight; }
    [[nodiscard]] ConfigKeys::StateColorType getOverlayOutlineKey() const { return overlayOutlineKey; }
    [[nodiscard]] float getOverlayOutlineWidth() const { return overlayOutlineWidth; }
    [[nodiscard]] float getOverlayHoverOutlineWidth() const { return overlayHoverOutlineWidth; }
    [[nodiscard]] int getOverlayRefreshHz() const { return overlayRefreshHz; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const ManualConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ManualConfig>& describeFields();

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType headingKey;
    ConfigKeys::StateColorType linkKey;
    ConfigKeys::StateColorType codeBackgroundKey;
    ConfigKeys::StateColorType tableLineKey;
    FontManager::Type bodyFont;
    FontManager::Type boldFont;
    FontManager::Type italicFont;
    FontManager::Type codeFont;
    FontManager::Type headingFont;
    float bodyTextHeight;
    float heading1TextHeight;
    float heading2TextHeight;
    float heading3TextHeight;
    float lineSpacing;
    int blockGap;
    int listIndent;
    int tableCellPadding;
    ConfigKeys::ViewportVerticalType viewportKey;
    int viewerSidebarWidth;
    int viewerSidebarRowHeight;
    ConfigKeys::ButtonTextType viewerSidebarButtonKey;
    ConfigKeys::StateColorType viewerSidebarBackgroundKey;
    int viewerOsWindowWidth;
    int viewerOsWindowHeight;
    int tooltipWidth;
    int tooltipMaxHeight;
    int tooltipGap;
    ConfigKeys::StateColorType tooltipOutlineKey;
    float tooltipOutlineWidth;
    ConfigKeys::ButtonTextType tooltipLinkButtonKey;
    int tooltipLinkRowHeight;
    ConfigKeys::StateColorType overlayOutlineKey;
    float overlayOutlineWidth;
    float overlayHoverOutlineWidth;
    int overlayRefreshHz;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

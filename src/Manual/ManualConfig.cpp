/*
  ==============================================================================

    ManualConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ManualConfig.h"

//==============================================================================

const FieldTable<ManualConfig>& ManualConfig::describeFields()
{
    static const FieldTable<ManualConfig> table {
        Fields::member("backgroundKey", &ManualConfig::backgroundKey),
        Fields::member("textKey", &ManualConfig::textKey),
        Fields::member("headingKey", &ManualConfig::headingKey),
        Fields::member("linkKey", &ManualConfig::linkKey),
        Fields::member("codeBackgroundKey", &ManualConfig::codeBackgroundKey),
        Fields::member("tableLineKey", &ManualConfig::tableLineKey),
        Fields::member("bodyFont", &ManualConfig::bodyFont),
        Fields::member("boldFont", &ManualConfig::boldFont),
        Fields::member("italicFont", &ManualConfig::italicFont),
        Fields::member("codeFont", &ManualConfig::codeFont),
        Fields::member("headingFont", &ManualConfig::headingFont),
        Fields::member("bodyTextHeight", &ManualConfig::bodyTextHeight, FieldBounds::nonNegative()),
        Fields::member("heading1TextHeight", &ManualConfig::heading1TextHeight, FieldBounds::nonNegative()),
        Fields::member("heading2TextHeight", &ManualConfig::heading2TextHeight, FieldBounds::nonNegative()),
        Fields::member("heading3TextHeight", &ManualConfig::heading3TextHeight, FieldBounds::nonNegative()),
        Fields::member("lineSpacing", &ManualConfig::lineSpacing, FieldBounds { 1.0, 10.0 }),
        Fields::member("blockGap", &ManualConfig::blockGap, FieldBounds::nonNegative()),
        Fields::member("listIndent", &ManualConfig::listIndent, FieldBounds::nonNegative()),
        Fields::member("tableCellPadding", &ManualConfig::tableCellPadding, FieldBounds::nonNegative()),
        Fields::member("viewportKey", &ManualConfig::viewportKey),
        Fields::member("viewerSidebarWidth", &ManualConfig::viewerSidebarWidth, FieldBounds::nonNegative()),
        Fields::member("viewerSidebarRowHeight", &ManualConfig::viewerSidebarRowHeight, FieldBounds::nonNegative()),
        Fields::member("viewerSidebarButtonKey", &ManualConfig::viewerSidebarButtonKey),
        Fields::member("viewerSidebarBackgroundKey", &ManualConfig::viewerSidebarBackgroundKey),
        Fields::member("viewerOsWindowWidth", &ManualConfig::viewerOsWindowWidth, FieldBounds::nonNegative()),
        Fields::member("viewerOsWindowHeight", &ManualConfig::viewerOsWindowHeight, FieldBounds::nonNegative()),
        Fields::member("tooltipWidth", &ManualConfig::tooltipWidth, FieldBounds::nonNegative()),
        Fields::member("tooltipMaxHeight", &ManualConfig::tooltipMaxHeight, FieldBounds::nonNegative()),
        Fields::member("tooltipGap", &ManualConfig::tooltipGap, FieldBounds::nonNegative()),
        Fields::member("tooltipOutlineKey", &ManualConfig::tooltipOutlineKey),
        Fields::member("tooltipOutlineWidth", &ManualConfig::tooltipOutlineWidth, FieldBounds::nonNegative()),
        Fields::member("tooltipLinkButtonKey", &ManualConfig::tooltipLinkButtonKey),
        Fields::member("tooltipLinkRowHeight", &ManualConfig::tooltipLinkRowHeight, FieldBounds::nonNegative()),
        Fields::member("overlayOutlineKey", &ManualConfig::overlayOutlineKey),
        Fields::member("overlayOutlineWidth", &ManualConfig::overlayOutlineWidth, FieldBounds::nonNegative()),
        Fields::member("overlayHoverOutlineWidth", &ManualConfig::overlayHoverOutlineWidth, FieldBounds::nonNegative()),
        Fields::member("overlayRefreshHz", &ManualConfig::overlayRefreshHz, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ManualConfig::paddingKey),
    };

    return table;
}

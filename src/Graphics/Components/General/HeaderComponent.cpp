/*
  ==============================================================================

    HeaderComponent.cpp
    Created: 27 Jun 2026 9:40:44am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HeaderComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // Phosphor's arrow-square-out, the common "open in new window" symbol (res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconPopOut = 0xE5DE;
}

HeaderComponent::HeaderComponent(const ConfigKeys::HeaderType key)
    : config(ConfigFactory::getInstance().getHeaderConfig(key))
{
    if (config.hasCloseButton())
    {
        closeButton = std::make_unique<ButtonTextComponent>(config.getCloseButtonKey(), "X");
        ManualAnchor::set(*closeButton, ManualAnchors::panelClose);
        addAndMakeVisible(closeButton.get());
        closeButton->onClick = [this]() { if (onClose) onClose(); };
    }
    if (config.hasMinimizeButton())
    {
        minimizeButton = std::make_unique<ButtonTextComponent>(config.getMinimizeButtonKey(), "-");
        ManualAnchor::set(*minimizeButton, ManualAnchors::panelMinimize);
        ManualAnchor::markChrome(*minimizeButton);
        addAndMakeVisible(minimizeButton.get());
        minimizeButton->onClick = [this]() { if (onMinimize) onMinimize(); };
    }
    if (config.hasPresetBrowser())
    {
        presetBrowser = std::make_unique<PresetBrowserComponent>(config.getPresetBrowserKey());
        addAndMakeVisible(presetBrowser.get());
    }
    if (config.hasPopOutButton())
    {
        // Built visible, and hidden by whoever owns it if their content has nothing to open; the
        // effect face and the LFO card declare one.
        popOutButton = std::make_unique<ButtonTextComponent>(config.getPopOutButtonKey(), juce::String::charToString(iconPopOut).toStdString());
        popOutButton->setTitle("Pop Out");
        ManualAnchor::set(*popOutButton, ManualAnchors::panelPopOut);
        addAndMakeVisible(popOutButton.get());
        popOutButton->onClick = [this]() { if (onPopOut) onPopOut(); };
    }
}

void HeaderComponent::mouseDown(const juce::MouseEvent& event)
{
    // Only the right button, and only on the strip itself -- a press on one of its buttons is that
    // button's event and never reaches here.
    if (event.mods.isPopupMenu() && onContextClick)
        onContextClick(event.getPosition());
}

void HeaderComponent::setOpenManualHandler(std::function<void()> handler)
{
    if (presetBrowser != nullptr)
    {
        presetBrowser->onManualButtonClicked = handler;
        presetBrowser->onOpenManual = std::move(handler);
    }
}

void HeaderComponent::setTitle(juce::String title)
{
    titleOverride = std::move(title);
    repaint();
}

void HeaderComponent::setAccessories(const std::vector<juce::Component*>& components, const int width)
{
    for (auto* existing : accessories)
        removeChildComponent(existing);

    accessories.clear();

    for (auto* component : components)
        if (component != nullptr)
        {
            accessories.push_back(component);
            addAndMakeVisible(component);
        }

    // Left at zero when the list is empty, so an emptied strip reserves nothing rather than
    // reserving a width for a count of none.
    accessoryWidth = accessories.empty() ? 0 : width;

    // The reserved width is part of what the title and the bars are held clear of, so a change here
    // moves them too -- the same pair setPopOutButtonVisible() has to run.
    resized();
    repaint();
}

void HeaderComponent::setLeadingAccessory(juce::Component* component, const int width)
{
    if (leadingAccessory != nullptr)
        removeChildComponent(leadingAccessory);

    leadingAccessory = component;
    leadingAccessoryWidth = component != nullptr ? width : 0;

    if (leadingAccessory != nullptr)
        addAndMakeVisible(leadingAccessory);

    resized();
    repaint();
}

void HeaderComponent::setPopOutButtonVisible(const bool shouldBeVisible)
{
    if (! config.hasPopOutButton() || popOutVisible == shouldBeVisible)
        return;

    popOutVisible = shouldBeVisible;
    popOutButton->setVisible(shouldBeVisible);

    // The button's width is part of what the title and the bars are held clear of, so a change here
    // moves them too -- resized() and paint() both have to run again.
    resized();
    repaint();
}

int HeaderComponent::getHeaderHeight() const
{
    return config.getHeight();
}

void HeaderComponent::setFloating(const bool shouldFloat)
{
    floating = shouldFloat;
    repaint();
}

juce::Font HeaderComponent::titleFont() const
{
    // The title font is derived from the header's own height rather than authored in pixels, so a
    // taller header scales its title with it. The ratio is the only authored part: 1.0 means "as
    // tall as the header", which is what this drew before the ratio existed.
    const float titleHeight = static_cast<float>(getHeaderHeight()) * config.getTextHeightRatio();

    if (config.isItalic())
        return FontManager::getInstance().get(FontManager::Header_italic).withHeight(titleHeight).italicised();

    return FontManager::getInstance().get(FontManager::Header).withHeight(titleHeight);
}

juce::String HeaderComponent::titleText() const
{
    return titleOverride.isEmpty() ? config.getName() : titleOverride;
}

int HeaderComponent::getTitleBlockWidth() const
{
    return getTitleBlockWidthFor(titleText());
}

int HeaderComponent::getTitleBlockWidthFor(const juce::String& text) const
{
    // paint()'s divider fills the one column at textTotal + 5, so it ends one pixel past it.
    const int textWidth = (int) juce::TextLayout::getStringWidth(titleFont(), text);
    return textWidth + config.getTextOffset() + 5 + 1;
}

void HeaderComponent::paint (juce::Graphics& g)
{
    const float titleHeight = static_cast<float>(getHeaderHeight()) * config.getTextHeightRatio();
    g.setFont(titleFont());

    const juce::String name = titleText();

    const float textWidth = juce::TextLayout::getStringWidth(g.getCurrentFont(), name);
    const int textTotal = textWidth + config.getTextOffset();
    const int lowerY = getHeight() - 1;
    const int barrierX = textTotal + 5;

    // Top edge, bottom edge, then the vertical rule separating the name from the bars. The
    // barrier's X is derived from the measured text width, so the bars always start just past
    // whatever the name happens to be.
    const auto& outlineMain = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineMainKey());
    g.setColour(ColorManager::getInstance().get(outlineMain.getBase()));
    // Filled rows rather than stroked lines, so each is exactly one pixel and continues the header
    // buttons' 1 px outlines.
    const int line = 1;
    g.fillRect(0, 0, getWidth(), line);
    g.fillRect(0, getHeight() - line, getWidth(), line);

    // A header no wider than its title block, as Audio In's and Audio Out's are, has no room for bars.
    const int reserved = rightReservedWidth();
    const int barsRight = reserved > 0 ? getWidth() - reserved : getWidth() - 1;

    const bool roomForBars = barsRight - (barrierX + 1) > 1;

    // Nothing to separate without bars, and on an endpoint card with a short title it would be a stray line short of the edge.
    if (roomForBars)
        g.fillRect(barrierX, 0, line, getHeight());

    // Note that the floating branch below sets no colour of its own, so it draws in the outline
    // colour just set here.

    if (roomForBars && floating)
    {
        drawHeaderBarsFloating(g, barrierX + 1, getWidth(), lowerY - 1);
    }
    else if (roomForBars) {
        drawHeaderBars(g, barrierX + 1, 1, barsRight, lowerY - 1);
    }

    const auto& text = ConfigFactory::getInstance().getStateColorConfig(config.getTextKey());
    g.setColour(ColorManager::getInstance().get(text.getBase()));
    // The box follows the font rather than carrying its own authored height -- with topLeft
    // justification and no wrapping its height only has to be enough to not crop the glyphs.
    g.drawText(name, juce::Rectangle(config.getTextOffset(), 0, textTotal + 2, juce::roundToInt(titleHeight)),
        juce::Justification::topLeft, false);
}

void HeaderComponent::resized()
{
    const int sz = getHeaderHeight();
    int x = getWidth();
    if (config.hasCloseButton())
    {
        x -= sz;
        closeButton->setBounds(x, 0, sz, sz);
    }
    if (config.hasMinimizeButton())
    {
        x -= sz;
        minimizeButton->setBounds(x, 0, sz, sz);
    }
    if (popOutButtonShowing())
    {
        x -= sz;
        popOutButton->setBounds(x, 0, sz, sz);
    }
    if (config.hasPresetBrowser())
    {
        // Handed the strip's full height deliberately. The browser carries its own margin and insets
        // itself inside this slot, so shrinking the slot here would apply that inset twice.
        const auto& presetConfig = ConfigFactory::getInstance().getPresetBrowserConfig(config.getPresetBrowserKey());
        x -= *presetConfig.getFixedWidth();
        presetBrowser->setBounds(x, 0, *presetConfig.getFixedWidth(), sz);
    }

    // The same right-to-left walk, but the LIST is walked backwards so its first element lands
    // leftmost -- a caller passing { volume, phase, ratio } gets them in that order on screen rather
    // than mirrored.
    for (auto accessory = accessories.rbegin(); accessory != accessories.rend(); ++accessory)
    {
        x -= accessoryWidth;
        (*accessory)->setBounds(x, 0, accessoryWidth, sz);
    }

    if (leadingAccessory != nullptr)
    {
        x -= leadingAccessoryWidth;
        leadingAccessory->setBounds(x, 0, leadingAccessoryWidth, sz);
    }
}

int HeaderComponent::rightReservedWidth() const
{
    // Deliberately wider than the strip resized() actually lays out. resized() places each button
    // and each accessory flush against the next (x -= width, no gap), and that is correct: they are
    // meant to read as one strip. The clearance added per child here is what keeps the title text
    // and the header bars from running into that strip -- so the two methods disagreeing by this
    // amount is the intent, not a drift between them.
    const int sz = getHeaderHeight();
    const int clearance = config.getButtonStripClearance();

    int width = 0;
    if (config.hasCloseButton())    width += sz + clearance;
    if (config.hasMinimizeButton()) width += sz + clearance;
    if (popOutButtonShowing())      width += sz + clearance;
    if (config.hasPresetBrowser())
        width += *ConfigFactory::getInstance().getPresetBrowserConfig(config.getPresetBrowserKey()).getFixedWidth()
               + clearance;

    width += (int) accessories.size() * (accessoryWidth + clearance);

    if (leadingAccessory != nullptr)
        width += leadingAccessoryWidth + clearance;

    return width;
}

void HeaderComponent::drawHeaderBars(juce::Graphics& g, const int x, const int y, const int width, const int height) const
{
    const auto& outlineAccent = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineAccentKey());
    const juce::Colour highlight = ColorManager::getInstance().get(outlineAccent.getBase());

    const juce::ColourGradient grad(highlight.withAlpha(0.3f), x, y,
        highlight.withAlpha(0.05f), x, y + height, false);

    g.setGradientFill(grad);
    g.fillRect(x, y, width, height);

    g.setColour(highlight.withAlpha(0.4f));

    for (int i = 0; i < 5; ++i)
    {
        constexpr float lineThickness = 1.0f;
        const float yOffset = y + (height / 6.0f) * (i + 1);
        const float opacity = 0.25f + 0.15f * std::sin(i * 0.8f);

        g.setOpacity(opacity);
        g.drawLine(x + 2.0f, yOffset, x + width - 2.0f, yOffset, lineThickness);
    }
    g.setOpacity(1.0f);

    // A soft glow down each vertical edge, to stop the gradient ending in a hard line.
    g.setColour(highlight.withAlpha(0.15f));
    g.fillRect(juce::Rectangle<float>(x, y, 3.0f, height));
    g.fillRect(juce::Rectangle<float>(x + width - 3.0f, y, 3.0f, height));
}

void HeaderComponent::drawHeaderBarsFloating(juce::Graphics& g, const int x, const int width, const int height) const
{
    const int reserved = rightReservedWidth();
    const int barsRight = reserved > 0 ? width - reserved : width - 1;
    // One accent line every fourth row, giving an evenly striped fill whose density is fixed
    // rather than scaled to the strip's height.
    for (int i = 1; i < height; i++)
    {
        if (i % 4 == 0) {
            g.drawLine(x, i, barsRight, i, 1);
        }
    }
}

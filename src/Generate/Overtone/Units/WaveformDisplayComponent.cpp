/*
  ==============================================================================

    WaveformDisplayComponent.cpp
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplayComponent.h"

#include <vector>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // Phosphor (regular) codepoints for the three view buttons, in ViewType order (see res/Fonts/Icon.otf).
    constexpr std::array<juce::juce_wchar, 3> viewIcons { 0xEA9A, 0xE802, 0xE150 };

    // Leaf ids for the Scale dropdown. Stable strings rather than positional indices, so reordering
    // the entries cannot reassign what one does.
    const juce::String scaleNormalisedId = "scale.normalised";
    const juce::String scaleAbsoluteId   = "scale.absolute";

    // Prefix for the Time leaves, whose ids are built from their own values -- see timeLeafId().
    const juce::String timeIdPrefix = "time.";
}

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
WaveformDisplayComponent::WaveformDisplayComponent(const ConfigKeys::WaveformDisplayType key,
                                                   ParameterRegistry& registryReference,
                                                   DomainStateRegistry& domainStateReference,
                                                   DomainStateWatcher& watcherReference,
                                                   const AudioTap& tapReference,
                                                   const int generatorIndex)
    : PanelComponent(ConfigFactory::getInstance().getWaveformDisplayConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getWaveformDisplayConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      generator(generatorIndex),
      watcher(watcherReference),
      tap(tapReference)
{
    ManualAnchor::set(*this, ManualAnchors::waveform);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Waveform");

    // Added first, so the bar and its label stay in front of it.
    currentView = std::make_unique<WaveformComputedViewComponent>(config.getComputedViewKey(),
                                                                  registry, domainState, watcher, generator);
    addAndMakeVisible(*currentView);

    for (size_t index = 0; index < viewButtons.size(); ++index)
    {
        const auto type = (ViewType) index;

        viewButtons[index] = std::make_unique<ButtonIconComponent>(config.getViewButtonKey(),
                                                                   juce::String::charToString(viewIcons[index]));
        viewButtons[index]->onClick = [this, type] { switchToView(type); };
        viewButtons[index]->setTitle(std::array<const char*, 3> { "Computed", "Measured", "Spectrum" }[index]);
        ManualAnchor::set(*viewButtons[index], std::array { ManualAnchors::waveformViewComputed, ManualAnchors::waveformViewMeasured, ManualAnchors::waveformViewSpectrum }[index]);
        addAndMakeVisible(*viewButtons[index]);
    }

    scaleMenu = std::make_unique<MenuDropdownComponent>(
        config.getMenuKey(),
        std::vector<MenuNode> { { "Normalised", scaleNormalisedId }, { "Absolute", scaleAbsoluteId } },
        scaleNormalisedId);
    scaleMenu->onSelect = [this](const juce::String& id)
    {
        setScaleMode(id == scaleAbsoluteId ? ScaleMode::Absolute : ScaleMode::Normalised);
    };
    scaleMenu->setTitle("Scale");
    ManualAnchor::set(*scaleMenu, ManualAnchors::waveformScale);

    std::vector<MenuNode> timeNodes;

    for (const double milliseconds : config.getTimeOptionsMilliseconds())
        timeNodes.push_back({ juce::String(milliseconds, 0) + " ms", timeLeafId(milliseconds) });

    timeMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), std::move(timeNodes));
    timeMenu->setTitle("Time");
    ManualAnchor::set(*timeMenu, ManualAnchors::waveformTime);
    timeMenu->onSelect = [this](const juce::String& id)
    {
        if (id.startsWith(timeIdPrefix))
            currentView->setWindowMilliseconds(id.substring(timeIdPrefix.length()).getDoubleValue());
    };

    scaleCaption = std::make_unique<TextLabelStaticComponent>(config.getCaptionKey(), "Scale");
    timeCaption = std::make_unique<TextLabelStaticComponent>(config.getCaptionKey(), "Time");

    addAndMakeVisible(*scaleCaption);
    addAndMakeVisible(*scaleMenu);
    addAndMakeVisible(*timeCaption);
    addAndMakeVisible(*timeMenu);

    refreshControls();
}

void WaveformDisplayComponent::refreshControls()
{
    for (size_t index = 0; index < viewButtons.size(); ++index)
        viewButtons[index]->setToggleState((ViewType) index == viewType, juce::dontSendNotification);

    // Asked of the view rather than switched on its type, which is what lets a view be added without
    // this method learning anything about it.
    const bool hasScale = currentView->supportsScaleModes();
    const bool hasTime = currentView->supportsTimeBase();

    if (hasScale)
        scaleMenu->setSelectedId(getScaleMode() == ScaleMode::Absolute ? scaleAbsoluteId : scaleNormalisedId);

    if (hasTime)
        timeMenu->setSelectedId(timeLeafId(currentView->getWindowMilliseconds()));

    // Shows only the options the view supports, as well as laying the bar out.
    resized();
}

WaveformDisplayComponent::ScaleMode WaveformDisplayComponent::getScaleMode() const
{
    // No cast and no fallback: a view that has no scale mode answers Normalised from the base's own
    // default, and the Scale dropdown is hidden for it.
    return currentView->getScaleMode();
}

void WaveformDisplayComponent::setScaleMode(const ScaleMode mode)
{
    currentView->setScaleMode(mode);
}

void WaveformDisplayComponent::refreshCurrentView()
{
    currentView->refreshNow();
}

void WaveformDisplayComponent::switchToView(const ViewType type)
{
    if (viewType == type && currentView != nullptr)
        return;

    viewType = type;

    // Destroyed before the replacement is built rather than after, so two views never hold the same
    // resources at once -- the computed view's watches in particular are keyed on `this`, and a
    // second registration would tick twice before the first was torn down.
    currentView.reset();

    if (type == ViewType::Measured)
        currentView = std::make_unique<WaveformMeasuredViewComponent>(config.getMeasuredViewKey(), tap);
    else if (type == ViewType::Spectrum)
        currentView = std::make_unique<SpectrumMeasuredViewComponent>(config.getSpectrumViewKey(), tap);
    else
        currentView = std::make_unique<WaveformComputedViewComponent>(config.getComputedViewKey(),
                                                                      registry, domainState, watcher, generator);

    // Index 0 puts it behind every existing child, which is what keeps the bar and the label painted
    // over the picture. addAndMakeVisible() alone would put it in front of both.
    addAndMakeVisible(*currentView, 0);

    // The new view may answer the capability queries differently, and refreshControls() lays the
    // block out again, so the new view is not left at zero size; the label has changed, so it repaints.
    refreshControls();
    repaint();
}

juce::String WaveformDisplayComponent::timeLeafId(const double milliseconds)
{
    // Derived from the value rather than from the row's position, so the option list can be
    // reordered or extended without any id meaning something different afterwards.
    return timeIdPrefix + juce::String(milliseconds);
}

void WaveformDisplayComponent::resized()
{
    // The bar runs along the BORDER box's top rather than the content box's, so it sits inside the
    // padding band; the padding keeps a full-amplitude peak from being clipped, and the bar is not
    // part of the trace.
    const auto border = getBorderBounds();
    const int size = config.getViewButtonSize();
    const int gap = config.getControlGap();

    auto bar = border.withHeight(size);

    const bool hasScale = currentView->supportsScaleModes();
    const bool hasTime = currentView->supportsTimeBase();

    // Right to left, so the last view button sits in the corner; the three touch, read as one group.
    for (auto it = viewButtons.rbegin(); it != viewButtons.rend(); ++it)
        (*it)->setBounds(bar.removeFromRight(size));

    bar.removeFromRight(gap);

    if (hasTime)
    {
        // A caption touches the dropdown it names.
        timeMenu->setBounds(bar.removeFromRight(config.getTimeMenuWidth()));
        timeCaption->setBounds(bar.removeFromRight(config.getTimeCaptionWidth()));
        bar.removeFromRight(gap);
    }

    if (hasScale)
    {
        scaleMenu->setBounds(bar.removeFromRight(config.getScaleMenuWidth()));
        scaleCaption->setBounds(bar.removeFromRight(config.getScaleCaptionWidth()));
        bar.removeFromRight(gap);
    }

    // The full bar height, so the name centres level with the captions.
    const auto font = FontManager::getInstance().get(config.getLabelFont())
                          .withHeight(resolveTextHeight((float) config.getLabelHeight()));
    const int nameWidth = juce::GlyphArrangement::getStringWidthInt(font, currentView->getDisplayName());

    labelBox = bar.withWidth(juce::jmin(bar.getWidth(), nameWidth + 2 * config.getLabelInset()));
    labelArea = labelBox.withTrimmedLeft(config.getLabelInset());

    // The view gets the content box below the bar, so no trace or gridline passes behind the view
    // name or the buttons. Starting below getContentTop() as well is a no-op while this panel is
    // headerless -- it is here so giving it a header later cannot quietly put the view behind one.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop(), border.getY() + size));
    currentView->setBounds(content);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide children still sitting at y = 0.
    PanelComponent::resized();

    // After the panel's pass, which re-shows a child it once hid itself whatever this block wants.
    scaleCaption->setVisible(hasScale);
    scaleMenu->setVisible(hasScale);
    timeCaption->setVisible(hasTime);
    timeMenu->setVisible(hasTime);
}

void WaveformDisplayComponent::paint(juce::Graphics& g)
{
    PanelComponent::paint(g);

    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    // The dropdowns' own fill, outline and rounding, so the bar reads as one row of controls.
    const auto& menu = factory.getMenuDropdownConfig(config.getMenuKey());
    const auto fill = colours.get(factory.getStateColorConfig(menu.getBackgroundKey()).getBase());
    const auto outline = colours.get(factory.getStateColorConfig(menu.getOutlineKey()).getBase());

    std::vector<juce::Rectangle<int>> boxes { labelBox };

    if (scaleCaption->isVisible())
        boxes.push_back(scaleCaption->getBounds());

    if (timeCaption->isVisible())
        boxes.push_back(timeCaption->getBounds());

    for (const auto& box : boxes)
    {
        const auto area = box.toFloat().reduced(menu.getOutlineWidth() * 0.5f);

        g.setColour(fill);
        g.fillRoundedRectangle(area, menu.getOutlineRounding());
        g.setColour(outline);
        g.drawRoundedRectangle(area, menu.getOutlineRounding(), menu.getOutlineWidth());
    }

    const auto& panel = factory.getPanelConfig(config.getPanelKey());
    const auto border = getBorderBounds().toFloat();
    const float lineY = border.getY() + (float) config.getViewButtonSize() - panel.getOutlineWidth() * 0.5f;

    g.setColour(colours.get(factory.getStateColorConfig(panel.getOutlineMainKey()).getBase()));
    g.drawLine(border.getX(), lineY, border.getRight(), lineY, panel.getOutlineWidth());
}

void WaveformDisplayComponent::paintOverChildren(juce::Graphics& g)
{
    // Painted by the block rather than as a child label, into the box resized() sized to the name.

    g.setFont(FontManager::getInstance().get(config.getLabelFont())
                  .withHeight(resolveTextHeight((float) config.getLabelHeight())));

    const auto& labelRole = ConfigFactory::getInstance().getStateColorConfig(config.getLabelKey());
    g.setColour(ColorManager::getInstance().get(labelRole.getBase()));

    g.drawText(currentView->getDisplayName(), labelArea, juce::Justification::centredLeft, false);
}

/*
  ==============================================================================

    WaveformDisplayComponent.cpp
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplayComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Phosphor (regular) private-use-area codepoint: a downward caret, the same family the preset
    // browser's back/forward arrows come from (see res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconCaretDown = 0xE136;

    // Leaf ids for the options menu. Stable strings rather than positional indices, because an index
    // means nothing once a second group is added above this one and every row moves.
    const juce::String scaleNormalisedId = "scale.normalised";
    const juce::String scaleAbsoluteId   = "scale.absolute";
    const juce::String viewComputedId    = "view.computed";
    const juce::String viewMeasuredId    = "view.measured";
    const juce::String viewSpectrumId    = "view.spectrum";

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
                                                   const AudioTap& tapReference)
    : PanelComponent(ConfigFactory::getInstance().getWaveformDisplayConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getWaveformDisplayConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference),
      tap(tapReference)
{
    // Added first, so everything below paints over it. The button in particular sits in the padding
    // band, which overlaps the content box this view fills, and JUCE paints children in the order
    // they were added.
    currentView = std::make_unique<WaveformComputedViewComponent>(config.getComputedViewKey(),
                                                                  registry, domainState, watcher);
    addAndMakeVisible(*currentView);

    optionsButton = std::make_unique<ButtonIconComponent>(config.getOptionsButtonKey(),
                                                          juce::String::charToString(iconCaretDown));
    optionsButton->onClick = [this] { toggleOptionsMenu(); };
    addAndMakeVisible(*optionsButton);

    optionsMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuKey()));

    // The list reports the outside click and the owner decides what to do with it, so a list whose
    // owner assigns nothing here stays open until a row is chosen.
    optionsMenu->onDismiss = [this] { optionsMenu->hide(); };

    refreshMenuNodes();
}

void WaveformDisplayComponent::refreshMenuNodes()
{
    optionsMenu->setNodes(buildMenuNodes(), [this](const juce::String& id, bool)
    {
        // Ids rather than row positions, so adding a group above another cannot silently reassign
        // what a row does. An unrecognised id is ignored rather than defaulted: a menu gaining an
        // entry nobody wired up should do nothing, not change the picture.
        if (id == viewComputedId)
            switchToView(ViewType::Computed);
        else if (id == viewMeasuredId)
            switchToView(ViewType::Measured);
        else if (id == viewSpectrumId)
            switchToView(ViewType::Spectrum);
        else if (id == scaleNormalisedId)
            setScaleMode(ScaleMode::Normalised);
        else if (id == scaleAbsoluteId)
            setScaleMode(ScaleMode::Absolute);
        else if (id.startsWith(timeIdPrefix))
            currentView->setWindowMilliseconds(id.substring(timeIdPrefix.length()).getDoubleValue());

        optionsMenu->hide();
    });
}

WaveformDisplayComponent::ScaleMode WaveformDisplayComponent::getScaleMode() const
{
    // No cast and no fallback: a view that has no scale mode answers Normalised from the base's own
    // default, and the menu never offers it a Scale folder to contradict.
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
                                                                      registry, domainState, watcher);

    // Index 0 puts it behind every existing child, which is what keeps the options button and the
    // label painted over the picture. addAndMakeVisible() alone would put it in front of both.
    addAndMakeVisible(*currentView, 0);

    // Laid out immediately: a view built between resizes would otherwise sit at zero size until the
    // next one, which for a block nobody is resizing means until the window moves.
    resized();

    // The new view may answer the capability queries differently, so the menu is rebuilt rather than
    // patched -- and the label has changed, so the block repaints.
    refreshMenuNodes();
    repaint();
}

juce::String WaveformDisplayComponent::timeLeafId(const double milliseconds)
{
    // Derived from the value rather than from the row's position, so the option list can be
    // reordered or extended without any id meaning something different afterwards.
    return timeIdPrefix + juce::String(milliseconds);
}

std::vector<MenuNode> WaveformDisplayComponent::buildMenuNodes() const
{
    std::vector<MenuNode> nodes;

    MenuNode view;
    view.label = "View";
    view.children = {
        { "Computed", viewComputedId },
        { "Measured", viewMeasuredId },
        { "Spectrum", viewSpectrumId }
    };

    nodes.push_back(view);

    // Asked of the view rather than switched on its type, which is what lets a view be added without
    // this method learning anything about it.
    if (currentView->supportsScaleModes())
    {
        MenuNode scale;
        scale.label = "Scale";
        scale.children = {
            { "Normalised", scaleNormalisedId },
            { "Absolute",   scaleAbsoluteId   }
        };

        nodes.push_back(scale);
    }

    if (currentView->supportsTimeBase())
    {
        MenuNode time;
        time.label = "Time";

        for (const double milliseconds : config.getTimeOptionsMilliseconds())
            time.children.push_back({ juce::String(milliseconds, 0) + " ms", timeLeafId(milliseconds) });

        nodes.push_back(time);
    }

    return nodes;
}

void WaveformDisplayComponent::toggleOptionsMenu()
{
    if (optionsMenu->isShowing())
    {
        optionsMenu->hide();
        return;
    }

    // Pushed on every open rather than kept in sync from every writer: this is the one moment the
    // list needs it, so no path can change the state without the next opening showing the tick
    // against the right row.
    //
    // One id for the whole list, because MenuListComponent tracks a single selection -- so the tick
    // goes on the row the user is most likely to be checking, which is the view's own time base when
    // it has one and the view itself otherwise.
    if (currentView->supportsTimeBase())
        optionsMenu->setSelectedId(timeLeafId(currentView->getWindowMilliseconds()));
    else if (currentView->supportsScaleModes())
        optionsMenu->setSelectedId(getScaleMode() == ScaleMode::Absolute ? scaleAbsoluteId : scaleNormalisedId);

    // Anchored on the BUTTON rather than on this block, so the list opens beneath the thing that was
    // clicked. showFor() handles reparenting onto the top-level component, positioning and
    // outside-click dismissal -- and refuses outright when the anchor has no parent, which is the
    // state during construction and in the headless screenshot harness.
    optionsMenu->showFor(*optionsButton, optionsButton->getLocalBounds());
}

void WaveformDisplayComponent::resized()
{
    // Top-right, and against the BORDER box rather than the content box -- so it sits inside the
    // padding band, held off the frame only by its own margin. The padding is there to keep a
    // full-amplitude peak from being clipped, and the button is not part of the trace, so there is
    // nothing for it to be held clear of.
    const auto border = getBorderBounds();
    const int size = config.getOptionsButtonSize();
    optionsButton->setBounds(border.getRight() - size, border.getY(), size, size);

    // The view gets the content box, which is what makes the padding band keep a full-amplitude peak
    // stroked whole instead of sliced in half by the border. Starting below getContentTop() is a
    // no-op while this panel is headerless -- it is here so giving it a header later cannot quietly
    // put the view behind one.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));
    currentView->setBounds(content);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide children still sitting at y = 0.
    PanelComponent::resized();
}

void WaveformDisplayComponent::paintOverChildren(juce::Graphics& g)
{
    // Drawn by the block rather than as a child label component: the view fills the whole content
    // box, so a sibling label would either have to be kept in front of it by add order or steal a
    // strip of the picture. Painting here costs no layout and no child.
    //
    // **paintOverChildren() and not paint()** -- JUCE runs a parent's paint() before its children,
    // so a label drawn there would be covered by the trace. This hook is the parent's equivalent of
    // the position the options button holds by being the last child added.
    const auto border = getBorderBounds();

    // Top-left against the border box, mirroring the options button at top-right, so the two pieces
    // of chrome sit in the same padding band on opposite sides.
    const auto labelArea = juce::Rectangle<int>(border.getX(), border.getY(),
                                                border.getWidth() - config.getOptionsButtonSize(),
                                                config.getLabelHeight());

    g.setFont(FontManager::getInstance().get(config.getLabelFont())
                  .withHeight(resolveTextHeight((float) config.getLabelHeight())));

    const auto& labelRole = ConfigFactory::getInstance().getStateColorConfig(config.getLabelKey());
    g.setColour(ColorManager::getInstance().get(labelRole.getBase()));

    g.drawText(currentView->getDisplayName(), labelArea, juce::Justification::centredLeft, false);
}

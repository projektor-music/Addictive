/*
  ==============================================================================

    ManualViewerComponent.cpp
    Created: 4 Oct 2026 10:36:08pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualViewerComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"

//==============================================================================

ManualViewerComponent::ManualViewerComponent(ConfigKeys::ManualType key, ManualLibrary& libraryToShow,
                                             ManualLevel levelToShow, juce::String scopeToShow)
    : config(ConfigFactory::getInstance().getManualConfig(key)), library(libraryToShow), level(levelToShow),
      scope(std::move(scopeToShow))
{
    // Reading the full manual is never intercepted by manual mode.
    ManualAnchor::markChrome(*this);

    detachButton = std::make_unique<ButtonTextComponent>(config.getViewerDetachButtonKey(), "Detach");

    // Marked on its own, because a floating host moves it out of this component into its title bar.
    ManualAnchor::markChrome(*detachButton);
    detachButton->onClick = [this]
    {
        if (onDetachToggled)
            onDetachToggled();
    };
    addAndMakeVisible(*detachButton);

    sidebarViewport = std::make_unique<ViewportVerticalComponent>(config.getViewportKey());
    sidebarViewport->setViewedComponent(&sidebarHolder, false);
    addAndMakeVisible(*sidebarViewport);

    document = std::make_unique<ManualDocumentComponent>(key, library);
    document->onLinkClicked = [this](const juce::String& anchor)
    {
        // A link out of the scope widens the view to the whole manual rather than doing nothing.
        if (! document->getAnchorY(anchor).has_value() && scope.isNotEmpty())
            setScope({});
        scrollToAnchor(anchor);
    };

    documentViewport = std::make_unique<ViewportVerticalComponent>(config.getViewportKey());
    documentViewport->setViewedComponent(document.get(), false);
    addAndMakeVisible(*documentViewport);

    library.addChangeListener(this);
    rebuild();
}

ManualViewerComponent::~ManualViewerComponent()
{
    library.removeChangeListener(this);
}

void ManualViewerComponent::scrollToAnchor(const juce::String& anchor)
{
    // Before the first layout the document has no width, so its anchors are not where they will be.
    if (documentViewport->getWidth() <= 0)
    {
        pendingAnchor = anchor;
        return;
    }

    if (const auto y = document->getAnchorY(anchor))
        documentViewport->setViewPosition(0, *y);
}

void ManualViewerComponent::setLevel(ManualLevel newLevel)
{
    if (newLevel == level)
        return;

    const auto anchor = overviewAtTopOfView();
    level = newLevel;
    rebuild();

    if (anchor.isNotEmpty())
        scrollToAnchor(anchor);
}

void ManualViewerComponent::setScope(const juce::String& newScope)
{
    if (newScope == scope)
        return;

    scope = newScope;
    rebuild();
    documentViewport->setViewPosition(0, 0);
}

void ManualViewerComponent::setDetached(bool isDetached)
{
    detached = isDetached;
    detachButton->setLabel(detached ? "Attach" : "Detach");
    resized();
    repaint();
}

int ManualViewerComponent::stripHeight() const
{
    return detached ? config.getViewerHeaderHeight() : 0;
}

void ManualViewerComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto area = getLocalBounds();

    g.setColour(factory.getStateColorConfig(config.getViewerHeaderBackgroundKey()).getColor(std::nullopt));
    g.fillRect(area.removeFromTop(stripHeight()));

    g.setColour(factory.getStateColorConfig(config.getViewerSidebarBackgroundKey()).getColor(std::nullopt));
    g.fillRect(area.removeFromLeft(config.getViewerSidebarWidth()));
}

void ManualViewerComponent::resized()
{
    auto area = getLocalBounds();

    auto header = area.removeFromTop(stripHeight());
    if (detached)
        detachButton->setBounds(header.removeFromRight(config.getViewerDetachButtonWidth()));

    sidebarViewport->setBounds(area.removeFromLeft(config.getViewerSidebarWidth()));
    documentViewport->setBounds(area);

    const auto rowHeight = config.getViewerSidebarRowHeight();
    sidebarViewport->layOutContent(static_cast<int>(sidebarRows.size()) * rowHeight);

    for (size_t i = 0; i < sidebarRows.size(); ++i)
    {
        // Each depth step below the scope's own file insets the row by listIndent.
        const auto inset = sidebarDepths[i] * config.getListIndent();
        sidebarRows[i]->setBounds(inset, static_cast<int>(i) * rowHeight,
                                  juce::jmax(0, sidebarHolder.getWidth() - inset), rowHeight);
    }

    documentViewport->layOutContent(document->getHeightForWidth(documentViewport->getWidth()));

    if (pendingAnchor.isNotEmpty() && documentViewport->getWidth() > 0)
    {
        const auto anchor = pendingAnchor;
        pendingAnchor.clear();
        scrollToAnchor(anchor);
    }
}

void ManualViewerComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    const auto anchor = overviewAtTopOfView();
    rebuild();

    if (anchor.isNotEmpty())
        scrollToAnchor(anchor);
}

void ManualViewerComponent::rebuild()
{
    sidebarRows.clear();
    shownOverviews.clear();
    sidebarDepths.clear();

    const auto scoped = library.chaptersUnder(scope);
    const int baseDepth = scoped.empty() ? 0 : scoped.front()->depth;

    for (const auto* chapter : scoped)
    {
        auto row = std::make_unique<ButtonTextComponent>(config.getViewerSidebarButtonKey(),
                                                         chapter->overview.title.toStdString());
        const auto anchor = chapter->overview.anchor;
        row->onClick = [this, anchor] { scrollToAnchor(anchor); };
        sidebarHolder.addAndMakeVisible(*row);
        sidebarRows.push_back(std::move(row));
        shownOverviews.push_back(anchor);
        sidebarDepths.push_back(chapter->depth - baseDepth);
    }

    document->setBlocks(ManualLibrary::renderChapters(scoped, level));
    resized();
    repaint();
}

juce::String ManualViewerComponent::overviewAtTopOfView() const
{
    const auto viewTop = documentViewport->getViewPositionY();
    juce::String best;
    int bestY = -1;

    for (const auto& anchor : shownOverviews)
    {
        if (const auto y = document->getAnchorY(anchor); y.has_value() && *y <= viewTop && *y > bestY)
        {
            bestY = *y;
            best = anchor;
        }
    }
    return best;
}

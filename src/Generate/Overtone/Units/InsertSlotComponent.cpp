/*
  ==============================================================================

    InsertSlotComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "InsertSlotComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

namespace
{
    /** How many columns the face is divided into. Three targets, three columns, one number. */
    constexpr int columnCount = HarmonicChainState::targetCount;

    /** How often the occupant and toggle watches are polled, as a divisor of the watcher's rate. */
    constexpr int watchRateDivisor = 4;

    // Leaf ids for the move menu. Stable strings rather than positional indices, for the same reason
    // the waveform display's menu uses them: an index is silently wrong the moment a row is added.
    const juce::String moveLeftId = "moveLeft";
    const juce::String moveRightId = "moveRight";

    /**
        What each target's column is labelled.

        Three letters because the column is roughly a third of a ~175px slot and drawText clips with
        an ellipsis rather than shrinking -- the same constraint that made the locked slot's labels
        "PHASE / RANDOM / COUNT".
    */
    const std::array<juce::String, columnCount> targetLabels { "VOL", "PHS", "RAT" };

    /** Target `index` as the chain names it. */
    HarmonicChainState::Target targetAt(const int index)
    {
        switch (index)
        {
            case 0:  return HarmonicChainState::Target::Volume;
            case 1:  return HarmonicChainState::Target::Phase;
            default: return HarmonicChainState::Target::Ratio;
        }
    }

    /** The ID of `block`'s depth parameter for target `index`. */
    juce::String depthParameterID(const int block, const int index)
    {
        switch (index)
        {
            case 0:  return ParameterConfigs::insertDepthVolumeID(block);
            case 1:  return ParameterConfigs::insertDepthPhaseID(block);
            default: return ParameterConfigs::insertDepthRatioID(block);
        }
    }
}

// The base class is constructed before any member of this one, so the panel key has to come from its
// own factory lookup rather than from `config` -- that reference does not exist yet at the point
// PanelComponent's constructor runs. Both lookups resolve the same entry.
InsertSlotComponent::InsertSlotComponent(const ConfigKeys::InsertSlotType key,
                                         const int blockIndex,
                                         HarmonicChainState& chainReference,
                                         ParameterRegistry& registryReference,
                                         DomainStateRegistry& domainStateReference,
                                         DomainStateWatcher& watcherReference,
                                         const InsertLibrary& libraryReference,
                                         FloatingLayerComponent* floatingLayer)
    : PanelComponent(ConfigFactory::getInstance().getInsertSlotConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getInsertSlotConfig(key)),
      block(blockIndex),
      chain(chainReference),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference),
      library(libraryReference),
      layer(floatingLayer)
{
    occupantHandle = domainState.resolve(DomainStateConfigs::chainOccupantID);
    targetEnableHandle = domainState.resolve(DomainStateConfigs::chainTargetEnableID);

    picker = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));

    moveMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));

    // Rewires what PanelComponent's constructor just set. Its close() detaches the panel and calls
    // delete on itself under a non-editor parent, which would destroy this slot rather than empty
    // it -- so this assignment is load-bearing, not tidying.
    if (auto* strip = getHeader())
    {
        strip->onClose = [this] { chain.remove(block); rebuildFace(); };
        strip->onContextClick = [this](juce::Point<int>) { openMoveMenu(); };
        strip->onPopOut = [this] { openExpandedEditor(); };
    }

    rebuildFace();

    // Both entries are watched, because both change from outside this slot: a preset load rewrites
    // either, and the occupant is also what another view of the same block would change.
    watcher.watch(this, occupantHandle, watchRateDivisor, [this]
    {
        if (chain.getOccupant(block) != occupant)
            rebuildFace();
    });

    watcher.watch(this, targetEnableHandle, watchRateDivisor, [this] { refreshTogglesFromState(); });
}

InsertSlotComponent::~InsertSlotComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so a
    // watch left registered would call back into freed memory.
    watcher.unwatchAll(this);
}

void InsertSlotComponent::rebuildFace()
{
    // Before the occupant is overwritten, so a still-open editor belongs to the effect being
    // replaced rather than to the one arriving. An editor for an effect that is no longer here is
    // a control surface for nothing.
    if (chain.getOccupant(block) != occupant)
        closeExpandedEditor();

    occupant = chain.getOccupant(block);
    description = library.describe(occupant);

    for (int index = 0; index < columnCount; ++index)
    {
        toggles[(size_t) index].reset();
        depths[(size_t) index].reset();
    }

    // An empty slot has NO children at all, header included. That is what makes the dummy a drawing
    // rather than a state some control has to be put into, and it is why a click anywhere on an
    // empty slot reaches this component's own mouseUp().
    auto* strip = getHeader();

    if (strip != nullptr)
        strip->setVisible(! isEmpty());

    if (! isEmpty())
    {
        if (strip != nullptr)
        {
            strip->setTitle(description.name);

            // The layer is the other half of the condition: an effect that HAS an editor still gets
            // no button in a context with nowhere to open one.
            strip->setPopOutButtonVisible(description.hasExpandedEditor && layer != nullptr);
        }

        auto& apvts = registry.getAudioProcessorValueTreeState();

        for (int index = 0; index < columnCount; ++index)
        {
            if (! supportsTarget(index))
                continue;

            auto* parameter = apvts.getParameter(depthParameterID(block, index));

            // Dereferenced immediately, so a missing parameter is a build-time mistake that fails
            // here rather than a column drawn wired to nothing.
            jassert(parameter != nullptr);

            auto toggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(),
                                                                targetLabels[(size_t) index].toStdString());

            const auto target = targetAt(index);

            toggle->onToggle = [this, target](const bool on) { chain.setTargetEnabled(block, target, on); };

            // No tempo passed: a depth is a percentage, so a typed note value is refused by the
            // parser whatever the tempo says.
            auto depth = std::make_unique<TextLabelDraggableComponent>(config.getDepthKey(), *parameter);

            addAndMakeVisible(toggle.get());
            addAndMakeVisible(depth.get());

            toggles[(size_t) index] = std::move(toggle);
            depths[(size_t) index] = std::move(depth);
        }

        refreshTogglesFromState();
    }

    resized();
    repaint();
}

void InsertSlotComponent::refreshTogglesFromState()
{
    for (int index = 0; index < columnCount; ++index)
        if (auto* toggle = toggles[(size_t) index].get())
            toggle->setToggleState(chain.isTargetEnabled(block, targetAt(index)),
                                   juce::dontSendNotification);
}

void InsertSlotComponent::openPicker()
{
    if (picker->isShowing())
    {
        picker->hide();
        return;
    }

    const auto types = library.availableTypes();

    std::vector<MenuNode> nodes;

    for (const int type : types)
    {
        MenuNode node;

        node.label = library.describe(type).name;
        node.id = juce::String(type);

        nodes.push_back(node);
    }

    picker->setNodes(nodes, [this](const juce::String& id, bool)
    {
        // The id is the occupant value itself rather than a positional index, so a library that
        // gains or reorders types cannot silently place a different effect than the row named.
        chain.place(block, id.getIntValue());
        picker->hide();
        rebuildFace();
    });

    // Anchored on the SQUARE rather than on the slot. Anchored on the slot the list opened flush
    // with the slot's top edge at the slot's width, which is the geometry of a header expanding
    // rather than a menu appearing. An anchor's width is only a FLOOR on the column width -- see
    // MenuListComponent::showFor() -- so the narrow anchor costs the rows nothing.
    picker->showFor(*this, getDummyBounds());
}

void InsertSlotComponent::openMoveMenu()
{
    if (moveMenu->isShowing())
    {
        moveMenu->hide();
        return;
    }

    // LEFT on screen is LATER in signal order, because the chain runs right to left -- so moving
    // left raises the position index. Getting this backwards is the single easiest mistake here,
    // and it would be invisible on screen until someone listened to the result.
    moveMenu->setNodes({ { "Move left", moveLeftId }, { "Move right", moveRightId } },
                       [this](const juce::String& id, bool)
    {
        const int position = chain.getPositionOfBlock(block);

        // Out-of-range moves are ignored by the chain rather than clamped, so an end-of-chain move
        // is a no-op rather than a wrap -- which is what the menu's always-present entries rely on.
        if (id == moveLeftId)
            chain.moveBlockToPosition(block, position + 1);
        else if (id == moveRightId)
            chain.moveBlockToPosition(block, position - 1);

        moveMenu->hide();
    });

    if (auto* strip = getHeader())
        moveMenu->showFor(*strip, strip->getLocalBounds());
}

void InsertSlotComponent::openExpandedEditor()
{
    if (layer == nullptr)
        return;

    // Asked of the layer rather than remembered here. The slot keeps no window pointer, so there is
    // nothing to invalidate when its face is rebuilt or when the user closes the window behind its
    // back -- and pressing pop-out twice raises the one editor instead of spawning a second.
    if (const auto existing = layer->findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
    {
        layer->bringToFront(existing);
        return;
    }

    auto editor = library.createEditor(occupant, domainState, watcher, block);

    // Null exactly when the type declares no expanded editor, which is also when the button that
    // called this is hidden -- so this is a guard against the two disagreeing, not a normal path.
    if (editor == nullptr)
        return;

    layer->open(std::move(editor), description.name, this);
}

void InsertSlotComponent::closeExpandedEditor()
{
    if (layer == nullptr)
        return;

    if (const auto existing = layer->findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
        layer->requestClose(existing);
}

void InsertSlotComponent::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);

    if (isEmpty())
        openPicker();
}

void InsertSlotComponent::paint(juce::Graphics& g)
{
    // The panel is NOT painted when empty. An empty slot's object is the square; drawing the slot's
    // own background and outline around it would be a box inside a box, and the slot's rectangle is
    // meant to be an invisible positioning box rather than a thing.
    if (isEmpty())
    {
        paintDummy(g);
        return;
    }

    PanelComponent::paint(g);

    const auto content = contentBand();

    for (int index = 0; index < columnCount; ++index)
        if (! supportsTarget(index))
            paintDisabledTarget(g, columnAt(content, index), index);
}

void InsertSlotComponent::paintDummy(juce::Graphics& g) const
{
    const auto& dummy = ConfigFactory::getInstance().getStateColorConfig(config.getDummyKey());
    g.setColour(ColorManager::getInstance().get(dummy.getBase()));

    const auto square = getDummyBounds();

    g.drawRect(square, 1);

    const auto centre = square.getCentre();
    const int arm = config.getDummyPlusSize() / 2;

    g.drawLine((float) (centre.x - arm), (float) centre.y, (float) (centre.x + arm), (float) centre.y, 1.0f);
    g.drawLine((float) centre.x, (float) (centre.y - arm), (float) centre.x, (float) (centre.y + arm), 1.0f);
}

void InsertSlotComponent::paintDisabledTarget(juce::Graphics& g, const juce::Rectangle<int> column,
                                              const int index) const
{
    const auto& disabled = ConfigFactory::getInstance().getStateColorConfig(config.getDisabledKey());
    g.setColour(ColorManager::getInstance().get(disabled.getBase()));

    const auto& toggleConfig = ConfigFactory::getInstance().getButtonTextConfig(config.getToggleKey());
    g.setFont(FontManager::getInstance().get(toggleConfig.getFont())
                                        .withHeight((float) toggleConfig.getTextHeight()));

    // Drawn in the row the toggle would have occupied, so an unsupported target reads as the same
    // column with its control missing rather than as a differently laid out column.
    auto row = column;
    row.reduce(0, juce::jmax(0, (row.getHeight() - config.getToggleHeight() - config.getDepthHeight()) / 2));

    g.drawText(targetLabels[(size_t) index], row.removeFromTop(config.getToggleHeight()),
               juce::Justification::centred, false);
}

bool InsertSlotComponent::supportsTarget(const int index) const
{
    if (isEmpty())
        return false;

    switch (index)
    {
        case 0:  return description.targets.volume;
        case 1:  return description.targets.phase;
        default: return description.targets.ratio;
    }
}

juce::Rectangle<int> InsertSlotComponent::dummyBoundsIn(const juce::Rectangle<int> slotBounds,
                                                        const int squareSize)
{
    // withSizeKeepingCentre rather than arithmetic on the centre point: it rounds the same way on
    // both axes, where centre-minus-half rounds toward zero and puts the square a pixel high in a
    // slot of odd height.
    return slotBounds.withSizeKeepingCentre(squareSize, squareSize);
}

juce::Rectangle<int> InsertSlotComponent::getDummyBounds() const
{
    return dummyBoundsIn(getLocalBounds(), config.getDummySquareSize());
}

juce::Rectangle<int> InsertSlotComponent::contentBand() const
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // placed above that Y is treated by the base as sitting inside the header and is hidden,
    // silently and with no error.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    return content;
}

juce::Rectangle<int> InsertSlotComponent::columnAt(const juce::Rectangle<int> content, const int index) const
{
    const int left  = (content.getWidth() * index)       / columnCount;
    const int right = (content.getWidth() * (index + 1)) / columnCount;

    auto column = juce::Rectangle<int>(content.getX() + left, content.getY(),
                                       right - left, content.getHeight());

    // Half the gap off each shared edge, so a neighbouring pair ends up separated by the whole of it
    // and the two outermost edges keep the slot's padding as their only inset.
    const int halfGap = config.getColumnGap() / 2;

    if (index > 0)
        column.removeFromLeft(halfGap);

    if (index + 1 < columnCount)
        column.removeFromRight(halfGap);

    return column;
}

void InsertSlotComponent::resized()
{
    const auto content = contentBand();

    for (int index = 0; index < columnCount; ++index)
    {
        auto* toggle = toggles[(size_t) index].get();
        auto* depth = depths[(size_t) index].get();

        if (toggle == nullptr || depth == nullptr)
            continue;

        auto column = columnAt(content, index);

        // The pair is one group, centred in whatever height the column has -- the same arrangement
        // the locked slot's label-over-value pairs use, so the two slots' rows line up across the bar.
        const int groupHeight = config.getToggleHeight() + config.getDepthHeight();
        column.reduce(0, juce::jmax(0, (column.getHeight() - groupHeight) / 2));

        const auto toggleArea = column.removeFromTop(config.getToggleHeight());
        const auto depthArea = column.removeFromTop(config.getDepthHeight());

        std::vector<LayoutParticipant*> toggleRow { toggle };
        std::vector<LayoutParticipant*> depthRow { depth };

        layoutRow(toggleRow, toggleArea);
        layoutRow(depthRow, depthArea);
    }

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();

    // PanelComponent::resized() places the header across the full top edge and makes it visible
    // again as part of its own pass, so the empty state's "no children at all" rule is re-applied
    // here rather than only at build time.
    if (auto* strip = getHeader())
        strip->setVisible(! isEmpty());
}

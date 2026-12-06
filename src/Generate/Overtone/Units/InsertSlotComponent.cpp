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
#include "Core/Util/PluginClipboard.h"
#include "Core/Util/StateTransfer.h"
#include "Graphics/Components/Interactive/CopyPasteMenu.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/Navigable.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Graphics/Util/CardShadow.h"

//==============================================================================

namespace
{
    /** How many columns the face is divided into. Three targets, three columns, one number. */
    constexpr int columnCount = HarmonicChainState::targetCount;

    /** How often the occupant and toggle watches are polled, as a divisor of the watcher's rate. */
    constexpr int watchRateDivisor = 4;

    // Phosphor's arrow-square-out, the common "open in new window" symbol (res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconPopOut = 0xE5DE;

    // Phosphor's power, the same glyph an effect face's bypass carries.
    constexpr juce::juce_wchar iconPower = 0xE3DA;

    /** How strongly a bypassed slot draws its preview and depth row. */
    constexpr float bypassedAlpha = 0.4f;

    // Phosphor's list, the same glyph a floating window's menu button carries.
    constexpr juce::juce_wchar iconMenu = 0xE2F0;

    // Leaf ids for the slot menu. Stable strings rather than positional indices, for the same reason
    // the waveform display's menu uses them: an index is silently wrong the moment a row is added.
    const juce::String moveLeftId = "moveLeft";
    const juce::String moveRightId = "moveRight";
    const juce::String phaseCyclesId = "phaseCycles";
    const juce::String detachId = "detach";

    // What a copied insert is stored as on the plugin clipboard, with its type alongside so it only
    // pastes onto an insert of the same type.
    const juce::Identifier insertClipboardKind { "HarmonicInsert" };
    const juce::Identifier insertTypeProperty { "type" };

    /** What each target's toggle reads: one letter, because it is an 18px square. */
    const std::array<juce::String, columnCount> targetLabels { "V", "P", "R" };

    /** What each target's toggle is called to a screen reader and in the manual. */
    const std::array<juce::String, columnCount> targetTitles { "Volume", "Phase", "Ratio" };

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

    /**
        The modulation target `block`'s depth field for target `index` drives.

        Through ModulationTargets' three named helpers rather than base-plus-index arithmetic, which
        would agree today and would stop agreeing the moment the block's numbering gained anything
        before the depths.

        @param block the block's 0-based index.
        @param index the target's 0-based index, in the order targetLabels lists them.
    */
    ModTarget depthTargetFor(const int generator, const int block, const int index)
    {
        switch (index)
        {
            case 0:  return ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthVolumeTarget(block));
            case 1:  return ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthPhaseTarget(block));
            default: return ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthRatioTarget(block));
        }
    }

    /** The ID of `block`'s depth parameter for target `index`. */
    juce::String depthParameterID(const int generator, const int block, const int index)
    {
        switch (index)
        {
            case 0:  return ParameterConfigs::insertDepthVolumeID(generator, block);
            case 1:  return ParameterConfigs::insertDepthPhaseID(generator, block);
            default: return ParameterConfigs::insertDepthRatioID(generator, block);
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
                                         FloatingLayerComponent* floatingLayer,
                                         ModulationUiState* modulationState,
                                         const int generatorIndex)
    : PanelComponent(ConfigFactory::getInstance().getInsertSlotConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getInsertSlotConfig(key)),
      block(blockIndex),
      chain(chainReference),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference),
      library(libraryReference),
      layer(floatingLayer),
      modulation(modulationState),
      generator(generatorIndex)
{
    ManualAnchor::set(*this, ManualAnchors::insertSlot);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Insert " + juce::String(blockIndex + 1));

    occupantHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOccupantID));
    targetEnableHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainTargetEnableID));
    bypassHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainBypassID));
    optionsHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOptionsID));

    picker = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));

    slotMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));

    // The list reports the outside click and the owner decides what to do with it, so a list whose
    // owner assigns nothing here stays open until a row is chosen.
    picker->onDismiss = [this] { picker->hide(); };
    slotMenu->onDismiss = [this] { slotMenu->hide(); };

    // Rewires what PanelComponent's constructor just set. Its close() detaches the panel and calls
    // delete on itself under a non-editor parent, which would destroy this slot rather than empty
    // it -- so this assignment is load-bearing, not tidying.
    if (auto* strip = getHeader())
    {
        strip->onClose = [this] { chain.remove(block); rebuildFace(); };
        strip->onContextClick = [this](juce::Point<int>) { openSlotMenu(); };
    }

    // Both are header accessories, so the header parents and places them; rebuildFace() hands them over.
    menuButton = std::make_unique<ButtonIconComponent>(config.getMenuButtonKey(), juce::String::charToString(iconMenu));
    menuButton->onClick = [this] { openSlotMenu(); };
    menuButton->setTitle("Slot Menu");
    ManualAnchor::set(*menuButton, ManualAnchors::insertSlotMenu);

    popOutButton = std::make_unique<ButtonIconComponent>(config.getPopOutButtonKey(),
                                                          juce::String::charToString(iconPopOut));
    popOutButton->onClick = [this] { openExpandedEditor(); };
    popOutButton->setTitle("Pop Out");
    ManualAnchor::set(*popOutButton, ManualAnchors::insertSlotPopOut);

    bypassButton = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton,
                                                         juce::String::charToString(iconPower).toStdString());
    bypassButton->setTitle("Bypass");
    bypassButton->onToggle = [this](const bool on) { chain.setBypassed(block, on); refreshTogglesFromState(); };
    ManualAnchor::set(*bypassButton, ManualAnchors::insertSlotBypass);

    rebuildFace();

    // Both entries are watched, because both change from outside this slot: a preset load rewrites
    // either, and the occupant is also what another view of the same block would change.
    watcher.watch(this, occupantHandle, watchRateDivisor, [this]
    {
        if (chain.getOccupant(block) != occupant)
            rebuildFace();
    });

    watcher.watch(this, targetEnableHandle, watchRateDivisor, [this] { refreshTogglesFromState(); });
    watcher.watch(this, bypassHandle, watchRateDivisor, [this] { refreshTogglesFromState(); });
    watcher.watch(this, optionsHandle, watchRateDivisor, [this] { repaint(); });

    for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
        if (auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::insertParamID(generator, block, index)))
            previewAttachments[(size_t) index] = std::make_unique<juce::ParameterAttachment>(*parameter, [this](float) { repaint(); });

    watchPreviewEntries();
}

void InsertSlotComponent::watchPreviewEntries()
{
    // Deduplicated, because two effect types may well read the same entry and a second watch on it
    // would only cost a second repaint for one change.
    juce::StringArray entries;

    for (const int type : library.availableTypes())
        if (const auto ids = library.describe(type).previewWatchIds)
            entries.addArray(ids(block, generator));

    entries.removeDuplicates(false);

    for (const auto& id : entries)
        watcher.watch(this, domainState.resolve(id), watchRateDivisor, [this] { repaint(); });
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

    // An empty slot has NO children at all, header included. That is what makes the dummy a drawing
    // rather than a state some control has to be put into, and it is why a click anywhere on an
    // empty slot reaches this component's own mouseUp().
    auto* strip = getHeader();

    if (strip != nullptr)
        strip->setAccessories({}, strip->getHeaderHeight());

    for (int index = 0; index < columnCount; ++index)
    {
        toggles[(size_t) index].reset();

        // The field first, then the adapter it was listening to: the other order would leave a live
        // widget subscribed to a destroyed editable for the length of one statement.
        depths[(size_t) index].reset();
        depthEditables[(size_t) index].reset();
    }

    if (strip != nullptr)
        strip->setVisible(! isEmpty());

    // The strip paints the shadow, so it repaints when the card comes or goes.
    CardShadow::setCasting(*this, ! isEmpty());

    if (auto* parent = getParentComponent())
        parent->repaint();

    if (! isEmpty())
    {
        if (strip != nullptr)
        {
            strip->setTitle(description.name);
        }

        auto& apvts = registry.getAudioProcessorValueTreeState();

        for (int index = 0; index < columnCount; ++index)
        {
            if (! supportsTarget(index))
                continue;

            auto* parameter = apvts.getParameter(depthParameterID(generator, block, index));

            // Dereferenced immediately, so a missing parameter is a build-time mistake that fails
            // here rather than a column drawn wired to nothing.
            jassert(parameter != nullptr);

            auto toggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(),
                                                                targetLabels[(size_t) index].toStdString());
            toggle->setTitle(targetTitles[(size_t) index]);

            const auto target = targetAt(index);

            toggle->onToggle = [this, target](const bool on) { chain.setTargetEnabled(block, target, on); };

            // No tempo passed: a depth is a percentage, so a typed note value is refused by the
            // parser whatever the tempo says.
            depthEditables[(size_t) index] = std::make_unique<ApvtsEditableParameter>(*parameter);

            auto depth = std::make_unique<TextLabelDraggableComponent>(config.getDepthKey(),
                                                                       *depthEditables[(size_t) index]);

            // Wired here rather than once at construction, because this whole set is rebuilt every
            // time the occupant changes -- the block's target numbering is what is durable, not the
            // widget. The toggles are deliberately NOT wired: a target toggle is chain topology and
            // is not a declared ModTarget.
            if (modulation != nullptr)
                depth->wireModulation(*modulation, depthTargetFor(generator, block, index));

            addAndMakeVisible(toggle.get());
            addAndMakeVisible(depth.get());

            // The depth overrides its block's parameter ID, so every slot's depth reads as one entry.
            ManualAnchor::set(*toggle, std::array { ManualAnchors::insertSlotTargetVolume, ManualAnchors::insertSlotTargetPhase,
                                                    ManualAnchors::insertSlotTargetRatio }[(size_t) index]);
            ManualAnchor::set(*depth, std::array { ManualAnchors::insertSlotDepthVolume, ManualAnchors::insertSlotDepthPhase,
                                                   ManualAnchors::insertSlotDepthRatio }[(size_t) index]);

            toggles[(size_t) index] = std::move(toggle);
            depths[(size_t) index] = std::move(depth);
        }

        if (strip != nullptr)
        {
            std::vector<juce::Component*> accessories { bypassButton.get() };

            // Only for an effect with an editor to open, so the header holds no button that does nothing.
            if (description.hasExpandedEditor && layer != nullptr)
                accessories.push_back(popOutButton.get());

            accessories.push_back(menuButton.get());

            strip->setAccessories(accessories, strip->getHeaderHeight());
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

    const bool bypassed = chain.isBypassed(block);

    bypassButton->setToggleState(bypassed, juce::dontSendNotification);

    for (size_t index = 0; index < (size_t) columnCount; ++index)
    {
        if (auto* toggle = toggles[index].get())
            toggle->setAlpha(bypassed ? bypassedAlpha : 1.0f);

        if (auto* depth = depths[index].get())
            depth->setAlpha(bypassed ? bypassedAlpha : 1.0f);
    }

    repaint();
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
        chain.place(block, id.getIntValue(), library.describe(id.getIntValue()));
        picker->hide();
        rebuildFace();
    });

    // Anchored on the SQUARE rather than on the slot. Anchored on the slot the list opened flush
    // with the slot's top edge at the slot's width, which is the geometry of a header expanding
    // rather than a menu appearing. An anchor's width is only a FLOOR on the column width -- see
    // MenuListComponent::showFor() -- so the narrow anchor costs the rows nothing.
    if (picker->showFor(*this, getDummyBounds()) && Navigable::isKeyboardActivationInProgress())
        picker->beginKeyboardNavigation();
}

void InsertSlotComponent::openSlotMenu()
{
    if (slotMenu->isShowing())
    {
        slotMenu->hide();
        return;
    }

    std::vector<MenuNode> nodes { { "Move Left", moveLeftId }, { "Move Right", moveRightId } };

    // Named by its state, so the entry says what the slot is doing now rather than what a click does.
    if (description.hasPhaseCycles)
        nodes.push_back({ chain.isPhaseCyclesOn(block) ? "Phase Cycles: On" : "Phase Cycles: Off", phaseCyclesId });

    if (description.hasExpandedEditor && layer != nullptr)
        nodes.push_back({ "Detach", detachId });

    for (auto& node : CopyPasteMenu::nodes(canPasteInsert()))
        nodes.push_back(node);

    slotMenu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        slotMenu->hide();

        if (id == CopyPasteMenu::copyId)
        {
            copyInsert();
            return;
        }

        if (id == CopyPasteMenu::pasteId || id == CopyPasteMenu::pasteWithModulationId)
        {
            pasteInsert(id == CopyPasteMenu::pasteWithModulationId);
            return;
        }

        const int position = chain.getPositionOfBlock(block);

        // LEFT on screen is LATER in signal order, because the chain runs right to left -- so moving
        // left raises the position index. Out-of-range moves are ignored by the chain rather than
        // clamped, so an end-of-chain move is a no-op rather than a wrap.
        if (id == moveLeftId)
            chain.moveBlockToPosition(block, position + 1);
        else if (id == moveRightId)
            chain.moveBlockToPosition(block, position - 1);
        else if (id == phaseCyclesId)
            chain.setPhaseCyclesOn(block, ! chain.isPhaseCyclesOn(block));
        else if (id == detachId)
            detachExpandedEditor();
    });

    if (auto* strip = getHeader())
        if (slotMenu->showBelow(*strip, strip->getLocalBounds()) && Navigable::isKeyboardActivationInProgress())
            slotMenu->beginKeyboardNavigation();
}

void InsertSlotComponent::copyInsert()
{
    if (isEmpty())
        return;

    const auto layout = StateTransfer::insertLayout(generator, block);

    juce::ValueTree copied(insertClipboardKind, { { insertTypeProperty, occupant } });
    copied.appendChild(StateTransfer::captureSettings(layout, registry, domainState), nullptr);

    if (modulation != nullptr)
        copied.appendChild(StateTransfer::captureModulation(layout, modulation->getRouter()), nullptr);

    PluginClipboard::getInstance().set(copied);
}

bool InsertSlotComponent::canPasteInsert() const
{
    const auto copied = PluginClipboard::getInstance().get(insertClipboardKind);
    return ! isEmpty() && copied.isValid() && (int) copied.getProperty(insertTypeProperty, -1) == occupant;
}

void InsertSlotComponent::pasteInsert(const bool withModulation)
{
    if (! canPasteInsert())
        return;

    const auto copied = PluginClipboard::getInstance().get(insertClipboardKind);
    const auto layout = StateTransfer::insertLayout(generator, block);

    StateTransfer::applySettings(copied.getChildWithName(StateTransfer::settingsNode), layout, registry, domainState);

    if (withModulation && modulation != nullptr)
        StateTransfer::applyModulation(copied.getChildWithName(StateTransfer::modulationNode), layout,
                                       modulation->getRouter(), domainState);

    refreshTogglesFromState();
    repaint();
}

void InsertSlotComponent::detachExpandedEditor()
{
    if (layer == nullptr)
        return;

    openExpandedEditor();

    if (const auto id = layer->findWindowForOwner(this);
        id != FloatingLayerComponent::invalidWindowId && ! layer->isDetached(id))
        layer->requestDetach(id);
}

void InsertSlotComponent::openExpandedEditor()
{
    if (layer == nullptr)
        return;

    // Asked of the layer rather than remembered here. The slot keeps no window pointer, so there is
    // nothing to invalidate when its face is rebuilt or when the user closes the window behind its
    // back -- and clicking the band twice raises the one editor instead of spawning a second.
    if (const auto existing = layer->findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
    {
        layer->bringToFront(existing);

        if (Navigable::isKeyboardActivationInProgress())
            layer->focusWindow(existing);

        return;
    }

    auto editor = library.createEditor(occupant, domainState, watcher, registry, modulation, chain, block, generator);

    // Null exactly when the type declares no expanded editor, which is also when the button that
    // called this is hidden -- so this is a guard against the two disagreeing, not a normal path.
    if (editor == nullptr)
        return;

    const auto id = layer->open(std::move(editor), description.name, this);

    // A key press opened it, so the selection follows into the window.
    if (Navigable::isKeyboardActivationInProgress())
        layer->focusWindow(id);
}

void InsertSlotComponent::closeExpandedEditor()
{
    if (layer == nullptr)
        return;

    if (const auto existing = layer->findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
        layer->requestClose(existing);
}

bool InsertSlotComponent::activate()
{
    if (isEmpty())
    {
        openPicker();
        return true;
    }

    // An occupied slot is a level; its pop-out button is the stop that opens the editor.
    return false;
}

bool InsertSlotComponent::activateAlternative()
{
    openSlotMenu();
    return true;
}

void InsertSlotComponent::mouseUp(const juce::MouseEvent& event)
{
    if (isEmpty())
    {
        if (getDummyBounds().contains(event.getPosition()))
            openPicker();

        return;
    }

    // The preview band opens the expanded editor. Gated on the effect declaring one, so a click on
    // an effect with nothing to open does nothing rather than opening an empty window -- the same
    // rule that decides whether the type has an editor to build, read from the same field.
    if (description.hasExpandedEditor && layer != nullptr
        && getPreviewBounds().contains(event.getPosition()))
    {
        openExpandedEditor();
    }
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

    // Null for an effect with nothing to draw yet, which leaves the band empty rather than switching
    // to a second layout -- it is still there and still the click target.
    if (description.paintPreview != nullptr)
    {
        const bool bypassed = chain.isBypassed(block);

        if (bypassed)
            g.beginTransparencyLayer(bypassedAlpha);

        description.paintPreview(g, getPreviewBounds(), domainState, chain.readParams(block), block, generator);

        if (bypassed)
            g.endTransparencyLayer();
    }

    const auto depthRow = getDepthRowBounds();

    for (int index = 0; index < columnCount; ++index)
        if (! supportsTarget(index))
            paintDisabledTarget(g, columnAt(depthRow, index), index);
}

void InsertSlotComponent::paintDummy(juce::Graphics& g) const
{
    paintDummySquare(g, getDummyBounds(), config, dummyHovered);
}

void InsertSlotComponent::mouseMove(const juce::MouseEvent& event)
{
    const bool over = isEmpty() && getDummyBounds().contains(event.getPosition());

    if (over != dummyHovered)
    {
        dummyHovered = over;
        repaint();
    }
}

void InsertSlotComponent::mouseExit(const juce::MouseEvent&)
{
    if (dummyHovered)
    {
        dummyHovered = false;
        repaint();
    }
}

void InsertSlotComponent::paintDummySquare(juce::Graphics& g, const juce::Rectangle<int> square,
                                           const InsertSlotConfig& config, const bool hovered)
{
    const auto& dummy = ConfigFactory::getInstance().getStateColorConfig(config.getDummyKey());
    g.setColour(ColorManager::getInstance().get(hovered ? dummy.getHover() : dummy.getBase()));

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

    // Drawn in the depth column itself, so an unsupported target reads as the same column with its
    // field missing rather than as a differently laid out one.
    g.drawText(targetLabels[(size_t) index], column, juce::Justification::centred, false);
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

juce::Rectangle<int> InsertSlotComponent::getDepthRowBounds() const
{
    if (isEmpty())
        return {};

    const auto band = contentBand();

    // The row gives way rather than the preview, but only once the band is too short to leave the
    // preview its floor -- which is below anything the strip actually produces, so this is a guard
    // against a transient rather than a normal path.
    const int height = juce::jlimit(0, config.getDepthHeight(),
                                    band.getHeight() - config.getPreviewMinHeight());

    return band.withTop(band.getBottom() - height);
}

juce::Rectangle<int> InsertSlotComponent::getPreviewBounds() const
{
    if (isEmpty())
        return {};

    const auto band = contentBand();

    // The gap below matches the padding above, so the picture sits evenly between header and row.
    return band.withTrimmedBottom(getDepthRowBounds().getHeight() + config.getPreviewGap());
}

juce::Rectangle<int> InsertSlotComponent::columnAt(const juce::Rectangle<int> row, const int index) const
{
    const int left  = (row.getWidth() * index)       / columnCount;
    const int right = (row.getWidth() * (index + 1)) / columnCount;

    auto column = juce::Rectangle<int>(row.getX() + left, row.getY(),
                                       right - left, row.getHeight());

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
    const auto row = getDepthRowBounds();

    for (int index = 0; index < columnCount; ++index)
    {
        auto* toggle = toggles[(size_t) index].get();
        auto* depth = depths[(size_t) index].get();

        if (toggle == nullptr || depth == nullptr)
            continue;

        // A column is taken for every target, reachable or not, so the supported ones keep their
        // positions when a different effect is placed.
        auto column = columnAt(row, index);
        const auto toggleBounds = column.removeFromLeft(config.getToggleWidth());

        // One pixel back under the toggle, so the two outlines share a line and read as one control.
        const auto amountBounds = column.withLeft(toggleBounds.getRight() - 1);

        std::vector<LayoutParticipant*> toggleRow { toggle };
        std::vector<LayoutParticipant*> amountRow { depth };

        layoutRow(toggleRow, toggleBounds);
        layoutRow(amountRow, amountBounds);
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

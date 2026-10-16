/*
  ==============================================================================

    EffectsCanvasComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectsCanvasComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

#include <vector>

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;
    constexpr int timerMs = 50;
    constexpr float wheelStep = 1.1f;
    constexpr float toastFadeMs = 500.0f;
    constexpr int viewButtonInset = 6;
}

EffectsCanvasComponent::EffectsCanvasComponent(const ConfigKeys::EffectsCanvasType key, EffectUiContext& contextToUse)
    : config(ConfigFactory::getInstance().getEffectsCanvasConfig(key)),
      faceConfig(ConfigFactory::getInstance().getEffectFaceConfig(config.getFaceKey())),
      context(contextToUse)
{
    setTitle("Effects Canvas");
    ManualAnchor::set(*this, ManualAnchors::effectsCanvas);
    setWantsKeyboardFocus(true);

    cableLayer = std::make_unique<CableLayerComponent>(config, *this, context.patch);
    addAndMakeVisible(cableLayer.get());

    fitButton = std::make_unique<ButtonTextComponent>(config.getViewButtonKey(), "Fit");
    fitButton->onClick = [this] { zoomToFit(); };
    ManualAnchor::set(*fitButton, ManualAnchors::effectsCanvasFit);
    addAndMakeVisible(fitButton.get());

    resetButton = std::make_unique<ButtonTextComponent>(config.getViewButtonKey(), "100%");
    resetButton->onClick = [this] { resetZoom(); };
    ManualAnchor::set(*resetButton, ManualAnchors::effectsCanvasReset);
    addAndMakeVisible(resetButton.get());

    addMenu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getAddMenuKey()));
    addMenu->onDismiss = [this] { addMenu->hide(); };

    readView();
    syncFacesWithPatch();

    auto& domainState = context.domainState;
    context.watcher.watch(this, domainState.resolve(EffectConfigs::occupiedID), watchDivisor, [this] { syncFacesWithPatch(); });
    context.watcher.watch(this, domainState.resolve(EffectConfigs::positionID), watchDivisor, [this] { applyTransforms(); });
    context.watcher.watch(this, domainState.resolve(EffectConfigs::cablesID), watchDivisor, [this] { cableLayer->repaint(); });
    context.watcher.watch(this, domainState.resolve(EffectConfigs::cableMuteID), watchDivisor, [this] { cableLayer->repaint(); });
    context.watcher.watch(this, domainState.resolve(EffectConfigs::cableSoloID), watchDivisor, [this] { cableLayer->repaint(); });
    context.watcher.watch(this, domainState.resolve(EffectConfigs::viewID), watchDivisor, [this]
    {
        readView();
        applyTransforms();
    });

    startTimer(timerMs);
}

EffectsCanvasComponent::~EffectsCanvasComponent()
{
    stopTimer();
    context.watcher.unwatchAll(this);

    // Copied out first, because closing a window runs its callback, which erases from the map.
    const auto open = windows;
    windows.clear();

    if (context.floatingLayer != nullptr)
        for (const auto& [slot, id] : open)
            context.floatingLayer->close(id);
}

//==============================================================================
juce::Point<float> EffectsCanvasComponent::canvasToScreen(const juce::Point<float> canvasPoint) const
{
    return (canvasPoint - pan) * zoom + getLocalBounds().getCentre().toFloat();
}

juce::Point<float> EffectsCanvasComponent::screenToCanvas(const juce::Point<float> screenPoint) const
{
    return (screenPoint - getLocalBounds().getCentre().toFloat()) / zoom + pan;
}

void EffectsCanvasComponent::readView()
{
    pan = context.patch.getViewPan();
    zoom = juce::jlimit(EffectConfigs::minZoom, EffectConfigs::maxZoom, context.patch.getViewZoom());
}

void EffectsCanvasComponent::writeView()
{
    context.patch.setView(pan, zoom);
}

void EffectsCanvasComponent::applyTransforms()
{
    const auto centre = getLocalBounds().getCentre().toFloat();

    for (auto& [slot, face] : faces)
    {
        const auto position = context.patch.getPosition(slot);
        face->setBounds(0, 0, faceConfig.getFaceWidth(), faceConfig.getFaceHeight());
        face->setTransform(juce::AffineTransform::translation(position - pan).scaled(zoom).translated(centre));
    }

    cableLayer->repaint();
}

void EffectsCanvasComponent::syncFacesWithPatch()
{
    const auto occupied = context.patch.getOccupiedSlots();
    const std::set<int> live(occupied.begin(), occupied.end());

    for (auto it = faces.begin(); it != faces.end();)
    {
        if (live.count(it->first) == 0)
        {
            if (auto window = windows.find(it->first); window != windows.end())
            {
                // Erased before closing, because closing runs the window's callback, which erases too.
                const auto id = window->second;
                windows.erase(window);

                if (context.floatingLayer != nullptr)
                    context.floatingLayer->close(id);
            }

            selection.erase(it->first);

            if (nodePopup != nullptr && nodePopup->getNode().slot == it->first)
                closeNodePopup();

            it = faces.erase(it);
        }
        else
        {
            ++it;
        }
    }

    for (const int slot : occupied)
    {
        if (faces.count(slot) != 0)
            continue;

        auto face = std::make_unique<EffectFaceComponent>(faceConfig, slot, context);
        face->onHeaderMouseDown = [this, slot](const juce::MouseEvent& e) { headerMouseDown(slot, e); };
        face->onHeaderMouseDrag = [this](const juce::MouseEvent& e) { headerMouseDrag(e); };
        face->onHeaderMouseUp = [this](const juce::MouseEvent& e) { headerMouseUp(e); };
        face->onRemoveRequested = [this, slot] { context.patch.remove(slot); };
        face->onOpenWindowRequested = [this, slot] { openWindow(slot); };

        // The face's own body presses (its nodes) reach the canvas; its children keep theirs.
        face->addMouseListener(this, false);

        addAndMakeVisible(face.get());
        faces.emplace(slot, std::move(face));
    }

    // The view buttons and the popup stay in front of every face.
    fitButton->toFront(false);
    resetButton->toFront(false);

    if (nodePopup != nullptr)
        nodePopup->toFront(false);

    for (auto& [slot, face] : faces)
        face->setSelected(selection.count(slot) != 0);

    applyTransforms();
}

void EffectsCanvasComponent::setSelection(std::set<int> slots)
{
    selection = std::move(slots);

    for (auto& [slot, face] : faces)
        face->setSelected(selection.count(slot) != 0);
}

EffectFaceComponent* EffectsCanvasComponent::faceFor(const int slot) const
{
    const auto it = faces.find(slot);
    return it != faces.end() ? it->second.get() : nullptr;
}

//==============================================================================
void EffectsCanvasComponent::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase()));
}

void EffectsCanvasComponent::resized()
{
    cableLayer->setBounds(getLocalBounds());

    auto corner = getLocalBounds().reduced(viewButtonInset).removeFromTop(config.getViewButtonHeight());
    resetButton->setBounds(corner.removeFromRight(config.getViewButtonWidth()));
    corner.removeFromRight(viewButtonInset);
    fitButton->setBounds(corner.removeFromRight(config.getViewButtonWidth()));

    applyTransforms();
}

void EffectsCanvasComponent::zoomToFit()
{
    if (faces.empty())
        return;

    juce::Rectangle<float> bounds;
    bool first = true;

    for (const auto& [slot, face] : faces)
    {
        const auto rect = juce::Rectangle<float>((float) faceConfig.getFaceWidth(), (float) faceConfig.getFaceHeight())
                              .withPosition(context.patch.getPosition(slot));
        bounds = first ? rect : bounds.getUnion(rect);
        first = false;
    }

    bounds = bounds.expanded((float) config.getFitMargin());

    const float widthRatio = (float) getWidth() / juce::jmax(1.0f, bounds.getWidth());
    const float heightRatio = (float) getHeight() / juce::jmax(1.0f, bounds.getHeight());

    zoom = juce::jlimit(EffectConfigs::minZoom, EffectConfigs::maxZoom, juce::jmin(widthRatio, heightRatio, 1.0f));
    pan = bounds.getCentre();

    writeView();
    applyTransforms();
}

void EffectsCanvasComponent::resetZoom()
{
    zoom = 1.0f;
    writeView();
    applyTransforms();
}

void EffectsCanvasComponent::openWindow(const int slot)
{
    auto* layer = context.floatingLayer;
    auto* face = faceFor(slot);

    if (layer == nullptr || face == nullptr)
        return;

    if (const auto existing = layer->findWindowForOwner(face); existing != FloatingLayerComponent::invalidWindowId)
    {
        layer->bringToFront(existing);
        return;
    }

    const auto id = layer->open(EffectUi::createEditor(slot, context), EffectConfigs::instanceName(slot), face,
                                [this, slot] { windows.erase(slot); });

    if (id != FloatingLayerComponent::invalidWindowId)
        windows[slot] = id;
}

//==============================================================================
std::optional<EffectFaceComponent::NodeHit> EffectsCanvasComponent::nodeAtScreen(const juce::Point<float> screenPoint) const
{
    for (const auto& [slot, face] : faces)
    {
        const auto local = screenPoint.transformedBy(face->getTransform().inverted());

        if (const auto hit = face->nodeAt(local))
            return hit;
    }

    return std::nullopt;
}

juce::Point<float> EffectsCanvasComponent::nodeCentreOnScreen(const EffectFaceComponent::NodeHit& hit) const
{
    if (const auto* face = faceFor(hit.node.slot))
        return face->getNodeCentre(hit.isOutput, hit.node.node).transformedBy(face->getTransform());

    return {};
}

void EffectsCanvasComponent::mouseDown(const juce::MouseEvent& e)
{
    const auto point = e.getEventRelativeTo(this).position;
    dragStart = lastDragPoint = point;
    dragMoved = false;
    closeNodePopup();

    if (e.eventComponent != this)
    {
        // A press on a face's own body: only its nodes start anything.
        if (const auto hit = nodeAtScreen(point))
        {
            drag = Drag::Cable;
            cableFrom = hit;
            cableLayer->setPendingCable(std::pair { nodeCentreOnScreen(*hit), point });
        }

        return;
    }

    grabKeyboardFocus();

    if (e.mods.isPopupMenu())
    {
        drag = Drag::None;
        showAddMenu(point);
        return;
    }

    drag = e.mods.isAltDown() ? Drag::Marquee : Drag::Pan;
}

void EffectsCanvasComponent::mouseDrag(const juce::MouseEvent& e)
{
    const auto point = e.getEventRelativeTo(this).position;
    dragMoved = dragMoved || point.getDistanceFrom(dragStart) > 2.0f;

    switch (drag)
    {
        case Drag::Pan:
            pan -= (point - lastDragPoint) / zoom;
            applyTransforms();
            break;

        case Drag::Marquee:
            marquee = juce::Rectangle<float>(dragStart, point);
            cableLayer->repaint();
            break;

        case Drag::Cable:
            if (cableFrom.has_value())
                cableLayer->setPendingCable(std::pair { nodeCentreOnScreen(*cableFrom), point });
            break;

        case Drag::MoveSelection:
        case Drag::None:
            break;
    }

    lastDragPoint = point;
}

void EffectsCanvasComponent::mouseUp(const juce::MouseEvent& e)
{
    const auto point = e.getEventRelativeTo(this).position;

    switch (drag)
    {
        case Drag::Pan:
            if (dragMoved)
                writeView();
            else
                setSelection({});
            break;

        case Drag::Marquee:
        {
            std::set<int> chosen;

            for (const auto& [slot, face] : faces)
                if (face->getBoundsInParent().toFloat().intersects(marquee))
                    chosen.insert(slot);

            setSelection(chosen);
            marquee = {};
            cableLayer->repaint();
            break;
        }

        case Drag::Cable:
        {
            cableLayer->setPendingCable(std::nullopt);
            const auto target = nodeAtScreen(point);

            if (cableFrom.has_value() && target.has_value() && ! (target->node == cableFrom->node && target->isOutput == cableFrom->isOutput))
            {
                using Result = EffectsPatch::ConnectResult;
                auto result = Result::InvalidNode;

                if (cableFrom->isOutput != target->isOutput)
                {
                    const auto output = cableFrom->isOutput ? cableFrom->node : target->node;
                    const auto input = cableFrom->isOutput ? target->node : cableFrom->node;
                    result = context.patch.connect(output, input);
                }

                switch (result)
                {
                    case Result::Connected:        break;
                    case Result::AlreadyConnected: showToast("Already connected", point); break;
                    case Result::WouldCycle:       showToast("Would make a loop", point); break;
                    case Result::SourceFull:
                    case Result::DestinationFull:  showToast("That node is full", point); break;
                    case Result::SameEffect:       showToast("Can't connect an effect to itself", point); break;
                    case Result::InvalidNode:      showToast("Not a valid node", point); break;
                }
            }

            cableFrom.reset();
            break;
        }

        case Drag::MoveSelection:
        case Drag::None:
            break;
    }

    drag = Drag::None;
}

void EffectsCanvasComponent::mouseMove(const juce::MouseEvent& e)
{
    const auto hit = nodeAtScreen(e.getEventRelativeTo(this).position);

    const bool sameNode = hit.has_value() && hoveredNode.has_value() && hit->node == hoveredNode->node
                          && hit->isOutput == hoveredNode->isOutput;

    if (! sameNode)
    {
        hoveredNode = hit;
        hoverElapsedMs = 0;
    }
}

void EffectsCanvasComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (juce::exactlyEqual(wheel.deltaY, 0.0f))
        return;

    const auto cursor = e.getEventRelativeTo(this).position;
    const auto cursorCanvas = screenToCanvas(cursor);
    const float newZoom = juce::jlimit(EffectConfigs::minZoom, EffectConfigs::maxZoom,
                                       wheel.deltaY > 0.0f ? zoom * wheelStep : zoom / wheelStep);

    pan = cursorCanvas - (cursor - getLocalBounds().getCentre().toFloat()) / newZoom;
    zoom = newZoom;

    writeView();
    applyTransforms();
}

bool EffectsCanvasComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        if (selection.empty())
            return false;

        context.patch.removeAll(std::vector<int>(selection.begin(), selection.end()));
        setSelection({});
        return true;
    }

    return false;
}

//==============================================================================
void EffectsCanvasComponent::headerMouseDown(const int slot, const juce::MouseEvent& e)
{
    closeNodePopup();
    grabKeyboardFocus();

    if (e.mods.isCtrlDown() || e.mods.isCommandDown())
    {
        auto toggled = selection;

        if (toggled.count(slot) != 0)
            toggled.erase(slot);
        else
            toggled.insert(slot);

        setSelection(toggled);
    }
    else if (selection.count(slot) == 0)
    {
        setSelection({ slot });
    }

    drag = Drag::MoveSelection;
    lastDragPoint = e.getEventRelativeTo(this).position;
}

void EffectsCanvasComponent::headerMouseDrag(const juce::MouseEvent& e)
{
    if (drag != Drag::MoveSelection)
        return;

    const auto point = e.getEventRelativeTo(this).position;
    context.patch.moveBy(std::vector<int>(selection.begin(), selection.end()), (point - lastDragPoint) / zoom);
    lastDragPoint = point;
    applyTransforms();
}

void EffectsCanvasComponent::headerMouseUp(const juce::MouseEvent&)
{
    drag = Drag::None;
}

//==============================================================================
void EffectsCanvasComponent::showAddMenu(const juce::Point<float> screenPoint)
{
    std::vector<MenuNode> nodes;

    for (const auto& info : EffectConfigs::types)
    {
        if (! info.userAddable || ! context.patch.canAdd(info.type))
            continue;

        MenuNode node;
        node.label = info.displayName;
        node.id = juce::String((int) info.type);
        nodes.push_back(node);
    }

    if (nodes.empty())
    {
        showToast("Every effect is at its limit", screenPoint);
        return;
    }

    addMenu->setNodes(nodes, [this, screenPoint](const juce::String& id, bool)
    {
        addMenu->hide();

        const auto faceSize = juce::Point<float>((float) faceConfig.getFaceWidth(), (float) faceConfig.getFaceHeight());
        const int slot = context.patch.add((EffectType) id.getIntValue(), screenToCanvas(screenPoint) - faceSize / 2.0f);

        if (slot >= 0)
        {
            syncFacesWithPatch();
            setSelection({ slot });
        }
    });

    addMenu->showFor(*this, juce::Rectangle<int>(1, 1).withPosition(screenPoint.toInt()));
}

void EffectsCanvasComponent::showToast(const juce::String& text, const juce::Point<float> screenPoint)
{
    toastText = text;
    toastPoint = screenPoint;
    toastRemainingMs = config.getToastMs();
    cableLayer->repaint();
}

float EffectsCanvasComponent::getToastAlpha() const noexcept
{
    if (toastRemainingMs <= 0)
        return 0.0f;

    return juce::jmin(1.0f, (float) toastRemainingMs / toastFadeMs);
}

void EffectsCanvasComponent::openNodePopup(const EffectsPatch::NodeRef node, const bool isOutput)
{
    closeNodePopup();

    nodePopup = std::make_unique<NodePopupComponent>(config.getNodePopupKey(), node, isOutput, context);

    const auto centre = nodeCentreOnScreen({ node, isOutput });
    const int width = nodePopup->getPreferredWidth();
    const int height = nodePopup->getPreferredHeight();
    const float gap = (float) faceConfig.getNodeRadius() * zoom + 4.0f;

    // Beside the node on its own side: left of an input, right of an output.
    auto bounds = juce::Rectangle<int>(width, height)
                      .withPosition((int) (isOutput ? centre.x + gap : centre.x - gap - (float) width),
                                    (int) centre.y - height / 2);

    nodePopup->setBounds(bounds.constrainedWithin(getLocalBounds()));
    addAndMakeVisible(nodePopup.get());
    nodePopup->toFront(false);
}

void EffectsCanvasComponent::closeNodePopup()
{
    nodePopup.reset();
}

bool EffectsCanvasComponent::pointerKeepsPopup(const juce::Point<float> screenPoint) const
{
    if (nodePopup == nullptr)
        return false;

    if (nodePopup->getBounds().toFloat().expanded(4.0f).contains(screenPoint))
        return true;

    const auto hit = nodeAtScreen(screenPoint);
    return hit.has_value() && hit->node == nodePopup->getNode() && hit->isOutput == nodePopup->isOutputNode();
}

void EffectsCanvasComponent::timerCallback()
{
    if (toastRemainingMs > 0)
    {
        toastRemainingMs -= timerMs;
        cableLayer->repaint();
    }

    const auto pointer = getMouseXYRelative().toFloat();

    if (nodePopup != nullptr)
    {
        // A modulator armed keeps the popup open, so its controls stay droppable targets.
        const bool armed = context.modulation != nullptr && context.modulation->getArmed() != ModulationSourceId::None;

        if (! armed && ! pointerKeepsPopup(pointer))
            closeNodePopup();

        return;
    }

    if (! hoveredNode.has_value() || drag != Drag::None || ! isMouseOverOrDragging(true))
        return;

    if (const auto hit = nodeAtScreen(pointer); ! hit.has_value() || ! (hit->node == hoveredNode->node))
    {
        hoveredNode.reset();
        return;
    }

    hoverElapsedMs += timerMs;

    const auto& popupConfig = ConfigFactory::getInstance().getNodePopupConfig(config.getNodePopupKey());

    if (hoverElapsedMs >= popupConfig.getHoverDelayMs())
        openNodePopup(hoveredNode->node, hoveredNode->isOutput);
}

/*
  ==============================================================================

    EffectFaceComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectFaceComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Canvas/EffectsCanvasComponent.h"
#include "Graphics/Navigation/NavigationHost.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;
    constexpr float nodeHitSlop = 3.0f;
    constexpr int gridColumns = 2;

    /** `key`'s base colour. */
    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

EffectFaceComponent::EffectFaceComponent(const EffectFaceConfig& configToUse, const int slotToUse,
                                         EffectUiContext& contextToUse, EffectsCanvasComponent* canvasToUse)
    : PanelComponent(configToUse.getPanelKey()),
      config(configToUse),
      slot(slotToUse),
      context(contextToUse),
      canvas(canvasToUse)
{
    const auto type = EffectConfigs::typeOfSlot(slot);
    setNavigationLevel(true);
    setTitle(EffectConfigs::instanceName(slot));

    if (type == EffectType::AudioIn)
        ManualAnchor::set(*this, ManualAnchors::audioIn);
    else if (type == EffectType::AudioOut)
        ManualAnchor::set(*this, ManualAnchors::audioOut);
    else
        ManualAnchor::set(*this, ManualAnchors::effectFace);

    auto* strip = getHeader();

    if (strip != nullptr)
    {
        // Rewired, because the panel's own close would detach and delete the face instead of
        // removing the effect it shows.
        strip->onClose = [this] { if (onRemoveRequested) onRemoveRequested(); };
        strip->onPopOut = [this] { if (onOpenWindowRequested) onOpenWindowRequested(); };

        // Listened to from here so a press on the strip moves the face, while a press on one of its
        // buttons stays that button's.
        strip->addMouseListener(this, true);
    }

    if (isEndpoint())
    {
        if (strip != nullptr)
        {
            strip->setPopOutButtonVisible(false);

            if (auto* close = findHeaderCloseButton())
                close->setVisible(false);
        }
    }
    else
    {
        if (auto* close = findHeaderCloseButton())
            ManualAnchor::set(*close, ManualAnchors::effectFaceRemove);

        bypassToggle = std::make_unique<ButtonTextComponent>(config.getBypassKey(), "Byp");
        bypassToggle->onToggle = [this](const bool on) { context.patch.setBypassed(slot, on); };

        if (context.modulation != nullptr)
            bypassToggle->wireModulation(*context.modulation, ModulationTargets::effectBypassTarget(slot));

        ManualAnchor::set(*bypassToggle, ManualAnchors::effectFaceBypass);

        if (strip != nullptr)
            strip->setAccessories({ bypassToggle.get() }, config.getBypassWidth());

        visualizer = EffectUi::createVisualizer(slot, context);
        visualizer->addMouseListener(this, false);
        addAndMakeVisible(visualizer.get());

        auto& apvts = context.parameters.getAudioProcessorValueTreeState();
        const auto& table = EffectParameterSpecs::specsFor(type);

        for (const int index : EffectParameterSpecs::faceParametersFor(type))
        {
            auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

            if (parameter == nullptr)
                continue;

            auto knob = std::make_unique<KnobComponent>(config.getKnobKey(), *parameter, &context.tempo);

            if (context.modulation != nullptr)
                knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

            ManualAnchor::set(*knob, EffectUi::manualAnchor(type, index));
            addAndMakeVisible(knob.get());
            knobs.push_back(std::move(knob));

            auto label = std::make_unique<TextLabelStaticComponent>(config.getKnobLabelKey(), table[(size_t) index].name);
            addAndMakeVisible(label.get());
            knobLabels.push_back(std::move(label));
        }
    }

    for (const auto& id : { EffectConfigs::bypassID, EffectConfigs::modeID, EffectConfigs::cablesID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshFromState(); });

    refreshFromState();
}

EffectFaceComponent::~EffectFaceComponent()
{
    context.watcher.unwatchAll(this);
}

bool EffectFaceComponent::isEndpoint() const noexcept
{
    const auto type = EffectConfigs::typeOfSlot(slot);
    return type == EffectType::AudioIn || type == EffectType::AudioOut;
}

juce::Component* EffectFaceComponent::findHeaderCloseButton() const
{
    if (auto* strip = getHeader())
        for (auto* child : strip->getChildren())
            if (const auto anchor = ManualAnchor::of(*child);
                anchor == ManualAnchors::panelClose || anchor == ManualAnchors::effectFaceRemove)
                return child;

    return nullptr;
}

void EffectFaceComponent::refreshFromState()
{
    const auto type = EffectConfigs::typeOfSlot(slot);
    auto title = EffectConfigs::instanceName(slot);
    const auto modes = EffectUi::modeLabels(type);
    const int mode = context.patch.getMode(slot);

    if (mode >= 0 && mode < (int) modes.size())
        title += " " + juce::String::charToString((juce::juce_wchar) 0x00b7) + " " + modes[(size_t) mode];

    if (auto* strip = getHeader())
        strip->setTitle(title);

    if (bypassToggle != nullptr)
        bypassToggle->setToggleState(context.patch.isBypassed(slot), juce::dontSendNotification);

    repaint();
}

void EffectFaceComponent::resized()
{
    // The base pass hides every child still sitting above the content top, so it runs after the children are placed.
    if (visualizer == nullptr)
    {
        PanelComponent::resized();
        return;
    }

    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    visualizer->setBounds(content.removeFromTop(config.getVisualizerHeight()));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(config.getKnobKey());
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);
    const int rowHeight = content.getHeight() / 2;
    const int columnWidth = content.getWidth() / gridColumns;

    // The face list fills the 2x2 grid left-right, top-bottom, so a two-knob face fills the top row.
    for (size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = (int) index % gridColumns;
        const int row = (int) index / gridColumns;
        auto cell = juce::Rectangle<int>(content.getX() + column * columnWidth, content.getY() + row * rowHeight,
                                         columnWidth, rowHeight);

        knobLabels[index]->setBounds(cell.removeFromBottom(config.getKnobLabelHeight()));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }

    PanelComponent::resized();
}

juce::Point<float> EffectFaceComponent::getNodeCentre(const bool isOutput, const int node) const
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    const int count = juce::jmax(1, isOutput ? info.outputNodes : info.inputNodes);
    const float top = (float) getContentTop();
    const float bodyHeight = (float) getHeight() - top;
    const float radius = (float) config.getNodeRadius();

    // Inset by the radius so the whole circle sits inside the face's bounds and is never clipped.
    const float x = isOutput ? (float) getWidth() - radius - 1.0f : radius + 1.0f;
    return { x, top + bodyHeight * (float) (node + 1) / (float) (count + 1) };
}

std::optional<EffectFaceComponent::NodeHit> EffectFaceComponent::nodeAt(const juce::Point<float> localPoint) const
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    const float reach = (float) config.getNodeRadius() + nodeHitSlop;

    for (const bool isOutput : { false, true })
        for (int node = 0; node < (isOutput ? info.outputNodes : info.inputNodes); ++node)
            if (getNodeCentre(isOutput, node).getDistanceFrom(localPoint) <= reach)
                return NodeHit { { slot, node }, isOutput };

    return std::nullopt;
}

void EffectFaceComponent::setSelected(const bool shouldBeSelected)
{
    if (selected == shouldBeSelected)
        return;

    selected = shouldBeSelected;
    repaint();
}

void EffectFaceComponent::paintOverChildren(juce::Graphics& g)
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    const float radius = (float) config.getNodeRadius();

    for (const bool isOutput : { false, true })
    {
        for (int node = 0; node < (isOutput ? info.outputNodes : info.inputNodes); ++node)
        {
            const bool connected = ! context.patch.getCablesAt({ slot, node }, isOutput).empty();
            g.setColour(colourOf(connected ? config.getNodeConnectedKey() : config.getNodeKey()));
            g.fillEllipse(juce::Rectangle<float>(radius * 2.0f, radius * 2.0f).withCentre(getNodeCentre(isOutput, node)));
        }
    }

    if (isEndpoint())
    {
        auto body = getLocalBounds();
        body.setTop(getContentTop());
        g.setColour(colourOf(config.getVisualizerTextKey()));
        g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(12.0f));
        g.drawText(info.type == EffectType::AudioIn ? "From the generator" : "To the host", body,
                   juce::Justification::centred, false);
    }

    if (canvas != nullptr)
    {
        const auto& keyboard = canvas->getKeyboard();
        const float ring = radius + 3.0f;

        if (const auto source = keyboard.getArmedSource(); source.has_value() && source->slot == slot)
        {
            g.setColour(colourOf(config.getNodeConnectedKey()));
            g.fillEllipse(juce::Rectangle<float>(ring * 2.0f, ring * 2.0f).withCentre(getNodeCentre(true, source->node)));
        }

        if (const auto highlighted = keyboard.getHighlightedNode(); highlighted.has_value() && highlighted->node.slot == slot)
        {
            g.setColour(colourOf(config.getNodeConnectedKey()));
            g.drawEllipse(juce::Rectangle<float>(ring * 2.0f, ring * 2.0f)
                              .withCentre(getNodeCentre(highlighted->isOutput, highlighted->node.node)), 2.0f);
        }
    }

    if (selected)
    {
        g.setColour(colourOf(config.getSelectionKey()));
        g.drawRect(getLocalBounds().toFloat(), config.getSelectionWidth());
    }
}

bool EffectFaceComponent::isHeaderEvent(const juce::MouseEvent& e) const
{
    return getHeader() != nullptr && e.originalComponent == getHeader();
}

void EffectFaceComponent::mouseDown(const juce::MouseEvent& e)
{
    if (isHeaderEvent(e) && onHeaderMouseDown)
        onHeaderMouseDown(e);
}

void EffectFaceComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isHeaderEvent(e) && onHeaderMouseDrag)
        onHeaderMouseDrag(e);
}

void EffectFaceComponent::mouseUp(const juce::MouseEvent& e)
{
    if (isHeaderEvent(e) && onHeaderMouseUp)
        onHeaderMouseUp(e);
}

bool EffectFaceComponent::keyPressed(const juce::KeyPress& key)
{
    return canvas != nullptr && canvas->getKeyboard().keyPressed(key, slot);
}

void EffectFaceComponent::focusGained(const FocusChangeType cause)
{
    PanelComponent::focusGained(cause);

    if (canvas == nullptr)
        return;

    canvas->faceFocused(slot);

    const auto* host = NavigationHost::findFor(*this);

    if (Navigable::isKeyboardActivationInProgress() || (host != nullptr && host->isKeyboardNavigationEnabled()))
        canvas->revealFace(slot);
}

void EffectFaceComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (visualizer != nullptr && e.originalComponent == visualizer.get() && onOpenWindowRequested)
        onOpenWindowRequested();
}

/*
  ==============================================================================

    EffectFaceComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectFaceComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Util/PluginClipboard.h"
#include "Core/Util/StateTransfer.h"
#include "Effects/Patch/EffectPresetTarget.h"
#include "Core/Randomization/Randomization.h"
#include "Effects/Canvas/EffectRandomizer.h"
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

    // Phosphor's power glyph (res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconPower = 0xE3DA;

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

        // Audio In and Audio Out have no settings to copy.
        if (! isEndpoint())
        {
            wireCopyPaste();
            strip->onContextClick = [this, strip](juce::Point<int>) { copyPasteMenu.toggleFor(*strip, strip->getLocalBounds()); };
        }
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

        bypassToggle = std::make_unique<ButtonTextComponent>(config.getBypassKey(), juce::String::charToString(iconPower).toStdString());
        bypassToggle->setTitle("Bypass");
        bypassToggle->onToggle = [this](const bool on) { context.patch.setBypassed(slot, on); };

        if (context.modulation != nullptr)
            bypassToggle->wireModulation(*context.modulation, ModulationTargets::effectBypassTarget(slot));

        ManualAnchor::set(*bypassToggle, ManualAnchors::effectFaceBypass);

        if (strip != nullptr)
            strip->setAccessories({ bypassToggle.get() }, strip->getHeaderHeight());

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

    for (const auto& id : { EffectConfigs::bypassID, EffectConfigs::cablesID })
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
    if (auto* strip = getHeader())
        strip->setTitle(EffectConfigs::instanceName(slot));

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

juce::Point<int> EffectFaceComponent::getFaceSize() const
{
    if (const auto* strip = getHeader(); strip != nullptr && isEndpoint())
    {
        // The widest of the nine, so one digit's width never makes one card narrower than the rest.
        int width = strip->getTitleBlockWidthFor(EffectConfigs::instanceName(EffectConfigs::audioOutSlot()));

        for (int bus = 0; bus < Constants::outputBusCount; ++bus)
            width = juce::jmax(width, strip->getTitleBlockWidthFor(EffectConfigs::instanceName(EffectConfigs::audioInSlot(bus))));

        return { width, strip->getHeaderHeight() };
    }

    return { config.getFaceWidth(), config.getFaceHeight() };
}

juce::Point<float> EffectFaceComponent::getNodeCentre(const bool isOutput, const int node) const
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    const int count = juce::jmax(1, isOutput ? info.outputNodes : info.inputNodes);
    const float top = (float) getContentTop();
    const float bodyHeight = (float) getHeight() - top;
    const float offset = (float) (config.getNodeGap() + config.getNodeRadius());
    const float x = isOutput ? (float) getWidth() + offset : -offset;

    if (isEndpoint())
        return { x, (float) getHeight() / 2.0f };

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
    // A right-click on the header belongs to its Copy / Paste menu rather than to the canvas drag.
    if (isHeaderEvent(e) && onHeaderMouseDown && ! e.mods.isPopupMenu())
        onHeaderMouseDown(e);
}

void EffectFaceComponent::wireCopyPaste()
{
    // One kind for every effect, with the type alongside, so a paste only lands on the same type.
    static const juce::Identifier effectKind { "Effect" };
    static const juce::Identifier typeProperty { "type" };

    const int type = (int) EffectConfigs::typeOfSlot(slot);
    const auto layout = StateTransfer::effectLayout(slot);

    copyPasteMenu.extraNodes = [this]
    {
        return std::vector<MenuNode> { Randomization::folder(EffectRandomizer::hasPresets(slot) ? Randomization::Presets::Available
                                                                                               : Randomization::Presets::Empty) };
    };
    copyPasteMenu.onExtraChosen = [this](const juce::String& id) { EffectRandomizer::perform(id, slot, context, random); };

    copyPasteMenu.canPaste = [type]
    {
        const auto copied = PluginClipboard::getInstance().get(effectKind);
        return copied.isValid() && (int) copied.getProperty(typeProperty, -1) == type;
    };

    copyPasteMenu.onCopy = [this, type, layout]
    {
        juce::ValueTree copied(effectKind, { { typeProperty, type } });
        copied.appendChild(EffectPresetTarget(context.patch, context.parameters, context.domainState, slot).capture(), nullptr);

        if (context.modulation != nullptr)
            copied.appendChild(StateTransfer::captureModulation(layout, context.modulation->getRouter()), nullptr);

        PluginClipboard::getInstance().set(copied);
    };

    copyPasteMenu.onPaste = [this, layout](const bool withModulation)
    {
        if (! copyPasteMenu.canPaste())
            return;

        const auto copied = PluginClipboard::getInstance().get(effectKind);

        // The first child is the preset target's own capture, which loads into any instance of the type.
        EffectPresetTarget(context.patch, context.parameters, context.domainState, slot).apply(copied.getChild(0));

        if (withModulation && context.modulation != nullptr)
            StateTransfer::applyModulation(copied.getChildWithName(StateTransfer::modulationNode), layout,
                                           context.modulation->getRouter(), context.domainState);
    };
}

void EffectFaceComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isHeaderEvent(e) && onHeaderMouseDrag && ! e.mods.isPopupMenu())
        onHeaderMouseDrag(e);
}

void EffectFaceComponent::mouseUp(const juce::MouseEvent& e)
{
    if (isHeaderEvent(e) && onHeaderMouseUp && ! e.mods.isPopupMenu())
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

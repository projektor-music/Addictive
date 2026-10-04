/*
  ==============================================================================

    AhdsrComponent.cpp
    Created: 23 Aug 2026 3:31:07pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AhdsrComponent.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

AhdsrComponent::AhdsrComponent(ConfigKeys::AhdsrType key, ParameterRegistry& registry,
                               ModulationUiState* modulation)
    : PanelComponent(ConfigFactory::getInstance().getAhdsrConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getAhdsrConfig(key))
{
    ManualAnchor::set(*this, ManualAnchors::ampEnv);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Amp Envelope");

    auto& apvts = registry.getAudioProcessorValueTreeState();

    graph = std::make_unique<AhdsrGraphComponent>(config.getGraphKey(), registry);
    ManualAnchor::set(*graph, ManualAnchors::ampEnvGraph);
    addAndMakeVisible(graph.get());

    scrollBar = std::make_unique<ScrollBarHorizontalComponent>(config.getScrollBarKey());
    ManualAnchor::set(*scrollBar, ManualAnchors::ampEnvScroll);
    ManualAnchor::markChrome(*scrollBar);

    // Two one-directional wires rather than a shared model: the graph tells the bar where the view
    // is whenever anything moves it, and a bar drag tells the graph where to go. Neither echoes
    // back, because setViewStart() and setView() are both deliberately silent.
    graph->onViewChanged = [this] { syncScrollBar(); };
    scrollBar->onViewStartChanged = [this](float startMs) { graph->setViewStart(startMs); };

    addAndMakeVisible(scrollBar.get());

    // Name and parameter per column, in the order the stages occur in time. Sustain is the odd one:
    // it is a level rather than a duration, which is why it reads through the decibel label variant
    // while the other four share the millisecond one.
    const std::array<juce::String, StageCount> names { "Attack", "Hold", "Decay", "Sustain", "Release" };
    const std::array<juce::String, StageCount> ids {
        ParameterConfigs::ampEnvAttackID,
        ParameterConfigs::ampEnvHoldID,
        ParameterConfigs::ampEnvDecayID,
        ParameterConfigs::ampEnvSustainID,
        ParameterConfigs::ampEnvReleaseID
    };

    // A third parallel list rather than a lookup from the ID, because a target NUMBER and a parameter
    // ID are two independent frozen things: deriving one from the other is exactly what
    // ModulationTargets refuses to do, and doing it here would reintroduce it one layer up.
    const std::array<ModTarget, StageCount> stageTargets {
        ModTarget::AmpEnv_Attack,
        ModTarget::AmpEnv_Hold,
        ModTarget::AmpEnv_Decay,
        ModTarget::AmpEnv_Sustain,
        ModTarget::AmpEnv_Release
    };

    for (int i = 0; i < StageCount; ++i)
    {
        auto* parameter = apvts.getParameter(ids[(size_t) i]);

        // Dereferenced immediately below, so a missing parameter is a build-time mistake rather
        // than a runtime condition -- it fails here instead of drawing a card wired to nothing.
        jassert(parameter != nullptr);

        const auto fieldKey = (i == Sustain) ? config.getSustainFieldKey() : config.getTimeFieldKey();

        auto& column = columns[(size_t) i];
        // The tempo goes to both, because both can raise the parameter popup and the envelope's
        // four times are the only parameters in the plugin a typed note value means anything on.
        column.knob = std::make_unique<KnobComponent>(config.getKnobKey(), *parameter, &registry.getTempoSource());
        column.name = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), names[(size_t) i]);
        column.editable = std::make_unique<ApvtsEditableParameter>(*parameter);
        column.value = std::make_unique<TextLabelDraggableComponent>(fieldKey, *column.editable,
                                                                     &registry.getTempoSource());

        // The knob and its readout take the SAME target, because they are two controls on one
        // value: a user reaching for either expects the same assignment.
        if (modulation != nullptr)
        {
            column.knob->wireModulation(*modulation, stageTargets[(size_t) i]);
            column.value->wireModulation(*modulation, stageTargets[(size_t) i]);
        }

        addAndMakeVisible(column.knob.get());
        addAndMakeVisible(column.name.get());
        addAndMakeVisible(column.value.get());
    }

    // The three tension knobs have no controls on this card yet, so their targets are unwired. They
    // are declared and bound, so the assignment UI can reach them the moment a control exists.

    // Last in the constructor body, and never from a base: a virtual call during base construction
    // would dispatch to the base's fixed-size getters rather than this class's.
    applyFixedSizeFromConfig();

    syncScrollBar();
}

AhdsrComponent::~AhdsrComponent() = default;

void AhdsrComponent::syncScrollBar()
{
    const auto view = graph->getViewRange();
    scrollBar->setView(view.startMs, view.visibleMs, view.extentMs);
}

void AhdsrComponent::resized()
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // this class places above that Y is treated by the base as sitting inside the header and is
    // hidden, silently and with no error.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    const int graphHeight = juce::roundToInt((float) content.getHeight() * config.getGraphHeightRatio());
    const auto graphArea = content.removeFromTop(graphHeight);

    // Through layoutRow() rather than setBounds() even for a single child, because that call is the
    // one place the editor-wide downscale step is applied. Laying a child out by hand would opt it
    // out of GlobalScaleManager without anything reporting it.
    std::vector<LayoutParticipant*> graphRow { graph.get() };
    layoutRow(graphRow, graphArea);

    // Taken from the knob row's share rather than the graph's, which is what makes it free: the
    // knob is a fixed 44px in a slot that was taller than it needed, so the strip comes out of
    // slack that was doing nothing rather than out of the plotting area.
    const auto scrollBarArea = content.removeFromTop(config.getScrollBarHeight());

    std::vector<LayoutParticipant*> scrollBarRow { scrollBar.get() };
    layoutRow(scrollBarRow, scrollBarArea);

    // The five columns split the remaining width evenly, each flexing because none declares a fixed
    // width -- so the row reflows with the card rather than needing a per-column pixel budget.
    const int columnWidth = content.getWidth() / StageCount;

    for (int i = 0; i < StageCount; ++i)
    {
        auto column = content.removeFromLeft(i == StageCount - 1 ? content.getWidth() : columnWidth);
        auto& parts = columns[(size_t) i];

        // Value first off the bottom, then the name above it, leaving whatever is left for the
        // knob. Sizing the two text rows in pixels and giving the knob the remainder is deliberate:
        // type does not scale with a ratio, but a dial does.
        const auto valueArea = column.removeFromBottom(config.getStageValueHeight());
        const auto nameArea = column.removeFromBottom(config.getStageNameHeight());

        std::vector<LayoutParticipant*> knobRow { parts.knob.get() };
        std::vector<LayoutParticipant*> nameRow { parts.name.get() };
        std::vector<LayoutParticipant*> valueRow { parts.value.get() };

        // Laid out as a COLUMN rather than a row, purely to get the knob centred horizontally.
        // layoutRow() aligns a fixed child on the cross axis only, so a row would centre it
        // vertically and leave it pinned to the left of its column -- five knobs all hugging one
        // side of their slots. In a column the cross axis is the horizontal one, which is the axis
        // that needs centring here.
        layoutRow(knobRow, column, juce::FlexBox::Direction::column, juce::FlexItem::AlignSelf::center);
        layoutRow(nameRow, nameArea);
        layoutRow(valueRow, valueArea);
    }

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();
}

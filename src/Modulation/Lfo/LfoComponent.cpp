/*
  ==============================================================================

    LfoComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LfoComponent.h"

#include <cmath>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/Navigable.h"

#include "Modulation/Lfo/LfoTiming.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The icon typeface's expand glyph, which is what a pop-out button draws. */
    constexpr juce::juce_wchar iconExpand = 0xE136;

    /**
        How often the card polls its two setting entries, as a divisor of the watcher's tick.

        The same divisor every other settings watch in the plugin uses. What it costs is latency
        between a preset load and the two triggers reseeding, which nobody is watching for.
    */
    constexpr int watchRateDivisor = 4;

    /** The labels the timebase dropdown lists, in LfoTimebase's own frozen order. */
    const std::vector<juce::String> timebaseLabels { "Hz", "Beat", "Dotted", "Triplet" };

    /** The labels the trigger dropdown lists, in LfoTrigger's own frozen order. */
    const std::vector<juce::String> triggerLabels { "Note", "Free", "Transport", "Envelope" };

    /**
        `labels`'s index for `id`, or -1.

        The dropdowns are built from labels rather than from ids, so a selection arrives as the label
        itself and the stored number is its position -- which is the one place the frozen enum order
        and the list order have to agree.

        @param labels the list the dropdown was built from.
        @param id     what onSelect handed back.
    */
    int indexOfLabel(const std::vector<juce::String>& labels, const juce::String& id)
    {
        for (int index = 0; index < (int) labels.size(); ++index)
            if (labels[(size_t) index] == id)
                return index;

        return -1;
    }
}

//==============================================================================

LfoComponent::LfoComponent(const ConfigKeys::LfoType key, ParameterRegistry& registry,
                           DomainStateRegistry& domainStateReference, DomainStateWatcher& watcherReference,
                           FloatingLayerComponent& floatingLayerReference,
                           ModulationUiState* modulationState)
    : PanelComponent(ConfigFactory::getInstance().getLfoConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getLfoConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference),
      floatingLayer(floatingLayerReference),
      modulation(modulationState)
{
    ManualAnchor::set(*this, ManualAnchors::lfo);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("LFO");

    curveEntry    = domainState.resolve(DomainStateConfigs::lfo1CurveID);
    timebaseEntry = domainState.resolve(DomainStateConfigs::lfo1TimebaseID);
    triggerEntry  = domainState.resolve(DomainStateConfigs::lfo1TriggerID);
    divisionEntry = domainState.resolve(DomainStateConfigs::lfo1DivisionID);
    gridXEntry    = domainState.resolve(DomainStateConfigs::lfo1GridXID);
    gridYEntry    = domainState.resolve(DomainStateConfigs::lfo1GridYID);
    snapEntry     = domainState.resolve(DomainStateConfigs::lfo1SnapID);

    // A grid binding rather than std::nullopt, which is what gives this editor its control strip and
    // its snapping. The strip's own two fields and its toggle are built by the editor from the keys
    // its config already carries, so this card names none of them.
    const CurveEditorComponent::GridBinding grid { gridXEntry, gridYEntry, snapEntry };

    editor = std::make_unique<CurveEditorComponent>(config.getEditorKey(), domainState, watcher,
                                                    curveEntry, grid);
    addAndMakeVisible(editor.get());

    triggerMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), triggerLabels, 0);
    ManualAnchor::set(*triggerMenu, DomainStateConfigs::lfo1TriggerID);
    triggerMenu->onSelect = [this](const juce::String& id)
    {
        if (const auto index = indexOfLabel(triggerLabels, id); index >= 0)
            domainState.set(triggerEntry, 0, (float) index);
    };
    triggerMenu->setTitle("Trigger");
    addAndMakeVisible(triggerMenu.get());

    timebaseMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), timebaseLabels, 0);
    ManualAnchor::set(*timebaseMenu, DomainStateConfigs::lfo1TimebaseID);
    timebaseMenu->onSelect = [this](const juce::String& id)
    {
        if (const auto index = indexOfLabel(timebaseLabels, id); index >= 0)
            domainState.set(timebaseEntry, 0, (float) index);
    };
    timebaseMenu->setTitle("Timebase");
    addAndMakeVisible(timebaseMenu.get());

    // Both adapters are built once and kept, so a timebase switch rebuilds only the widget over them.
    if (auto* parameter = registry.getAudioProcessorValueTreeState()
                                  .getParameter(ParameterConfigs::lfo1RateID))
        rateEditable = std::make_unique<ApvtsEditableParameter>(*parameter);

    divisionEditable = std::make_unique<DomainStateEditableParameter>(
        domainState, watcher, divisionEntry, 0, "Division",
        ParameterFormats::Unit::Normalised, 0);

    // The stored number is an index into a frozen table, so the field has to show the table's label
    // rather than the index -- "1/8" is what the control means, where "5" is only where it is kept.
    divisionEditable->setTextFormatter([](const float plain)
    {
        const auto index = juce::jlimit(0, LfoTiming::divisionCount - 1, (int) std::lround(plain));

        return juce::String(LfoTiming::divisionNames[(size_t) index]);
    });

    popOutButton = std::make_unique<ButtonIconComponent>(config.getPopOutButtonKey(),
                                                          juce::String::charToString(iconExpand));
    ManualAnchor::set(*popOutButton, ManualAnchors::lfoPopOut);
    popOutButton->onClick = [this] { togglePopOut(); };
    popOutButton->setTitle("Pop Out");
    addAndMakeVisible(popOutButton.get());

    triggerLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Trigger");
    timebaseLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Timebase");
    rateLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Rate");

    addAndMakeVisible(triggerLabel.get());
    addAndMakeVisible(timebaseLabel.get());
    addAndMakeVisible(rateLabel.get());

    // Watched rather than wired to the two menus' own callbacks, so a preset load or a modulator
    // writing the same entry moves the trigger and rebinds the field without either menu knowing
    // this card exists.
    watcher.watch(this, timebaseEntry, watchRateDivisor, [this]
    {
        refreshMenuSelections();
        refreshRateBinding();
    });

    watcher.watch(this, triggerEntry, watchRateDivisor, [this] { refreshMenuSelections(); });

    refreshMenuSelections();
    refreshRateBinding();

    // Last in the constructor body, and never from a base: a virtual call during base construction
    // would dispatch to the base's fixed-size getters rather than this class's.
    applyFixedSizeFromConfig();
}

LfoComponent::~LfoComponent()
{
    // Required in both directions: the watcher stores a bare owner pointer, and the layer holds a
    // window whose content points at entries this card resolved.
    watcher.unwatchAll(this);

    if (const auto existing = floatingLayer.findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
        floatingLayer.close(existing);
}

//==============================================================================

int LfoComponent::currentTimebase() const
{
    return juce::jlimit(0, LfoTiming::timebaseMax,
                        (int) std::lround(domainState.get(timebaseEntry, 0)));
}

void LfoComponent::refreshMenuSelections()
{
    const auto timebase = currentTimebase();
    const auto trigger = juce::jlimit(0, LfoTiming::triggerMax,
                                      (int) std::lround(domainState.get(triggerEntry, 0)));

    // setSelectedId() rather than the constructor's initial index, because this runs again on every
    // outside write -- and it deliberately does not fire onSelect, so pushing a value in cannot loop
    // back into the write that produced it.
    timebaseMenu->setSelectedId(timebaseLabels[(size_t) timebase]);
    triggerMenu->setSelectedId(triggerLabels[(size_t) trigger]);
}

void LfoComponent::refreshRateBinding()
{
    const bool wantsHertz = (LfoTimebase) currentTimebase() == LfoTimebase::Hertz;

    if (rateFieldIsHertz.has_value() && *rateFieldIsHertz == wantsHertz)
        return;

    rateFieldIsHertz = wantsHertz;

    // Destroyed before the replacement is built, because the widget borrows the adapter rather than
    // owning it: two fields alive over one adapter would both be subscribed to it.
    rateField.reset();

    EditableParameter* editable = wantsHertz ? (EditableParameter*) rateEditable.get()
                                             : (EditableParameter*) divisionEditable.get();

    if (editable == nullptr)
        return;

    rateField = std::make_unique<TextLabelDraggableComponent>(config.getRateFieldKey(), *editable);

    // Wired here rather than once at construction, because the widget is rebuilt on every crossing
    // of the Hertz boundary. The TARGET is the same either way: Lfo1_Rate names the LFO's rate, and
    // which of the two adapters is behind the field is a display choice rather than a different value.
    if (modulation != nullptr)
        rateField->wireModulation(*modulation, ModTarget::Lfo1_Rate);

    addAndMakeVisible(rateField.get());

    // Guarded, because the first call comes from the constructor, where a layout pass would run the
    // base's child-visibility sweep over children that have no bounds yet.
    if (! getLocalBounds().isEmpty())
        resized();
}

void LfoComponent::togglePopOut()
{
    // Asked of the layer rather than remembered here, the same way an insert slot asks: this card
    // keeps no window pointer, so there is nothing to invalidate when the user closes the window
    // behind its back -- and pressing the button twice raises the one editor instead of spawning a
    // second.
    if (const auto existing = floatingLayer.findWindowForOwner(this);
        existing != FloatingLayerComponent::invalidWindowId)
    {
        floatingLayer.bringToFront(existing);

        if (Navigable::isKeyboardActivationInProgress())
            floatingLayer.focusWindow(existing);

        return;
    }

    const CurveEditorComponent::GridBinding grid { gridXEntry, gridYEntry, snapEntry };

    auto popOut = std::make_unique<CurveEditorComponent>(config.getEditorKey(), domainState, watcher,
                                                         curveEntry, grid);

    // The title comes from the card's own header config rather than from a second constant, so the
    // window and the card cannot end up naming the LFO two different things.
    const auto& panelConfig = ConfigFactory::getInstance().getPanelConfig(config.getPanelKey());
    const auto title = panelConfig.hasHeader()
        ? ConfigFactory::getInstance().getHeaderConfig(panelConfig.getHeaderKey()).getName()
        : juce::String();

    const auto id = floatingLayer.open(std::move(popOut), title, this);

    // A key press opened it, so the selection follows into the window.
    if (Navigable::isKeyboardActivationInProgress())
        floatingLayer.focusWindow(id);
}

//==============================================================================

void LfoComponent::resized()
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // this class places above that Y is treated by the base as sitting inside the header and is
    // hidden, silently and with no error.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    const int rowHeight = config.getControlRowHeight();
    const int rowGap = config.getControlRowGap();
    const int labelHeight = config.getLabelHeight();

    // The two fixed bands first and the editor second: both are bands of type, and the graph is what
    // absorbs whatever height the card happens to have.
    const auto editorArea = content.removeFromTop(juce::jmax(0, content.getHeight()
                                                                - labelHeight - rowHeight - rowGap));

    content.removeFromTop(rowGap);

    // The label band first, so a column is a label above a control rather than a control with a
    // label somewhere near it -- the arrangement the locked slot's three columns already use.
    const auto labelRow = content.removeFromTop(labelHeight);

    // Through layoutRow() rather than setBounds() even for a single child, because that call is the
    // one place the editor-wide downscale step is applied. Laying a child out by hand would opt it
    // out of GlobalScaleManager without anything reporting it.
    std::vector<LayoutParticipant*> editorRow { editor.get() };
    layoutRow(editorRow, editorArea);

    // On the graph's top-right corner, so the button reads as part of the picture it opens.
    const auto plot = getLocalArea(editor.get(), editor->getPlotBounds());
    const int side = config.getPopOutButtonWidth();

    std::vector<LayoutParticipant*> buttonRow { popOutButton.get() };
    layoutRow(buttonRow, { plot.getRight() - rowGap - side, plot.getY() + rowGap, side, side });

    // Each column takes the x-extent of the grid strip column above it, so the two rows line up down the card.
    const auto columns = editor->getGridColumns();
    const auto columnIn = [this, &columns](const juce::Rectangle<int> band, const int index)
    {
        const auto column = getLocalArea(editor.get(), columns[(size_t) index]);
        return juce::Rectangle<int>(column.getX(), band.getY(), column.getWidth(), band.getHeight());
    };

    std::vector<LayoutParticipant*> triggerLabelRow { triggerLabel.get() };
    std::vector<LayoutParticipant*> timebaseLabelRow { timebaseLabel.get() };
    std::vector<LayoutParticipant*> rateLabelRow { rateLabel.get() };
    layoutRow(triggerLabelRow, columnIn(labelRow, 0));
    layoutRow(timebaseLabelRow, columnIn(labelRow, 1));
    layoutRow(rateLabelRow, columnIn(labelRow, 2));

    std::vector<LayoutParticipant*> triggerRow { triggerMenu.get() };
    std::vector<LayoutParticipant*> timebaseRow { timebaseMenu.get() };
    layoutRow(triggerRow, columnIn(content, 0));
    layoutRow(timebaseRow, columnIn(content, 1));

    if (rateField != nullptr)
    {
        std::vector<LayoutParticipant*> rateRow { rateField.get() };
        layoutRow(rateRow, columnIn(content, 2));
    }

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();
}

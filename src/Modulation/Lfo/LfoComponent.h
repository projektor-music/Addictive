/*
  ==============================================================================

    LfoComponent.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Graphics/Components/CurveEditorComponent.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include "Modulation/Lfo/LfoConfig.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    The LFO's card: a curve editor filling the face, one control row beneath it, and a pop-out button on the graph.

    **The pop-out hosts the same editor component rather than a second one.** Both bind the same
    curve entry, so there is no syncing to get wrong -- the shape the effects patcher's compact face
    and floating window are specified to use, applied to the first device that needs it.

    Its interior uses the modulator cards' shared colour and its outline uses the LFO's type accent,
    which is what identifies the type wherever it is referenced. It does NOT share the modulation
    panel's chrome roles: that sharing is the anchor envelope's protection cue, and a card that can be
    reached and edited like any other must not borrow it.

    **The rate field is REBUILT when the timebase changes, not repointed.** TextLabelDraggableComponent
    borrows an EditableParameter reference rather than owning one, so pointing it at the other adapter
    is not something the widget can be asked to do -- the field is destroyed and remade over whichever
    adapter the timebase names. Both adapters are held for this card's whole life, so the rebuild costs
    a widget rather than a resolve.

    Layout: the grid strip and the plotting area belong to the editor, so they appear in the pop-out
    without this class arranging them twice.

    Call order: as PanelComponent requires, this class's resized() positions its own children first
    and chains to the base last, because the base's child-visibility pass reads the positions this one
    has just set.
*/
class LfoComponent  : public PanelComponent
{
public:
    /**
        Builds the editor, the control row and the pop-out button.

        @param key           which Lfo style to draw with.
        @param registry      supplies the rate parameter. Not retained beyond construction.
        @param domainState   holds the curve, the grid and the three settings. Must outlive this.
        @param watcher       polls the entries so an edit elsewhere redraws. Must outlive this.
        @param floatingLayer where the pop-out opens. Must outlive this.
    */
    LfoComponent(ConfigKeys::LfoType key, ParameterRegistry& registry,
                 DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                 FloatingLayerComponent& floatingLayer, ModulationUiState* modulation = nullptr);

    /** Closes the pop-out and drops this card's watch, both of which outlive it otherwise. */
    ~LfoComponent() override;

    void resized() override;

    /**
        This card's fixed size per axis, forwarded from its own config rather than from the panel's.

        Deliberately overrides PanelComponent's forwarding of the PanelConfig pair, for the reason
        AhdsrComponent's does: the card's size is a property of the card, and reading it from two
        configs would let them disagree.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

private:
    /** Opens the pop-out, or brings the open one forward. What the pop-out button fires. */
    void togglePopOut();

    /** Rebinds the rate slot to the Hz parameter or the division entry, whichever the timebase selects. */
    void refreshRateBinding();

    /** Pushes what the two entries hold onto the two dropdowns' triggers. What their watches fire. */
    void refreshMenuSelections();

    /** Which timebase the entry currently names, clamped into the declared four. */
    [[nodiscard]] int currentTimebase() const;

    // Held by reference so a later style edit is tracked rather than snapshotted, the same way every
    // other configured component holds its config.
    const LfoConfig& config;

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    FloatingLayerComponent& floatingLayer;

    // Null on a card built without one. Held rather than used once, because the rate field is rebuilt
    // every time the timebase crosses the Hertz boundary and each new widget has to be wired again.
    ModulationUiState* modulation = nullptr;

    DomainStateRegistry::Handle curveEntry;
    DomainStateRegistry::Handle timebaseEntry;
    DomainStateRegistry::Handle triggerEntry;
    DomainStateRegistry::Handle divisionEntry;
    DomainStateRegistry::Handle gridXEntry;
    DomainStateRegistry::Handle gridYEntry;
    DomainStateRegistry::Handle snapEntry;

    std::unique_ptr<CurveEditorComponent> editor;
    std::unique_ptr<MenuDropdownComponent> triggerMenu;
    std::unique_ptr<MenuDropdownComponent> timebaseMenu;

    // Both adapters live for this card's life and only the WIDGET is rebuilt over them, so switching
    // timebase never re-resolves a handle or re-registers a watch. Declared before the field that
    // borrows one, so reverse-declaration-order destruction takes the widget and its popup down first.
    std::unique_ptr<ApvtsEditableParameter> rateEditable;
    std::unique_ptr<DomainStateEditableParameter> divisionEditable;
    std::unique_ptr<TextLabelDraggableComponent> rateField;

    std::unique_ptr<ButtonIconComponent> popOutButton;

    // One label per control and none for the pop-out button, which is an icon whose shape is its
    // meaning -- a label under it would name the one control that does not need naming.
    std::unique_ptr<TextLabelStaticComponent> triggerLabel;
    std::unique_ptr<TextLabelStaticComponent> timebaseLabel;
    std::unique_ptr<TextLabelStaticComponent> rateLabel;

    // Which adapter the field is currently built over, so a timebase write that does not cross the
    // Hertz boundary costs nothing. Starts unset, which is what makes the first refresh build one.
    std::optional<bool> rateFieldIsHertz;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LfoComponent)
};

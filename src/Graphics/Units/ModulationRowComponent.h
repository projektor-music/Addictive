/*
  ==============================================================================

    ModulationRowComponent.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>

#include "Core/Parameters/DomainStateEditableParameter.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ModulationRowConfig.h"

#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One assignment's row inside the parameter popup: whose it is, how deep, which way, and a way out.

    **The precise editor to the armed drag's fast path.** The drag sets a depth by feel and the row
    sets it by number, and both land on the same assignment's depth lane -- so the two surfaces
    cannot disagree about what an assignment is.

    Its left edge carries the source's type accent, which is what identifies the modulator here the
    same way the chip and the arc do. Clicking that strip focuses the modulator, which is this row's
    whole contribution to focus.

    **Removal lives here and only here.** No gesture on a control removes an assignment: Shift never
    does, and a depth dragged to exactly zero is a legitimate state that stays. This row's delete
    icon is the one way, which is what makes accidental removal impossible from a mistimed modifier.

    **The depth field has two readings and the unit label switches them.** A percentage says how much
    of the control's travel the modulator covers; the native reading says the same thing in the
    target's own units, and comes from the router because a span in semitones is not something this
    class can produce from a number alone.

    **It addresses its assignment by (source, target, occurrence), not by index.** An index shifts whenever
    another assignment is removed, so a row holding one would edit the wrong assignment after any
    removal anywhere. The one place an index IS used -- the depth adapter, which addresses an entry
    element -- is why the popup rebuilds its whole row list on the assignment entry's watch rather
    than refreshing rows in place.

    Threading: message thread only.

    Ownership & lifetime: owned by the popup and destroyed with it. It holds the state by reference
    and must not outlive it, and it unwatches in its destructor.
*/
class ModulationRowComponent  : public BaseComponent
{
public:
    /**
        Builds the row for one assignment.

        @param key    which ModulationRow style to draw with.
        @param state  supplies the router and the accent colours. Must outlive this.
        @param source     which modulator this row edits.
        @param target     which value the assignment drives.
        @param occurrence which of the modulator's assignments on the target this row edits, 0-based.
    */
    ModulationRowComponent(ConfigKeys::ModulationRowType key, ModulationUiState& state,
                           ModulationSourceId source, ModTarget target, int occurrence);

    /** Drops this row's watch, which the watcher holds as a bare owner pointer. */
    ~ModulationRowComponent() override;

    /** Draws the type-accent strip down the left edge. */
    void paint(juce::Graphics& g) override;

    /** Lays the name, the depth field, the bipolar toggle and the delete icon across the row. */
    void resized() override;

    /** Focuses this row's modulator when the press lands on the accent strip. */
    void mouseDown(const juce::MouseEvent& event) override;

    /**
        Hides this row's delete icon.

        For an assignment that must not be removable -- none is today, and the anchor envelope's
        eventual fixed routing is the case it exists for. Hiding rather than disabling, because
        nothing in the widget library has a disabled state and a control that ignores clicks can be
        re-enabled by accident.

        @param canRemove whether the delete icon is shown.
    */
    void setRemovable(bool canRemove);

    /** Which modulator this row edits, for a popup listing rows in a known order. */
    [[nodiscard]] ModulationSourceId getSource() const noexcept { return source; }

    /** Which of its modulator's assignments on the target this row edits, 0-based. */
    [[nodiscard]] int getOccurrence() const noexcept { return occurrence; }

    /** Whether this row currently shows its delete icon. */
    [[nodiscard]] bool isRemovable() const noexcept { return removable; }

    /** This row's fixed height, forwarded from its config so the popup can size its list. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getRowHeight(); }

    /** Forwards the config's padding key, which insets the controls from the row's edges. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** Re-reads the assignment and pushes it into the toggle and the unit label. What the watch fires. */
    void reloadFromState();

    /** Removes this row's assignment through the router, resolving its index at the moment of the click. */
    void removeAssignment();

    /** The strip down the left edge, in this row's own coordinates. */
    [[nodiscard]] juce::Rectangle<int> getAccentBounds() const;

    /** What the depth field prints, in whichever of the two readings is current. */
    [[nodiscard]] juce::String depthText(float depth) const;

    // Held by reference so a later style edit is tracked rather than snapshotted, the same way every
    // other configured component holds its config.
    const ModulationRowConfig& config;

    ModulationUiState& state;

    ModulationSourceId source;
    ModTarget target;
    const int occurrence;

    // Declared before the field that borrows it, so reverse-declaration-order destruction takes the
    // widget and its popup down first.
    std::unique_ptr<DomainStateEditableParameter> depthEditable;

    std::unique_ptr<TextLabelStaticComponent> sourceName;
    std::unique_ptr<TextLabelDraggableComponent> depthField;
    std::unique_ptr<ButtonTextComponent> bipolarToggle;
    std::unique_ptr<ButtonIconComponent> removeButton;

    // Which of the two readings the depth field prints. Per row rather than per plugin, so a user
    // comparing two modulators on one control can read one as a percentage and one in semitones.
    bool showNativeDepth = false;

    bool removable = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationRowComponent)
};

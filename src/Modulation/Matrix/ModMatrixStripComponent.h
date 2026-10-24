/*
  ==============================================================================

    ModMatrixStripComponent.h
    Created: 24 Oct 2026 6:19:13pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <vector>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Graphics/Units/ConfirmPopupComponent.h"
#include "Modulation/Matrix/ModMatrixAnalyzerComponent.h"
#include "Modulation/Matrix/ModMatrixBlockComponent.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One modulated target's strip: its name, bypass and close-all on top, its assignment blocks in a scrolling body,
    the live analyzer beside them, and the amount scaling all of them in the footer.

    Threading: message thread only.

    Ownership & lifetime: owned by ModMatrixComponent and rebuilt whenever the strip order changes, so it holds
    its strip element and assignment indices only for its own short life. Holds the config and the state by
    reference; both outlive it. Unwatches in its destructor.
*/
class ModMatrixStripComponent final : public BaseComponent,
                                      public juce::DragAndDropTarget
{
public:
    /** Builds the strip for `strip`, a navigation level titled with its target's name. */
    ModMatrixStripComponent(const ModMatrixConfig& config, ModulationUiState& state,
                            const ModulationRouter::OrderedStrip& strip);

    /** Drops this strip's watch, which the watcher holds as a bare owner pointer. */
    ~ModMatrixStripComponent() override;

    /** Which value this strip belongs to. */
    [[nodiscard]] ModTarget getTarget() const noexcept { return target; }

    /** Fills the strip, its header band and its outline. */
    void paint(juce::Graphics& g) override;

    /** Lays the header, the body, the analyzer column and the footer out. */
    void resized() override;

    /** Whether `details` is a chip drag, the only drag a strip takes. */
    bool isInterestedInDragSource(const SourceDetails& details) override;

    /** Adds the dropped modulator to this strip's target. */
    void itemDropped(const SourceDetails& details) override;

    /** Enter while a modulator is armed adds it to this strip's target; otherwise it does nothing and returns false. */
    bool activate() override;

private:
    /** Adds `source` onto this strip's target at 0 depth, unipolar, unless it is already there. */
    void addModulator(ModulationSourceId source);

    /** Re-reads the bypass into its toggle and the strip's opacity. What the watch fires. */
    void reloadFromState();

    /** Raises the close-all confirmation over the window. */
    void beginCloseAll();

    /** The column the analyzer occupies, in this strip's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getAnalyzerBounds() const;

    const ModMatrixConfig& config;
    ModulationUiState& state;
    ModTarget target;

    std::unique_ptr<TextLabelStaticComponent> nameLabel;
    std::unique_ptr<ButtonTextComponent> bypassToggle;
    std::unique_ptr<ButtonIconComponent> closeAllButton;

    std::unique_ptr<ViewportVerticalComponent> body;
    std::unique_ptr<juce::Component> blockList;
    std::vector<std::unique_ptr<ModMatrixBlockComponent>> blocks;
    std::unique_ptr<ModMatrixAnalyzerComponent> analyzer;

    std::unique_ptr<TextLabelStaticComponent> amountLabel;

    // Declared before the field that borrows it; null when the target has no strip element.
    std::unique_ptr<DomainStateEditableParameter> amountEditable;
    std::unique_ptr<TextLabelDraggableComponent> amountField;

    // Kept until the next raise or this strip's destruction, because its own button's click is on the stack when it is answered.
    std::unique_ptr<ConfirmPopupComponent> closeAllConfirm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixStripComponent)
};

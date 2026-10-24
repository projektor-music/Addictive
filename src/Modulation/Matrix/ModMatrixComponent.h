/*
  ==============================================================================

    ModMatrixComponent.h
    Created: 24 Oct 2026 6:27:04pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/Matrix/ModMatrixStripComponent.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    The Assign tab: every modulated parameter as a strip, grouped by its earliest modulator in bar order, in one
    sideways-scrolling row.

    Rebuilt from ModulationRouter::orderedStrips() whenever that answer changes, which covers an assignment or a
    strip appearing, disappearing or moving; a value edit changes no index, so it rebuilds nothing.

    Threading: message thread only.

    Ownership & lifetime: owned by the editor; holds the state by reference and must not outlive it. Unwatches in
    its destructor.
*/
class ModMatrixComponent final : public BaseComponent
{
public:
    /** Resolves `key`'s config and builds the strips for the current assignments; a navigation level titled "Mod Matrix". */
    ModMatrixComponent(ConfigKeys::ModMatrixType key, ModulationUiState& state);

    /** Drops this tab's watches. */
    ~ModMatrixComponent() override;

    /** Gives the viewport the whole tab and lays the strip row out. */
    void resized() override;

private:
    class Content;

    /** One modulator group's horizontal extent in the content, for its label and accent band. */
    struct GroupSpan
    {
        ModulationSourceId source = ModulationSourceId::None;
        int x = 0;
        int width = 0;
    };

    /** Recomputes the strip order and rebuilds when it moved. What both watches fire. */
    void refreshFromState();

    /** Replaces every strip and group label from `model`. */
    void rebuildStrips();

    /** Places the group labels and strips and sizes the content to them. */
    void layoutContent();

    const ModMatrixConfig& config;
    ModulationUiState& state;

    std::vector<ModulationRouter::OrderedStrip> model;
    std::vector<GroupSpan> groupSpans;

    std::unique_ptr<ViewportHorizontalComponent> viewport;
    std::unique_ptr<Content> content;
    std::unique_ptr<TextLabelStaticComponent> emptyLabel;

    std::vector<std::unique_ptr<TextLabelStaticComponent>> groupLabels;
    std::vector<std::unique_ptr<ModMatrixStripComponent>> strips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixComponent)
};

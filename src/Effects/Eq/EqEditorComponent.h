/*
  ==============================================================================

    EqEditorComponent.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Eq/EqBandStripComponent.h"
#include "Effects/Eq/EqCurveEditorComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include <array>
#include <memory>

//==============================================================================
/** The EQ's window: the curve editor (576 x 200) with Output and Gain Scale beside it, the band strip below. Message thread. */
class EqEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    EqEditorComponent(int slot, EffectUiContext& context);

    void resized() override;

    /** The curve and globals column over the strip, with 8 px padding and gap. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int curveWidth = 576, curveHeight = 200, padding = 8, gap = 8;

    std::unique_ptr<EqCurveEditorComponent> curve;
    std::unique_ptr<EqBandStripComponent> strip;
    std::array<std::unique_ptr<KnobComponent>, 2> globals;
    std::array<std::unique_ptr<TextLabelStaticComponent>, 2> globalLabels;
};

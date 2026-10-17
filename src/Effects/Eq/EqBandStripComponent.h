/*
  ==============================================================================

    EqBandStripComponent.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include <array>
#include <memory>

//==============================================================================
/** Eight columns, one per band: On toggle, Type, Slope (cut types only), Placement, then Frequency, Gain and Q knobs. Message thread. */
class EqBandStripComponent final : public BaseComponent
{
public:
    /** Builds the strip for `slot`; `context` must outlive it. */
    EqBandStripComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~EqBandStripComponent() override;

    /** Each column columnWidth wide: four menu rows, then three knob cells. */
    void resized() override;

    /** Four menu rows and three knob cells. */
    [[nodiscard]] int getPreferredHeight() const;

    static constexpr int columnWidth = 72, menuRowHeight = 24, cellHeight = 64, labelHeight = 14;

private:
    /** The toggles and menus show what fx_eq_band holds; Slope shows only for a cut. */
    void refreshFromState();

    /** One band's controls. */
    struct Column
    {
        std::unique_ptr<ButtonTextComponent> enabled;
        std::unique_ptr<MenuDropdownComponent> type, slope, placement;
        std::array<std::unique_ptr<KnobComponent>, 3> knobs;
        std::array<std::unique_ptr<TextLabelStaticComponent>, 3> labels;
    };

    const int slot;
    EffectUiContext& context;
    std::array<Column, EffectConfigs::eqBandCount> columns;
};

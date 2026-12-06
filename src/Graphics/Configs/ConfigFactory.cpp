/*
  ==============================================================================

    ConfigFactory.cpp
    Created: 27 Jun 2026 11:03:15am
    Author:  Projektor

  ==============================================================================
*/

#include "ConfigFactory.h"

//==============================================================================

ConfigFactory::ConfigFactory()
{
    using namespace ConfigKeys;
    using enum StateColorConfig::State;

    // Every emplacement below stays in the same alphabetical order as the key enums it uses.
    // Ordering is the only thing that keeps twenty parallel families navigable here.
    //
    // Colour roles come first because every other family's colour fields are keys into them.
    // Otherwise the order between families does not matter: a parent config holds its children's
    // KEYS rather than their configs, so construction is flat and nothing here depends on
    // anything else here already existing.

    stateColorConfigs.emplace(AhdsrTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(AhdsrTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(AhdsrTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(AhdsrTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    stateColorConfigs.emplace(AhdsrGraphButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(AhdsrGraphButtonIcon_Icon,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(AhdsrGraphButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2));

    stateColorConfigs.emplace(AhdsrGraph_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(AhdsrGraph_Curve,
        StateColorConfig(ColorManager::Color_1));
    // White, not a Foreground role. The node handles are the graph's primary controls and sit
    // directly on top of the curve, so they have to out-contrast it: Foreground_1 (#364450) was
    // tried first and is a dark slate that all but disappears against Color_1's cyan.
    stateColorConfigs.emplace(AhdsrGraph_Handle,
        StateColorConfig(ColorManager::White));
    stateColorConfigs.emplace(AhdsrGraph_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    // Deliberately a different role from the node handles: a tension handle edits the shape of a
    // segment rather than a stage boundary, and the two must not look interchangeable when they
    // sit a few pixels apart on a short stage.
    stateColorConfigs.emplace(AhdsrGraph_TensionHandle,
        StateColorConfig(ColorManager::Color_1));

    // The curve editor's palette deliberately mirrors the envelope graph's, role for role. The two
    // are the same kind of object -- a bent curve with draggable points and mid-segment bend handles
    // -- and a user who has learnt to read one should not have to relearn the other.
    stateColorConfigs.emplace(CurveEditor_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(CurveEditor_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    // Dimmer than the outline, because the grid is a reading aid behind the curve rather than a
    // boundary. Foreground_1 against Background_1 is legible without competing with the line.
    stateColorConfigs.emplace(CurveEditor_Grid,
        StateColorConfig(ColorManager::Foreground_1));
    stateColorConfigs.emplace(CurveEditor_Curve,
        StateColorConfig(ColorManager::Color_1));
    // White for the same reason the envelope graph's node handles are: they sit directly on top of
    // the curve and have to out-contrast it.
    stateColorConfigs.emplace(CurveEditor_Handle,
        StateColorConfig(ColorManager::White));
    stateColorConfigs.emplace(CurveEditor_BendHandle,
        StateColorConfig(ColorManager::Color_1));

    // The same role as the reference grid and therefore the same colour; the two are told apart by
    // the config's snapGridOpacity, not by a second palette entry. A snap grid is the denser of the
    // two and has to sit further back, and a skin that recoloured one would want the other to follow.
    stateColorConfigs.emplace(CurveEditor_SnapGrid,
        StateColorConfig(ColorManager::Foreground_1));

    // The grid strip's two controls are read at a glance and never carry a selected state -- the
    // snap toggle's engaged look comes from ButtonTextConfig's own keys, not from these.
    stateColorConfigs.emplace(CurveEditor_GridStripText,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(CurveEditor_GridStripOutline,
        StateColorConfig(ColorManager::Foreground_2));

    // The groove is the graph's own background, so the bar reads as a continuation of the plotting
    // area rather than as a separate strip laid under it. The thumb carries all three states: at
    // four pixels tall there is no room to change shape, so colour is the only feedback available.
    stateColorConfigs.emplace(AhdsrScrollBarHorizontal_Track,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(AhdsrScrollBarHorizontal_Thumb,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));

    stateColorConfigs.emplace(AhdsrKnob_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(AhdsrKnob_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    // Grey, like every knob's value arc, so the accent always means modulation.
    stateColorConfigs.emplace(AhdsrKnob_ValueDisplay,
        StateColorConfig(ColorManager::Text_alt));

    stateColorConfigs.emplace(ControlBoxSliderHorizontal_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(ControlBoxSliderHorizontal_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ControlBoxSliderHorizontal_ValueDisplay,
        StateColorConfig(ColorManager::Color_1));

    stateColorConfigs.emplace(HarmonicBorderPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(HarmonicBorderPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(HarmonicBorderPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(HarmonicBorderPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(HarmonicBorderPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    stateColorConfigs.emplace(HarmonicBoxSliderVertical_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(HarmonicBoxSliderVertical_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(HarmonicBoxSliderVertical_ValueDisplay,
        StateColorConfig(ColorManager::Color_1));

    // The editor's own background rather than a colour of its own: the wash says "this band is not
    // part of the sounding spectrum", and the nearest thing to that is the surface the spectrum is
    // drawn on. Its strength is authored separately, on HarmonicEditorConfig.
    stateColorConfigs.emplace(HarmonicEditor_Scrim,
        StateColorConfig(ColorManager::Background_2));

    // Deliberately invisible: the content panel is the viewport's scrollable content, not a
    // bordered element of its own. Its background and outline used to duplicate the surrounding
    // HarmonicBorderPanel's, and because they scroll with the content, the inner outline slid out
    // of view the moment the user scrolled away from x=0 -- which read as the real border losing
    // its left edge. A transparent outline is skipped outright by PanelComponent::paint(), and a
    // transparent fill is a no-op, so the border panel behind shows through instead.
    stateColorConfigs.emplace(HarmonicContentPanel_Background,
        StateColorConfig(ColorManager::Transparent));
    stateColorConfigs.emplace(HarmonicContentPanel_OutlineMain,
        StateColorConfig(ColorManager::Transparent));
    stateColorConfigs.emplace(HarmonicContentPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(HarmonicContentPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(HarmonicContentPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    // All three ramps deliberately mirror the preset browser's value-for-value, so the header's
    // close/minimize buttons and the browser's buttons read as one visual family. The keys
    // stay separate on purpose -- the two surfaces are not co-located, so sharing a key would couple
    // them for future restyling rather than merely matching them today.
    stateColorConfigs.emplace(HeaderButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    // Foreground_3 is a hair off Foreground_2, so the outline stays visually put on hover and the icon
    // colour carries the whole pointer cue -- matching the browser exactly. The accent-blue hover this
    // replaced was the last thing separating the two families, and it read as a different skin.
    stateColorConfigs.emplace(HeaderButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(HeaderButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(MainPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(MainPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_1));
    stateColorConfigs.emplace(MainPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(MainPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(MainPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    stateColorConfigs.emplace(ModulationHeader_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(ModulationHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(ModulationHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));

    stateColorConfigs.emplace(ModulationPanel_Background,
        StateColorConfig(ColorManager::Background_3));
    stateColorConfigs.emplace(ModulationPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(ModulationPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ModulationPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(ModulationPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    // Background_1 (#1E2327) against ModulationPanel's Background_3 (#2E3539). The rack has to read
    // as a recess inside the dock rather than as more of the dock, and Background_1 is already the
    // established content-panel grey -- so this is the existing contrast pair, not a new one. Its
    // own keys rather than shared ones, unlike AhdsrPanel below: the rack is meant to look
    // different from the panel, so nothing here is a protection cue to keep in step.
    // The two type accents. A modulator's accent is what identifies its type wherever it is
    // referenced -- on its card's header accent line and on an assignment's chip -- so the two are
    // declared together rather than each beside the thing it colours.
    // One row's four controls. The row's own fill is the popup's, drawn behind it, so the only
    // colour the row itself has is the accent strip -- which comes from the modulator, not a key.
    stateColorConfigs.emplace(ModulationRow_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ModMatrixStrip_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(ModMatrixStrip_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ModMatrixTextLabelStatic_Empty_Text,
        StateColorConfig(ColorManager::Text_alt));
    stateColorConfigs.emplace(ModMatrixTextLabelStatic_Name_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ModMatrixTextLabelStatic_Amount_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ModMatrixAnalyzer_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(ModMatrixAnalyzer_Base,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(ModMatrixAnalyzer_Live,
        StateColorConfig(ColorManager::White));
    stateColorConfigs.emplace(ModulationRowTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(ModulationRowTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(ModulationRowTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header} }));
    stateColorConfigs.emplace(ModulationRowButtonText_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ModulationRowButtonText_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));
    stateColorConfigs.emplace(ModulationRowButtonText_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ModulationRowButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(ModulationRowButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(ModulationRowButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header} }));

    // Header text rather than the accent, because a chip's fill IS the accent: a label in the same
    // colour would vanish into it at full opacity, which is exactly the armed state.
    stateColorConfigs.emplace(ModulationBar_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(ModulationBar_Outline,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(ModulationChip_Text,
        StateColorConfig(ColorManager::Text_header));

    stateColorConfigs.emplace(ModulatorAccent_AmpEnv,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ModulatorAccent_Lfo,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(ModulatorAccent_ModWheel,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ModWheelCurveEditor_Marker,
        StateColorConfig(ColorManager::Text_header));

    // The card's interior is the rack's own background rather than the panel's, which is what makes
    // it read as a thing sitting IN the rack. Its outline matches the anchor card's, as the developer
    // chose; the header's accent line carries the type.
    stateColorConfigs.emplace(LfoPanel_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(LfoPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(LfoPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(LfoPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(LfoPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    stateColorConfigs.emplace(LfoHeader_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(LfoHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));

    stateColorConfigs.emplace(LfoMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(LfoMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Selected} }));
    stateColorConfigs.emplace(LfoMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(LfoMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header} }));
    stateColorConfigs.emplace(LfoMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(LfoMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));

    stateColorConfigs.emplace(LfoTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(LfoTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(LfoTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header} }));


    stateColorConfigs.emplace(ModulatorRackPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(ModulatorRackPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(ModulatorRackPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ModulatorRackPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(ModulatorRackPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    stateColorConfigs.emplace(OscillatorHeader_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(OscillatorHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(OscillatorHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));

    stateColorConfigs.emplace(OscillatorPanel_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(OscillatorPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(OscillatorPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(OscillatorPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(OscillatorPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    // Was a Transparent, outline-only placeholder until 2026-08-27, when the real module replaced
    // it. It now carries the oscillator panel's own fill, so the module reads as part of the
    // generator's surface with its controls outlined on top, rather than as a tile floating on it.
    stateColorConfigs.emplace(OutputSectionPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(OutputSectionPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(OutputSectionPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(OutputSectionPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(OutputSectionPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));
    stateColorConfigs.emplace(OutputClipPanel_Background,
        StateColorConfig(ColorManager::Background_3));
    stateColorConfigs.emplace(OutputClipPanel_OutlineMain,
        StateColorConfig(ColorManager::Transparent));

    // The module's own controls (added 2026-08-27). Several of these resolve to the same palette
    // roles the envelope card's equivalents do, and they are still separate keys: rule 7 shares a
    // colour key only between owners co-located by design, which a modulator card and an
    // oscillator's output module are not.
    // Two tones for one line, which is what makes an empty slot legible as one: a gutter carries
    // the OUTPUT of the slot to its right, so it is dim where nothing acted on the signal. The
    // active tone is the accent rather than a foreground grey, because the up-turn drawn in it is
    // the one part of the picture that says where the signal finally goes.
    stateColorConfigs.emplace(EffectsStrip_Path,
        StateColorConfig(ColorManager::Color_1));

    // The same accent the active flow uses, and deliberately so: the exit is the continuation of
    // that line, so a second tone would read as a different signal rather than the same one leaving.
    // It is a separate key rather than a reuse of EffectsStrip_Path because the two belong to
    // different components -- sharing the key would mean retuning one could not leave the other.
    stateColorConfigs.emplace(Overtone_ExitArrow,
        StateColorConfig(ColorManager::Color_1));

    // The same tone the two top-row panels that DO draw a bottom outline use, because this rule is
    // the continuation of those two edges across the two panels that draw none. A separate key
    // rather than a reach into WaveformDisplayPanel_OutlineMain: sharing one would mean retuning the
    // panel's box moved the generator's own rule with it, and it is turning a panel's outline
    // transparent that broke this line in the first place.
    stateColorConfigs.emplace(Overtone_RowDivider,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(EffectsStrip_PathInactive,
        StateColorConfig(ColorManager::Foreground_2));

    // The locked slot reads as one of six tiles in the chain strip, so its panel takes the same
    // tones the generator's other panels do rather than a colour of its own -- the slot is
    // distinguished by being locked, which its missing buttons already say, not by being tinted.
    // An insert slot shares the locked slot's palette exactly, so the six slots read as one bar
    // rather than as two kinds of tile. Only the two colours the locked slot has no use for are new:
    // a dim label for a target an effect cannot reach, and the "+" an empty slot draws.
    // A floating window is a surface lifted off the interface, so it takes the same palette as a
    // panel rather than a new one -- what says "this is floating" is the header's own floating bar
    // style, which HeaderComponent already draws differently, not a different colour scheme.
    stateColorConfigs.emplace(FloatingWindowPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(FloatingWindowPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(FloatingWindowPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(FloatingWindowPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(FloatingWindowPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    stateColorConfigs.emplace(FloatingWindowHeader_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(FloatingWindowDetachedStrip_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(FloatingWindowHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(FloatingWindowHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));

    stateColorConfigs.emplace(InsertSlotPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(InsertSlotPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(InsertSlotPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(InsertSlotPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(InsertSlotPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    stateColorConfigs.emplace(InsertSlotHeader_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(InsertSlotHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(InsertSlotHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));

    // Latching, so Select is what a target reads as while it is engaged -- the same three-state set
    // the output module's mute and invert toggles use, since they are the same kind of control.
    stateColorConfigs.emplace(InsertSlotButtonText_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(InsertSlotButtonText_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));
    stateColorConfigs.emplace(InsertSlotButtonText_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(InsertSlotTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(InsertSlotTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(InsertSlotTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main));

    // Single-state deliberately: it is not interactive, so a hover or select colour would be a key nothing can reach.
    stateColorConfigs.emplace(InsertSlot_Disabled,
        StateColorConfig(ColorManager::Foreground_2));
    // Hovers like the slot's pop-out outline, so every '+' square reads as a button.
    stateColorConfigs.emplace(InsertSlot_Dummy,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));

    // The LFO's pop-out colours, under the slot's own keys.
    stateColorConfigs.emplace(InsertSlotButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(InsertSlotButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(InsertSlotButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header} }));

    // The effects canvas: its fill, cables, marquee and toasts, then each face's nodes and selection,
    // then the Visualizer every face draws.
    stateColorConfigs.emplace(EffectsCanvas_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(EffectsCanvas_Cable, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(EffectsCanvas_CableSilenced, StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(EffectsCanvas_CableSoloed, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(EffectsCanvas_CableDelete, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(EffectsCanvas_Marquee, StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(EffectsCanvas_Toast, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(EffectsCanvasButtonIcon_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(EffectsCanvasButtonIcon_Icon, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(EffectsCanvasButtonIcon_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(EffectFace_NodeInput, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(EffectFace_NodeOutput, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(EffectFace_NodeHover, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(EffectFace_Selection, StateColorConfig(ColorManager::Color_2));
    stateColorConfigs.emplace(EffectVisualizer_Background, StateColorConfig(ColorManager::Background_3));
    stateColorConfigs.emplace(EffectVisualizer_Trace, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(EffectVisualizer_Grid, StateColorConfig(ColorManager::Foreground_3));
    stateColorConfigs.emplace(EffectVisualizer_Text, StateColorConfig(ColorManager::Text_alt));
    stateColorConfigs.emplace(EffectVisualizer_Tail, StateColorConfig(ColorManager::Foreground_2));

    stateColorConfigs.emplace(HarmonicGlobalsPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(HarmonicGlobalsPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(HarmonicGlobalsPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(HarmonicGlobalsPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(HarmonicGlobalsPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2));

    stateColorConfigs.emplace(HarmonicGlobalsTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(HarmonicGlobalsTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(HarmonicGlobalsTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_alt));

    stateColorConfigs.emplace(HarmonicGlobalsTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    // The locked slot's label colour verbatim on both: a second label colour in one plugin would
    // read as a second kind of label.
    stateColorConfigs.emplace(LfoTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(CurveEditorTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(HarmonicControlTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    // An insert slot's target toggle verbatim, Select entry and all: a latching toggle with no
    // Select colour looks identical latched and unlatched, which is why snap read as doing nothing.
    stateColorConfigs.emplace(CurveEditorSnapButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(CurveEditorSnapButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    // The shared snap toggle's colours, Select entry and all, under the LFO card's own keys so the
    // card's styling can move without dragging the remap editor's with it.
    stateColorConfigs.emplace(LfoSnapButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(LfoSnapButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(OutputKnob_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(OutputKnob_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(OutputKnob_ValueDisplay,
        StateColorConfig(ColorManager::Text_alt));

    stateColorConfigs.emplace(OutputTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(OutputTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(OutputTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_alt));

    stateColorConfigs.emplace(OutputTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    // The only role in this group whose Select state is load-bearing: these two toggles latch, and
    // Select is what a latched one paints. Hover is declared too, because the state ordering puts
    // hover above the latch -- a toggle with no Hover entry would fall back to base while pointed
    // at, which reads as the button going dead rather than as feedback.
    stateColorConfigs.emplace(OutputToggleButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(OutputToggleButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));
    stateColorConfigs.emplace(OutputToggleButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    // Same tone as the controls sitting on it, so the strip reads as one surface carrying outlined
    // controls rather than as a row of separate tiles floating on the header behind them.
    stateColorConfigs.emplace(PresetBrowserComponent_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(PresetBrowserButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PresetBrowserButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(PresetBrowserButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(PresetBrowserMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    // One step lighter than the normal row fill, so the innermost open submenu reads as "where you are
    // now" without introducing a colour the skin does not already contain. Hover/select stay identical,
    // so the depth cue never competes with the pointer cue.
    stateColorConfigs.emplace(PresetBrowserMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Background_2}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PresetBrowserMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(PresetBrowserMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(PresetBrowserMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(PresetBrowserMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));

    // A chip's right-click menu copies the preset browser's list exactly.
    stateColorConfigs.emplace(ModulationChipMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ModulationChipMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Background_2}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ModulationChipMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ModulationChipMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ModulationChipMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(ModulationChipMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));

    // The console's controls copy the preset browser's and the text field's ramps exactly, so the
    // console reads as part of the same interface while keeping keys a skin can retune on their own.
    stateColorConfigs.emplace(ConsoleButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ConsoleButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ConsoleButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ConsoleComponent_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(ConsoleMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ConsoleMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Background_2}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ConsoleMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ConsoleMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ConsoleMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(ConsoleMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ConsoleTextEntry_Background,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(ConsoleTextEntry_Caret,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(ConsoleTextEntry_Outline,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(ConsoleTextEntry_Selection,
        StateColorConfig(ColorManager::Foreground_1));
    stateColorConfigs.emplace(ConsoleTextEntry_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ConsoleTextTerminal_Background,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(ConsoleTextTerminal_Highlight,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ConsoleTextTerminal_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ConsoleTextTerminal_ScrollBar,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ConsoleTextTerminal_Selection,
        StateColorConfig(ColorManager::Foreground_1));
    stateColorConfigs.emplace(ConsoleHeader_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(Manual_Background,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(Manual_Text,
        StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(Manual_Heading,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(Manual_Link,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(Manual_CodeBackground,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(Manual_TableLine,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ManualViewerSidebar_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(ManualViewerButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ManualViewerButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ManualViewerButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ManualTooltip_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ManualOverlay_Outline,
        StateColorConfig(ColorManager::Color_1, { {Hover, ColorManager::Color_2} }));
    stateColorConfigs.emplace(ManualModeButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ManualModeButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ManualModeButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(ConsoleTextTerminal_Text,
        StateColorConfig(ColorManager::Text_main));

    stateColorConfigs.emplace(KeyboardStrip_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(KeyboardStrip_Outline,    StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(PianoKey_White,   StateColorConfig(ColorManager::Text_main, { {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PianoKey_Black,   StateColorConfig(ColorManager::Background_1, { {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PianoKey_Outline, StateColorConfig(ColorManager::Background_3));
    stateColorConfigs.emplace(PianoKey_ScaleMarker, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(KeyboardWheel_Track,   StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(KeyboardWheel_Thumb,
        StateColorConfig(ColorManager::Foreground_3, { {Hover, ColorManager::Text_main}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(KeyboardWheel_Outline, StateColorConfig(ColorManager::Foreground_2));

    // The bend range labels copy the LFO rate field's ramps under their own keys.
    stateColorConfigs.emplace(BendRangeTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(BendRangeTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(BendRangeTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header} }));

    stateColorConfigs.emplace(VoiceKeyboardBox_Background, StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(VoiceKeyboardBox_Outline,    StateColorConfig(ColorManager::Foreground_2));
    // The voice section copies the scale unit's toggle and caption and the LFO's value field, under its own keys.
    stateColorConfigs.emplace(VoiceToggleButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(VoiceToggleButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));
    stateColorConfigs.emplace(VoiceToggleButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    // Its own text key, so the momentary switch reads in the descriptor colour while the two toggles keep theirs.
    stateColorConfigs.emplace(GlideOverlapButton_Text,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(VoiceTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield, { {Hover, ColorManager::Background_3} }));
    stateColorConfigs.emplace(VoiceTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3} }));
    stateColorConfigs.emplace(VoiceTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header} }));
    stateColorConfigs.emplace(VoiceTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    stateColorConfigs.emplace(TabButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(TabButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(TabButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(TabPanel_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(TabPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(TabPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(TabPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(TabPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    // Background_2 rather than the panel tone behind it, so the tuning box reads as its own surface
    // inside the wrapping panel instead of dissolving into it -- the outline alone was carrying that
    // separation before, which is what made the unit look unfinished against a filled neighbour.
    stateColorConfigs.emplace(TuningComponent_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(TuningComponent_Outline,
        StateColorConfig(ColorManager::Foreground_2));

    // The same fill and outline the tuning unit uses, and deliberately its own pair of keys rather
    // than a share of them. Rule 7 shares a colour key only between owners permanently co-located by
    // design; these two are stacked today and either could be moved or restyled alone, so the
    // colours matching is a fact about now rather than a relationship to encode.
    stateColorConfigs.emplace(MusicalScaleComponent_Background,
        StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(MusicalScaleComponent_Outline,
        StateColorConfig(ColorManager::Foreground_2));

    stateColorConfigs.emplace(MusicalScaleTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    // The scale unit's two menus, styled as the waveform display's options menu is: this is a menu
    // of settings opened over a small unit, not a library browser.
    stateColorConfigs.emplace(MusicalScaleMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(MusicalScaleMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Background_2}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(MusicalScaleMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(MusicalScaleMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(MusicalScaleMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(MusicalScaleMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));

    // Select is load-bearing here for the same reason it is on the output module's toggles: this one
    // latches, and Select is what a latched toggle paints. Hover is declared too, because the state
    // ordering puts hover above the latch -- a toggle with no Hover entry falls back to base while
    // pointed at, which reads as the button going dead rather than as feedback.
    stateColorConfigs.emplace(MusicalScaleToggleButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(MusicalScaleToggleButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Color_1} }));
    stateColorConfigs.emplace(MusicalScaleToggleButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    // Background/OutlineMain are Transparent: the tuning wrapping panel is a pure layout wrapper,
    // so the hosting panel's own background shows through and no border is drawn.
    stateColorConfigs.emplace(TuningPanel_Background,
        StateColorConfig(ColorManager::Transparent));
    stateColorConfigs.emplace(TuningPanel_OutlineMain,
        StateColorConfig(ColorManager::Transparent));
    stateColorConfigs.emplace(TuningPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(TuningPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(TuningPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    // The field reuses the same fill and outline roles the read-only value labels use, so an
    // editable field and the label it replaces read as the same control in two states rather than
    // as two different widgets. Caret and selection take Selected, the one role in the palette that
    // already means "this is where you are".
    // Background_popup rather than one of the ordinary panel fills: the popup floats over whatever
    // it was raised from, so it has to read as being in front of that rather than part of it.
    stateColorConfigs.emplace(ParameterPopup_Background,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(ParameterPopup_Outline,
        StateColorConfig(ColorManager::Foreground_2));

    // Three colours down a deliberate ladder -- header, main, alt -- so the eye lands on the name
    // first, the value second and the range last, which is the order they are actually read in.
    stateColorConfigs.emplace(ParameterPopupTextLabelStatic_Name_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(ParameterPopupTextLabelStatic_Range_Text,
        StateColorConfig(ColorManager::Text_alt));

    // Black at the config's opacity rather than a palette fill, so the backdrop dims whatever skin is under it.
    stateColorConfigs.emplace(ChannelStripKnob_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(ChannelStripKnob_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ChannelStripKnob_Value, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(ChannelStripTitle_Text, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ChannelStripLabel_Text, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(ChannelStrip_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(ChannelStrip_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ChannelStrip_Meter, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(MatrixCellButton_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(MatrixCellButton_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(MatrixCellButton_Text, StateColorConfig(ColorManager::Text_alt));
    stateColorConfigs.emplace(MatrixCellField_Background, StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(MatrixCellField_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(MatrixCellField_Text, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(MixMatrix_ModTint, StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(MixMatrix_OutputTint, StateColorConfig(ColorManager::Color_2));
    stateColorConfigs.emplace(MixMatrix_Label, StateColorConfig(ColorManager::Text_main));
    stateColorConfigs.emplace(MixMatrix_DiagonalTint, StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(MixMatrix_LabelEmpty, StateColorConfig(ColorManager::Text_alt));
    stateColorConfigs.emplace(MixMatrix_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(MixMatrix_Outline, StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(MixMatrix_Arrow, StateColorConfig(ColorManager::Text_alt));
    stateColorConfigs.emplace(CardShadow, StateColorConfig(ColorManager::Black));
    stateColorConfigs.emplace(MixMatrix_Glow, StateColorConfig(ColorManager::Color_1));

    stateColorConfigs.emplace(ConfirmPopup_Backdrop,
        StateColorConfig(ColorManager::Black));
    stateColorConfigs.emplace(ConfirmPopup_Background,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(ConfirmPopup_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(ConfirmPopupTextLabelStatic_Message_Text,
        StateColorConfig(ColorManager::Text_header));
    stateColorConfigs.emplace(ConfirmPopupButton_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(ConfirmPopupButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(ConfirmPopupButton_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(TextEntry_Background,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(TextEntry_Caret,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(TextEntry_Outline,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(TextEntry_Selection,
        StateColorConfig(ColorManager::Foreground_1));
    stateColorConfigs.emplace(TextEntry_Text,
        StateColorConfig(ColorManager::Text_main));

    stateColorConfigs.emplace(TuningTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield));
    stateColorConfigs.emplace(TuningTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(TuningTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main));

    stateColorConfigs.emplace(TuningTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main));

    // Was a Transparent, outline-only placeholder from 2026-07-12 until 2026-08-28, when the real
    // block replaced it. It takes the same transition the output module took the day before: the
    // oscillator panel's own fill, so the block reads as part of the generator's surface with its
    // trace drawn on top, rather than as a tile floating on it.
    stateColorConfigs.emplace(WaveformDisplayPanel_Background,
        StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(WaveformDisplayPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(WaveformDisplayPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(WaveformDisplayPanel_Selected,
        StateColorConfig(ColorManager::Selected));
    stateColorConfigs.emplace(WaveformDisplayPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3));

    // Color_1, the same accent the envelope curve is drawn in: both are the one line their widget
    // exists to show, and a reader moving between the two blocks should not have to re-learn which
    // colour means "the thing you are editing".
    stateColorConfigs.emplace(WaveformComputedView_Trace,
        StateColorConfig(ColorManager::Color_1));

    // A foreground role rather than the trace's accent: the line is a rule drawn over the trace, not
    // a second signal.
    stateColorConfigs.emplace(WaveformComputedView_PhaseLine,
        StateColorConfig(ColorManager::Foreground_3));

    // The same accent as the computed trace, and a separate key rather than a shared one: rule 7
    // shares a colour key only between owners co-located by design, and two views the user switches
    // between are not that. They resolve alike today because the two traces are the same KIND of
    // line; restyling one must not silently restyle the other.
    stateColorConfigs.emplace(WaveformMeasuredView_Trace,
        StateColorConfig(ColorManager::Color_1));

    // The spectrum's own three. The curve takes the same accent both waveform traces do -- it is
    // still "the line this view exists to show" -- while the grid and its labels take the panel's
    // own foreground and alt-text roles, so they read as the ruled paper the curve is drawn on
    // rather than as content competing with it.
    stateColorConfigs.emplace(SpectrumMeasuredView_Trace,
        StateColorConfig(ColorManager::Color_1));
    stateColorConfigs.emplace(SpectrumMeasuredView_Grid,
        StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(SpectrumMeasuredView_AxisText,
        StateColorConfig(ColorManager::Text_alt));

    // The options button and the menu it opens. These resolve to the same palette roles the envelope
    // graph's button and the preset browser's menu do, and they are still separate keys: rule 7
    // shares a colour key only between owners co-located by design, which a waveform display and a
    // preset browser are not. Restyling one must not silently restyle the other.
    // Text_main, the tuning and scale labels' colour, so every descriptor label reads alike.
    stateColorConfigs.emplace(WaveformDisplay_Label,
        StateColorConfig(ColorManager::Text_main));

    // The main tab buttons' palette, so a selected view reads like a selected tab.
    stateColorConfigs.emplace(WaveformDisplayButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(WaveformDisplayButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
    stateColorConfigs.emplace(WaveformDisplayButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));

    stateColorConfigs.emplace(WaveformDisplayMenu_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(WaveformDisplayMenu_BackgroundDeepest,
        StateColorConfig(ColorManager::Background_3, { {Hover, ColorManager::Background_2}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(WaveformDisplayMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(WaveformDisplayMenu_Text,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(MenuStepperButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(MenuStepperButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
    stateColorConfigs.emplace(MenuStepperButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));

    stateColorConfigs.emplace(WaveformDisplayMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup));
    stateColorConfigs.emplace(WaveformDisplayMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2));

    // 0.62 of the height to the graph and the rest to the knob row, with the two text rows inside
    // that row sized in pixels because they are type, not proportion -- a name label scaled by a
    // ratio would stop matching its font. Every number here is a first draft for the gate.
    ahdsrConfigs.emplace(Ahdsr,
        AhdsrConfig(AhdsrPanel, AhdsrGraph, AhdsrKnob,
                    AhdsrTextLabelDraggable, AhdsrTextLabelDraggable_Sustain, AhdsrTextLabelStatic,
                    AhdsrScrollBarHorizontal,
                    0.62f, 14, 18, 10,
                    357, 204, AhdsrCard_Padding));

    ahdsrConfigs.emplace(Envelope,
        AhdsrConfig(EnvelopePanel, AhdsrGraph, AhdsrKnob,
                    AhdsrTextLabelDraggable, AhdsrTextLabelDraggable_Sustain, AhdsrTextLabelStatic,
                    AhdsrScrollBarHorizontal,
                    0.57f, 14, 18, 10,
                    357, 204, EnvelopeCard_Padding));

    // Most numbers here are still first drafts for the interface-approval gate rather than settled
    // values. The two describing the horizontal axis are the ones worth understanding, and they are
    // in different units. 80px of sustain plateau is a width with no duration behind it, since
    // sustain has none; it was widened from 40 at the gate because sustain is where a held note
    // actually lives, so the one segment that is the sound rather than a transition should not be
    // drawn as the narrowest thing on the graph. 2000ms is how much time the axis spans before the
    // user zooms -- long enough that an ordinary envelope does not fill the graph, short enough
    // that one is not a sliver. The 27px button is 1.5x its original 18: the fit action is the only
    // control on the graph that is not a handle, and at 18 it read as an ornament rather than
    // something to press.
    ahdsrGraphConfigs.emplace(AhdsrGraph,
        AhdsrGraphConfig(AhdsrGraph_Background, AhdsrGraph_Outline, AhdsrGraph_Curve,
                         AhdsrGraph_Handle, AhdsrGraph_TensionHandle, AhdsrGraphButtonIcon,
                         1.0f, 2.0f, 0.18f,
                         4.0f, 3.0f, 9.0f, 5.0f,
                         80, 2000.0f, 0.5f, 27,
                         std::nullopt, AhdsrGraph_Padding));

    // Every stroke and radius here is the envelope graph's own number, deliberately. The two are the
    // same kind of object and sit in the same plugin; a curve editor that drew its handles a pixel
    // larger for no reason would read as a different control. The two numbers that are NOT shared
    // are the ones the shapes genuinely differ on: 10px of padding rather than 8, because a remap's
    // endpoints are pinned exactly to the axis ends where an envelope's first node is not, and 256
    // samples of curve resolution, which has no envelope-graph counterpart at all -- that graph
    // samples per stage where this one samples across one continuous axis. 256 is a count rather
    // than a pixel step so a paint costs the same however wide the window is dragged.
    curveEditorConfigs.emplace(RemapCurveEditor,
        CurveEditorConfig(CurveEditor_Background, CurveEditor_Outline, CurveEditor_Grid,
                          CurveEditor_Curve, CurveEditor_Handle, CurveEditor_BendHandle,
                          1.0f, 1.0f, 2.0f, 0.18f,
                          4.0f, 3.0f, 9.0f, 256,
                          CurveEditor_SnapGrid, 1.0f, 0.25f, 0,
                          CurveEditorTextLabelDraggable, CurveEditorSnapButton,
                          std::nullopt, CurveEditor_Padding,
                          CurveEditorTextLabelStatic, 11));

    // Every curve style number is the remap editor's, for the reason that one shares the envelope
    // graph's: two drawable curves in one plugin that looked different would read as different
    // controls. The strip's two fields and toggle take the LFO card's styling instead, so the card's
    // two rows of controls read alike. The other number that differs is the 22px grid strip, which the remap editor has none of -- an LFO's
    // axis is a cycle and divides evenly, where a logarithmic harmonic axis has nothing to divide.
    // 22 and not 16 because it is the card's own control row height: the strip and the row below the
    // graph read as the same kind of row only while they are the same height. The strip is 33: 22 of
    // control row under 11 of label band, the same two bands the card's own bottom row is built from.
    curveEditorConfigs.emplace(LfoCurveEditor,
        CurveEditorConfig(CurveEditor_Background, CurveEditor_Outline, CurveEditor_Grid,
                          CurveEditor_Curve, CurveEditor_Handle, CurveEditor_BendHandle,
                          1.0f, 1.0f, 2.0f, 0.18f,
                          4.0f, 3.0f, 9.0f, 256,
                          CurveEditor_SnapGrid, 1.0f, 0.25f, 22 + 11,
                          LfoTextLabelDraggable, LfoSnapButton,
                          std::nullopt, LfoCurveEditor_Padding,
                          CurveEditorTextLabelStatic, 11));

    // The LFO's graph style under its own padding key; the card builds it with no grid, so the grid fields go unread.
    curveEditorConfigs.emplace(ModWheelCurveEditor,
        CurveEditorConfig(CurveEditor_Background, CurveEditor_Outline, CurveEditor_Grid,
                          CurveEditor_Curve, CurveEditor_Handle, CurveEditor_BendHandle,
                          1.0f, 1.0f, 2.0f, 0.18f,
                          4.0f, 3.0f, 9.0f, 256,
                          CurveEditor_SnapGrid, 1.0f, 0.25f, 22 + 11,
                          LfoTextLabelDraggable, LfoSnapButton,
                          std::nullopt, ModWheelCurveEditor_Padding,
                          CurveEditorTextLabelStatic, 11));

    // 204 square: the anchor card's height, so the dock's arithmetic is unchanged.
    modWheelConfigs.emplace(ModWheel,
        ModWheelConfig(ModWheelPanel, ModWheelCurveEditor, ModWheelCurveEditor_Marker, 6.0f, 204, 204));

    // A 22px control row and the editor takes the rest -- one row of widgets and nothing more,
    // because the card's object is the curve. 4px of gap, used both between the row and the graph
    // and between the row's own three controls, so the row reads as three controls rather than one
    // bar. The three controls line up under the grid strip's columns.
    lfoConfigs.emplace(Lfo,
        LfoConfig(LfoPanel, LfoCurveEditor, LfoMenuDropdown, LfoTextLabelDraggable, 22, 4, 320, 204, LfoCard_Padding,
                  LfoTextLabelStatic, 11));

    // The chip is inset 3px on every side of the bar's 20px box. The width is what "Transport" needs at
    // 12px before it starts eliding, since the longest word a chip will carry is a modulator's name.
    modulationChipConfigs.emplace(ModulationChip,
        ModulationChipConfig(ModulationChip_Text, FontManager::Main, 12, 1.0f, 3.0f,
                             0.85f, 0.25f, 0.12f, ModulationChipMenuDropdown,
                             std::nullopt, 14, ModulationChip_Margin));

    // 22px rows: the popup's own value row is 44% of 120px, so a row half that reads as a list
    // BELOW the value rather than as a second value row competing with it. The controls are cut to
    // their minimum so the source name keeps 53px: "-100.0 %" on the depth, and the polarity and remove
    // buttons are matching 22px squares.
    modulationRowConfigs.emplace(ModulationRow,
        ModulationRowConfig(ModulationRowTextLabelStatic, ModulationRowTextLabelDraggable,
                            ModulationRowBipolarButton, ModulationRowButtonIcon,
                            3, 56, 22, 22, 22, ModulationRow_Padding));

    modulationBarConfigs.emplace(ModulationBar,
        ModulationBarConfig(ModulationChip, ModulationBar_Background, ModulationBar_Outline, 84, 3, 1.0f, 0.0f,
                            ModulationBar_Padding));

    // A card is 100 wide: 92 of content inside a 4 px inset, which a block's 61 px depth field, a 3 px gap and an 18 px
    // button fill between its 5 px paddings.
    modMatrixConfigs.emplace(ModMatrix,
        ModMatrixConfig(ModMatrixViewportHorizontal, ModMatrixBodyViewport, ModMatrixTextLabelStatic_Empty,
                        ModMatrixStrip_Background, ModMatrixStrip_Outline, ModMatrixTextLabelStatic_Name,
                        ModMatrixCardButton, ModMatrixCardButtonIcon,
                        ModMatrixTextLabelStatic_Amount, ModulationRowTextLabelDraggable,
                        ModMatrixTextLabelStatic_BlockName, ModMatrixTextLabelDraggable_Depth,
                        ModMatrixPolarityButton, ModMatrixCardButtonIcon, ModMatrixBlock_Padding, ModMatrixAddMenuDropdown,
                        ModMatrixAnalyzer_Background, ModMatrixAnalyzer_Base, ModMatrixAnalyzer_Live,
                        8, 100, 4, 48, 3, 47, 3, 18, 14, 18, 24, 53, 10, 2.0f,
                        1.0f, 0.12f, 0.5f, 0.45f));

    boxSliderHorizontalConfigs.emplace(ControlBoxSliderHorizontal,
        BoxSliderHorizontalConfig(ControlBoxSliderHorizontal_Background, ControlBoxSliderHorizontal_Outline,
                                  ControlBoxSliderHorizontal_ValueDisplay, 1.0f, false, false, 150,
                                  std::nullopt, std::nullopt, ControlBoxSliderHorizontal_Margin));

    boxSliderVerticalConfigs.emplace(HarmonicBoxSliderVertical,
        BoxSliderVerticalConfig(HarmonicBoxSliderVertical_Background, HarmonicBoxSliderVertical_Outline,
                                HarmonicBoxSliderVertical_ValueDisplay, 1.0f, false, false, 75));

    // A 270-degree sweep with its gap at the bottom: the track runs from 1.2*pi to 2.8*pi, which is
    // seven o'clock round to five o'clock. Those two numbers are JUCE's own rotary defaults, and the
    // gap is what makes minimum and maximum visually distinct -- a full circle leaves them touching,
    // so a knob at 0 and a knob at 1 read the same at a glance.
    //
    // The angles, the 44px size and the sensitivity are all a starting point to react to rather than
    // settled values; this is the first rotary control in the plugin and nothing has judged it in
    // place yet.
    knobConfigs.emplace(AhdsrKnob,
        KnobConfig(AhdsrKnob_Background, AhdsrKnob_Outline, AhdsrKnob_ValueDisplay,
                   1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f,
                   false, false, 150,
                   34, 34, AhdsrKnob_Margin));

    // The output module's level knob. It began as a copy of the envelope's, on the reasoning that it
    // is the same control doing the same job; the two sizes diverged on 2026-09-04, which is exactly
    // the divergence the duplicated numbers were kept separate for. 60 rather than 44 because the
    // knob is the module's primary control and read too small beside its three stacked rows -- and
    // it is what the module's controlWidth is set to line those rows up with.
    knobConfigs.emplace(ChannelStripKnob,
        KnobConfig(ChannelStripKnob_Background, ChannelStripKnob_Outline, ChannelStripKnob_Value, 1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, false, false, 150, 36, 36));

    knobConfigs.emplace(ChannelStripPanKnob,
        KnobConfig(ChannelStripKnob_Background, ChannelStripKnob_Outline, ChannelStripKnob_Value, 1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true, false, 150, 36, 36));

    knobConfigs.emplace(MatrixDetuneKnob,
        KnobConfig(ChannelStripKnob_Background, ChannelStripKnob_Outline, ChannelStripKnob_Value, 1.0f, 2.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, false, false, 150, 18, 18));

    knobConfigs.emplace(OutputKnob,
        KnobConfig(OutputKnob_Background, OutputKnob_Outline, OutputKnob_ValueDisplay,
                   1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f,
                   false, false, 150,
                   60, 60, OutputKnob_Margin));

    // The effect face's and node popup's knobs: the output knob's style at the footprints a 176px
    // face's 2x2 grid and a 30px popup row leave room for.
    knobConfigs.emplace(EffectFaceKnob,
        KnobConfig(OutputKnob_Background, OutputKnob_Outline, OutputKnob_ValueDisplay,
                   1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f,
                   false, false, 150,
                   40, 40, OutputKnob_Margin));

    knobConfigs.emplace(NodePopupKnob,
        KnobConfig(OutputKnob_Background, OutputKnob_Outline, OutputKnob_ValueDisplay,
                   1.0f, 3.0f,
                   juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f,
                   false, false, 150,
                   28, 28, OutputKnob_Margin));

    faderConfigs.emplace(ChannelStripFader,
        FaderConfig(ChannelStrip_Outline, ChannelStrip_Meter, ChannelStrip_Background, ChannelStrip_Outline,
                    4, 10, 22, std::nullopt, std::nullopt));

    // 4px drawn inside a 10px component, and the gap between those two numbers is the design rather
    // than a leftover: the bar has to be unobtrusive under the graph and still land under a pointer.
    // The 18px thumb floor keeps both 6px zoom handles and a 6px thumb between them grabbable at deep
    // zoom, where its proportional width would otherwise fall below a pixel.
    scrollBarHorizontalConfigs.emplace(AhdsrScrollBarHorizontal,
        ScrollBarHorizontalConfig(AhdsrScrollBarHorizontal_Track, AhdsrScrollBarHorizontal_Thumb,
                                  4.0f, 2.0f, 18.0f,
                                  std::nullopt, std::nullopt, std::nullopt, std::nullopt, 6.0f));

    // Shares the envelope bar's colour roles and sizes, without handles: a rack only scrolls.
    scrollBarHorizontalConfigs.emplace(ModulatorRackScrollBarHorizontal,
        ScrollBarHorizontalConfig(AhdsrScrollBarHorizontal_Track, AhdsrScrollBarHorizontal_Thumb,
                                  4.0f, 2.0f, 18.0f));

    // Margins ADD rather than collapse (settled 2026-07-30), so two adjacent siblings each contribute
    // one edge. The outline is drawn CENTRED on the border box, though, so half its width bleeds back
    // out into the margin on each side -- the visible gap is (2 * edge) - outlineWidth, not 2 * edge.
    // At the 2.0f outline these two carry, an edge of 3 renders a 4px gap between every button and the
    // dropdown, and a 2px inset at the row's own outer ends. An edge of 1 would render them touching.
    //
    // Vertical is 0 deliberately -- the buttons take their square side length from the bar's full
    // height, so any vertical margin would shrink them rather than space them.
    // Left edge only, on both: the inset of a text label from the box it is drawn in. These two
    // replaced a textOffset int that each config carried separately -- same concept, same value,
    // now the same vocabulary. HeaderConfig keeps its own textOffset deliberately: there the number
    // is both a rectangle's X and a term in a width sum, so it is not the same concept wearing the
    // same name.
    // The first margin authored on a widget outside the BaseComponent hierarchy (2026-08-20). A
    // juce::Slider could not carry one at all until LayoutParticipant gave the two orphan families
    // the box model, so this entry is the visible proof that the extraction reaches real widgets.
    edgeConfigs.emplace(AhdsrCard_Padding, EdgeConfig(6));
    edgeConfigs.emplace(AhdsrTextLabelDraggable_Margin, EdgeConfig(1, 3, 1, 3));
    edgeConfigs.emplace(AhdsrTextLabelStatic_Margin, EdgeConfig(1, 2, 1, 2));
    edgeConfigs.emplace(AhdsrGraphButtonIcon_Margin, EdgeConfig(3));
    // Padding rather than margin, so a handle at full level or the right end is drawn whole; none at
    // the bottom, so the floor meets the scrollbar, and none at the left, so the curve starts at the corner.
    edgeConfigs.emplace(AhdsrGraph_Padding, EdgeConfig(8, 8, 0, 0));
    edgeConfigs.emplace(AhdsrPanel_Padding, EdgeConfig(0, 0, 3, 0));
    edgeConfigs.emplace(CurveEditor_Padding, EdgeConfig(10));
    edgeConfigs.emplace(LfoCurveEditor_Padding, EdgeConfig(5, 10, 5, 10));
    edgeConfigs.emplace(ModWheelCurveEditor_Padding, EdgeConfig(5, 10, 5, 10));
    edgeConfigs.emplace(ModulationRow_Padding, EdgeConfig(6, 2));
    edgeConfigs.emplace(ModulationRowTextLabelDraggable_Margin, EdgeConfig(2));
    edgeConfigs.emplace(ModulationRowButtonText_Margin, EdgeConfig(2));
    edgeConfigs.emplace(ModulationRowButtonIcon_Margin, EdgeConfig(2));
    edgeConfigs.emplace(ModulationBar_Padding, EdgeConfig(12, 3));
    // No margin: the bar centres each chip in its slot, so a margin would only push it off centre.
    edgeConfigs.emplace(ModulationChip_Margin, EdgeConfig(0));
    // The card's sides keep their inset and its vertical bands give theirs to the graph.
    edgeConfigs.emplace(LfoCard_Padding, EdgeConfig(4, 8, 4, 8));
    edgeConfigs.emplace(EnvelopeCard_Padding, EdgeConfig(4));
    edgeConfigs.emplace(LfoTextLabelDraggable_Margin, EdgeConfig(2));
    edgeConfigs.emplace(LfoMenuDropdown_Margin, EdgeConfig(2));
    edgeConfigs.emplace(AhdsrKnob_Margin, EdgeConfig(2));

    // The module's four bands. The toggles carry the widest margin of the group because they sit
    // side by side: their margins meet in the middle of the row, so the visible gap between the two
    // buttons is twice this number rather than equal to it.
    // 2px, and only so the six slots do not sit flush against the generator panel's own border.
    // The strip's real spacing is its gutters, which are layout numbers rather than a box-model band.
    edgeConfigs.emplace(EffectsStripComponent_Padding, EdgeConfig(2));

    // 5px of padding rather than the output module's 8: the slot is 76px tall and 18 of that is now
    // the reserved flow band rather than a header, so every pixel the padding takes still comes
    // straight out of the one group of rows it contains. 2px margins match the fields the output
    // module uses at a similar size.
    edgeConfigs.emplace(FloatingWindowComponent_Padding, EdgeConfig(6));
    edgeConfigs.emplace(InsertSlotComponent_Padding, EdgeConfig(5));
    edgeConfigs.emplace(InsertSlotButtonText_Margin, EdgeConfig(2));
    edgeConfigs.emplace(InsertSlotButtonIcon_Margin, EdgeConfig(2));
    edgeConfigs.emplace(EffectsCanvasButtonIcon_Margin, EdgeConfig(3));
    edgeConfigs.emplace(MenuStepperButtonIcon_Margin, EdgeConfig(1, 0));
    edgeConfigs.emplace(InsertSlotTextLabelDraggable_Margin, EdgeConfig(0));
    edgeConfigs.emplace(HarmonicGlobalsTextLabelDraggable_Margin, EdgeConfig(2));
    edgeConfigs.emplace(HarmonicGlobalsTextLabelStatic_Margin, EdgeConfig(2, 0));
    edgeConfigs.emplace(LfoTextLabelStatic_Margin, EdgeConfig(2, 0));
    edgeConfigs.emplace(CurveEditorTextLabelStatic_Margin, EdgeConfig(2, 0));

    edgeConfigs.emplace(OutputKnob_Margin, EdgeConfig(4));
    edgeConfigs.emplace(OutputSectionComponent_Padding, EdgeConfig(8));
    edgeConfigs.emplace(OutputClipPanel_Padding, EdgeConfig(4, 3));

    // Vertical room for a peak to be drawn whole. In normalised mode the trace touches the top
    // and bottom of the content box exactly, so with no padding a full-amplitude sample would be
    // stroked half outside the border -- the same reason the envelope graph carries one.
    edgeConfigs.emplace(WaveformDisplay_Padding, EdgeConfig(6));
    edgeConfigs.emplace(WaveformDisplayButtonIcon_Margin, EdgeConfig(0));
    edgeConfigs.emplace(WaveformDisplayMenuItem_Padding, EdgeConfig(0, 0, 0, 6));
    edgeConfigs.emplace(ModulationChipMenuItem_Padding, EdgeConfig(0, 0, 0, 6));
    edgeConfigs.emplace(OutputTextLabelDraggable_Margin, EdgeConfig(2));
    edgeConfigs.emplace(OutputTextLabelStatic_Margin, EdgeConfig(2));
    edgeConfigs.emplace(EffectFaceTextLabelStatic_Margin, EdgeConfig(2, 0));
    edgeConfigs.emplace(ModMatrixBlock_Padding, EdgeConfig(4, 5, 4, 5));
    edgeConfigs.emplace(ModMatrixTextLabelStatic_Margin, EdgeConfig(2, 0));
    edgeConfigs.emplace(OutputToggleButton_Margin, EdgeConfig(3));
    edgeConfigs.emplace(ControlBoxSliderHorizontal_Margin, EdgeConfig(2));
    edgeConfigs.emplace(MenuDropdown_Padding, EdgeConfig(5, 0));
    edgeConfigs.emplace(MenuItem_Padding, EdgeConfig(0, 0, 0, 6));
    edgeConfigs.emplace(PresetBrowserMenuDropdown_Padding, EdgeConfig(0, 0, 0, 7));

    // Top edge only: the gap between a panel's header strip and its content. The other three are
    // zero because a panel's content currently spans its full width and reaches its bottom edge --
    // they are authorable the day that changes, which is the point of using an EdgeConfig for what
    // is presently one number.
    edgeConfigs.emplace(Panel_Padding, EdgeConfig(3, 0, 0, 0));

    edgeConfigs.emplace(PresetBrowserButtonIcon_Margin, EdgeConfig(1, 0));
    edgeConfigs.emplace(PresetBrowserMenuDropdown_Margin, EdgeConfig(1, 0));


    // The tuning unit's three edge values, authored together because they only make sense together.
    // Neither of its child types bleeds: the descriptors draw no outline at all, and the draggable
    // fields use drawRect, which fills its four edge bands INSIDE the rectangle rather than stroking
    // a path centred on it. So here the visible gap is a plain (2 * edge), with no outline term.
    //
    // A horizontal edge of 2 renders 4px between any two side-by-side children. That replaces a
    // former uniform 3px, which margins cannot express symmetrically -- it would need 1.5 per side --
    // so 4 was chosen over 2 to match the preset browser's own gap.
    //
    // VERTICAL is 1, not 2, and that asymmetry is load-bearing (2026-08-07). The right column stacks
    // four elements in a 60px unit, so vertical pixels are the scarce resource and horizontal ones
    // are not. Since textHeight is capped by the content box, every vertical margin pixel is taken
    // directly out of a font size: dropping 2 to 1 returns 2px of content height to every child.
    // That is what makes the descriptors legible without shrinking the value fields, which keep
    // their size because their bounds lost exactly what their margin gave back.
    //
    // The unit's padding is 1 rather than 2 because an outer inset is padding PLUS one child margin,
    // not a sum of two margins. Its right edge used to be 8px, an accident of the column-split
    // arithmetic rather than a chosen value; normalising it was a deliberate visual change.
    edgeConfigs.emplace(TuningComponent_Padding, EdgeConfig(1));

    // 1 on every edge, matching TuningComponent_Padding exactly. The vertical halves MUST match: the
    // two units are the same authored height and divide their content into the same number of rows,
    // so equal padding is what makes their rows land on one pitch. Written as its own key rather
    // than shared, because a shared key would make restyling one silently restyle the other.
    edgeConfigs.emplace(MusicalScaleComponent_Padding, EdgeConfig(1));
    edgeConfigs.emplace(MusicalScaleTextLabelStatic_Margin, EdgeConfig(2, 1));

    // HORIZONTAL first, then vertical -- EdgeConfig's two-value form diverges from CSS on purpose.
    // Identical to the label and menu margins above, so all three rows inset the same way and the
    // two toggles line up with the two dropdowns exactly.
    //
    // It was 20 on the sides for one day, when the toggle was a single control running the whole
    // row and the wide margin was the only thing stopping it reading as a bar. The descriptor column
    // and the even split now do that structurally, so the margin goes back to being spacing rather
    // than layout -- and 20 a side would leave each half of the band too narrow for its label.
    // The 2px between the two toggles is their adjacent margins meeting, which is how every gap in
    // this codebase is made.
    edgeConfigs.emplace(MusicalScaleToggleButton_Margin, EdgeConfig(2, 1));
    edgeConfigs.emplace(MusicalScaleMenuDropdown_Margin, EdgeConfig(2, 1));
    edgeConfigs.emplace(MusicalScaleMenuDropdown_Padding, EdgeConfig(0, 0, 0, 5));
    edgeConfigs.emplace(MusicalScaleMenuItem_Padding, EdgeConfig(0, 0, 0, 6));
    // Padding wider on the left than the right: the text is left-aligned, so the caret sits at its
    // leading edge, and a caret drawn hard against the outline reads as a rendering fault rather
    // than as a cursor. Four-value order is clockwise from the top, so this is left 3, right 2.
    edgeConfigs.emplace(ParameterPopup_Padding, EdgeConfig(6));
    edgeConfigs.emplace(ConfirmPopup_Padding, EdgeConfig(10));

    edgeConfigs.emplace(TextEntry_Margin, EdgeConfig(1, 2));
    edgeConfigs.emplace(TextEntry_Padding, EdgeConfig(1, 2, 1, 3));

    edgeConfigs.emplace(ConsoleButtonIcon_Margin, EdgeConfig(1, 2));
    edgeConfigs.emplace(ConsoleComponent_Padding, EdgeConfig(4));
    edgeConfigs.emplace(ConsoleMenuButtonIcon_Margin, EdgeConfig(2));
    edgeConfigs.emplace(ConsoleMenuItem_Padding, EdgeConfig(0, 0, 0, 6));
    edgeConfigs.emplace(ConsoleTextEntry_Margin, EdgeConfig(1, 2));
    edgeConfigs.emplace(ConsoleTextEntry_Padding, EdgeConfig(1, 2, 1, 3));
    edgeConfigs.emplace(ConsoleTextTerminal_Padding, EdgeConfig(4));
    edgeConfigs.emplace(Manual_Padding, EdgeConfig(10));
    edgeConfigs.emplace(ManualModeButtonIcon_Margin, EdgeConfig(1, 0));
    edgeConfigs.emplace(KeyboardStrip_Padding, EdgeConfig(4));
    edgeConfigs.emplace(BendRangeTextLabelDraggable_Margin, EdgeConfig(2));
    edgeConfigs.emplace(VoiceToggleButton_Margin, EdgeConfig(2, 1));
    edgeConfigs.emplace(VoiceTextLabelDraggable_Margin, EdgeConfig(2, 1));
    edgeConfigs.emplace(VoiceTextLabelStatic_Margin, EdgeConfig(2, 1));

    edgeConfigs.emplace(TuningTextLabelDraggable_Margin, EdgeConfig(2, 1));
    edgeConfigs.emplace(TuningTextLabelStatic_Margin, EdgeConfig(2, 1));

    buttonIconConfigs.emplace(ModulationRowButtonIcon,
        ButtonIconConfig(ModulationRowButtonIcon_Background, ModulationRowButtonIcon_Outline,
                         ModulationRowButtonIcon_Icon, FontManager::Main, 11, 1.0f, 2.0f,
                         std::nullopt, std::nullopt, ModulationRowButtonIcon_Margin));

    buttonIconConfigs.emplace(VoiceKeyboardButtonIcon,
        ButtonIconConfig(VoiceToggleButton_Background, VoiceToggleButton_Outline, VoiceToggleButton_Text,
                         FontManager::Icon, 14, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, VoiceToggleButton_Margin, true));

    // The header button style, so the pop-out fills its square as the menu and close buttons do.
    buttonIconConfigs.emplace(InsertSlotButtonIcon,
        ButtonIconConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 12, 1.0f, 0.0f));

    buttonIconConfigs.emplace(NodePopupButtonIcon,
        ButtonIconConfig(InsertSlotButtonIcon_Background, InsertSlotButtonIcon_Outline, InsertSlotButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, InsertSlotButtonIcon_Margin));

    buttonIconConfigs.emplace(EffectsCanvasButtonIcon,
        ButtonIconConfig(EffectsCanvasButtonIcon_Background, EffectsCanvasButtonIcon_Outline, EffectsCanvasButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, EffectsCanvasButtonIcon_Margin));

    buttonIconConfigs.emplace(ModMatrixCardButtonIcon,
        ButtonIconConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 14, 1.0f, 0.0f));

    // The header button style, so the window menu reads as one of the title bar's buttons.
    buttonIconConfigs.emplace(FloatingWindowMenuButtonIcon,
        ButtonIconConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 14, 1.0f, 0.0f));

    buttonIconConfigs.emplace(MenuStepperButtonIcon,
        ButtonIconConfig(MenuStepperButtonIcon_Background, MenuStepperButtonIcon_Outline, MenuStepperButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, MenuStepperButtonIcon_Margin));

    buttonIconConfigs.emplace(AhdsrGraphButtonIcon,
        ButtonIconConfig(AhdsrGraphButtonIcon_Background, AhdsrGraphButtonIcon_Outline, AhdsrGraphButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, AhdsrGraphButtonIcon_Margin));

    buttonIconConfigs.emplace(ConsoleButtonIcon,
        ButtonIconConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Icon, 13, 1.0f, 3.0f, std::nullopt, std::nullopt, ConsoleButtonIcon_Margin));

    buttonIconConfigs.emplace(ConsoleMenuButtonIcon,
        ButtonIconConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Icon, 13, 1.0f, 3.0f, std::nullopt, std::nullopt, ConsoleMenuButtonIcon_Margin));

    // A header-hosted browser's buttons are the close button's size: flush, no margin.
    buttonIconConfigs.emplace(PresetBrowserButtonIcon,
        ButtonIconConfig(PresetBrowserButtonIcon_Background, PresetBrowserButtonIcon_Outline, PresetBrowserButtonIcon_Icon,
                         FontManager::Icon, 14, 1.0f, 0.0f));

    buttonIconConfigs.emplace(PresetBrowserButtonIconMain,
        ButtonIconConfig(PresetBrowserButtonIcon_Background, PresetBrowserButtonIcon_Outline, PresetBrowserButtonIcon_Icon,
                         FontManager::Icon, 14, 1.0f, 4.0f,
                         std::nullopt, std::nullopt, PresetBrowserButtonIcon_Margin));

    buttonIconConfigs.emplace(ManualModeButtonIcon,
        ButtonIconConfig(ManualModeButtonIcon_Background, ManualModeButtonIcon_Outline, ManualModeButtonIcon_Icon,
                         FontManager::Icon, 14, 1.0f, 4.0f, std::nullopt, std::nullopt, ManualModeButtonIcon_Margin, true));

    buttonIconConfigs.emplace(WaveformDisplayButtonIcon,
        ButtonIconConfig(WaveformDisplayButtonIcon_Background, WaveformDisplayButtonIcon_Outline, WaveformDisplayButtonIcon_Icon,
                         FontManager::Icon, 12, 1.0f, 3.0f,
                         std::nullopt, std::nullopt, WaveformDisplayButtonIcon_Margin));

    buttonTextConfigs.emplace(CloseButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 14, 1.0f, 0.0f));


    buttonTextConfigs.emplace(MinimizeButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 14, 1.0f, 0.0f));

    buttonTextConfigs.emplace(PopOutButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 14, 1.0f, 0.0f));

    // Rounded a little more than a tab and smaller in the text, so the two toggles read as controls
    // inside a module rather than as navigation. No fixed size: the module's layout gives them the
    // row it has, split in two.
    // Smaller text than the output module's toggles and the same rounding: this one sits in a 200px
    // unit whose other two rows are a label and a menu trigger, so it reads as the third row of a
    // settings stack rather than as a switch beside a knob.
    buttonTextConfigs.emplace(MusicalScaleToggleButton,
        ButtonTextConfig(MusicalScaleToggleButton_Background, MusicalScaleToggleButton_Outline,
                         MusicalScaleToggleButton_Text,
                         FontManager::Small, 11, 1.0f, 3.0f, true,
                         std::nullopt, std::nullopt, MusicalScaleToggleButton_Margin));

    buttonTextConfigs.emplace(VoiceToggleButton,
        ButtonTextConfig(VoiceToggleButton_Background, VoiceToggleButton_Outline, VoiceToggleButton_Text,
                         FontManager::Small, 11, 1.0f, 3.0f, true,
                         std::nullopt, std::nullopt, VoiceToggleButton_Margin));

    // Momentary: its label says which mode is chosen, so it never shows a latched state.
    buttonTextConfigs.emplace(GlideOverlapButton,
        ButtonTextConfig(VoiceToggleButton_Background, VoiceToggleButton_Outline, GlideOverlapButton_Text,
                         FontManager::Small, 11, 1.0f, 3.0f, false,
                         std::nullopt, std::nullopt, VoiceToggleButton_Margin));

    buttonTextConfigs.emplace(OutputToggleButton,
        ButtonTextConfig(OutputToggleButton_Background, OutputToggleButton_Outline, OutputToggleButton_Text,
                         FontManager::Small, 11, 1.0f, 3.0f, true));

    // The slot's own close and pop-out, rather than the shared header pair: they sit on an 18px
    // header where the shared ones were drawn for a full panel's 24, so their text has to be smaller
    // and their outline thinner to not fill the strip.
    buttonTextConfigs.emplace(FloatingWindowCloseButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 14, 1.0f, 0.0f));

    // Latching, which is the whole point of it: a target that is switched off keeps its depth, so
    // the button has to carry the state rather than the depth carrying it.
    // Latching, and filled with the editor's own plotting-area background so the strip reads as part
    // of the box rather than as a bar laid over it. Its text and outline are the strip's own keys,
    // shared with the two division fields beside it -- three controls that exist only together.
    // Latching, so Select is what bipolar reads as while it is engaged -- the same three-state set
    // every other latching toggle in the plugin uses.
    buttonTextConfigs.emplace(ModulationRowBipolarButton,
        ButtonTextConfig(ModulationRowButtonText_Background, ModulationRowButtonText_Outline,
                         ModulationRowButtonText_Text,
                         FontManager::Small, 10, 1.0f, 2.0f, true,
                         std::nullopt, std::nullopt, ModulationRowButtonText_Margin));

    // Its own background and text keys rather than the editor's, because those declare no Select
    // colour: a latching toggle with no Select colour looks identical latched and unlatched, which
    // is why snap read as doing nothing at all.
    buttonTextConfigs.emplace(CurveEditorSnapButton,
        ButtonTextConfig(CurveEditorSnapButton_Background, CurveEditor_GridStripOutline,
                         CurveEditorSnapButton_Text,
                         FontManager::Small, 10, 1.0f, 3.0f, true));

    // The LFO dropdowns' font, outline and rounding, so the card's four controls read as one family.
    buttonTextConfigs.emplace(LfoSnapButton,
        ButtonTextConfig(LfoSnapButton_Background, LfoMenu_Outline, LfoSnapButton_Text,
                         FontManager::Main, 12, 1.0f, 0.0f, true,
                         std::nullopt, std::nullopt, LfoMenuDropdown_Margin));

    // The insert slot's target toggles and the face's bypass take the header button style.
    buttonTextConfigs.emplace(InsertSlotToggleButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 14, 1.0f, 0.0f, true));

    buttonTextConfigs.emplace(EffectFaceBypassButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 14, 1.0f, 0.0f, true));

    // The header button's colours in the text font, since a word drawn in the icon font loses every glyph the icons do not have.
    buttonTextConfigs.emplace(EffectEditorToggleButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Main, 12, 1.0f, 0.0f, true));

    // The header button style, square, so a card's bypass and a block's polarity match the buttons beside them.
    buttonTextConfigs.emplace(ModMatrixCardButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Icon, 14, 1.0f, 0.0f, true));

    // The text font rather than the icon font, which has no "±".
    buttonTextConfigs.emplace(ModMatrixPolarityButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Main, 13, 1.0f, 0.0f, true));

    // The popup's mute and solo latch in the insert slot's former toggle style.
    // Square and small, because a cell is a control inside a grid rather than a free-standing button.
    buttonTextConfigs.emplace(ChannelStripButton,
        ButtonTextConfig(OutputToggleButton_Background, OutputToggleButton_Outline, OutputToggleButton_Text,
                         FontManager::Small, 10, 1.0f, 0.0f, true));

    buttonTextConfigs.emplace(MatrixCellButton,
        ButtonTextConfig(MatrixCellButton_Background, MatrixCellButton_Outline, MatrixCellButton_Text,
                         FontManager::Mono, 10, 1.0f, 0.0f));

    buttonTextConfigs.emplace(ConfirmPopupButton,
        ButtonTextConfig(ConfirmPopupButton_Background, ConfirmPopupButton_Outline, ConfirmPopupButton_Text,
                         FontManager::Main, 13, 1.0f, 3.0f));

    buttonTextConfigs.emplace(NodePopupToggleButton,
        ButtonTextConfig(InsertSlotButtonText_Background, InsertSlotButtonText_Outline,
                         InsertSlotButtonText_Text,
                         FontManager::Small, 10, 1.0f, 3.0f, true,
                         std::nullopt, std::nullopt, InsertSlotButtonText_Margin));

    buttonTextConfigs.emplace(TabButton,
        ButtonTextConfig(TabButton_Background, TabButton_Outline, TabButton_Text,
                         FontManager::Main, 14, 1.0f, 4.0f));

    buttonTextConfigs.emplace(ManualViewerSidebarButton,
        ButtonTextConfig(ManualViewerButton_Background, ManualViewerButton_Outline, ManualViewerButton_Text,
                         FontManager::Main, 13, 1.0f, 3.0f));
    buttonTextConfigs.emplace(ManualTooltipLinkButton,
        ButtonTextConfig(ManualViewerButton_Background, ManualViewerButton_Outline, ManualViewerButton_Text,
                         FontManager::Main, 13, 1.0f, 3.0f));

    // A close button alone, since a floating window has no docked state to minimize into.
    headerConfigs.emplace(FloatingWindowHeader,
        HeaderConfig(FloatingWindowCloseButton, std::nullopt, std::nullopt, std::nullopt,
                     "", FloatingWindowHeader_Text, FloatingWindowHeader_OutlineMain,
                     FloatingWindowHeader_OutlineAccent, false, 1.0f, 6, 22));

    // An insert's remove button, at the standard 20 px.
    headerConfigs.emplace(InsertSlotHeader,
        HeaderConfig(CloseButton, std::nullopt, std::nullopt, std::nullopt,
                     "", InsertSlotHeader_Text, InsertSlotHeader_OutlineMain,
                     InsertSlotHeader_OutlineAccent, false, 1.0f, 5, 20));

    // The insert slot's strip, plus a pop-out button that opens the effect's window.
    headerConfigs.emplace(EffectFaceHeader,
        HeaderConfig(CloseButton, std::nullopt, std::nullopt, PopOutButton,
                     "", InsertSlotHeader_Text, InsertSlotHeader_OutlineMain,
                     InsertSlotHeader_OutlineAccent, false, 1.0f, 5, 20));

    // The LFO card's strip, with its pop-out button.
    headerConfigs.emplace(LfoHeader,
        HeaderConfig(CloseButton, std::nullopt, std::nullopt, PopOutButton,
                     "LFO 1", LfoHeader_Text, LfoHeader_OutlineMain,
                     ModulatorAccent_Lfo, false, 1.0f, 5, 20));

    headerConfigs.emplace(ModWheelHeader,
        HeaderConfig(CloseButton, std::nullopt, std::nullopt, std::nullopt,
                     "Mod Wheel", LfoHeader_Text, LfoHeader_OutlineMain,
                     ModulatorAccent_ModWheel, false, 1.0f, 5, 20));

    headerConfigs.emplace(EnvelopeHeader,
        HeaderConfig(CloseButton, std::nullopt, std::nullopt, std::nullopt,
                     "Env", LfoHeader_Text, LfoHeader_OutlineMain,
                     ModulatorAccent_AmpEnv, false, 1.0f, 5, 20));

    headerConfigs.emplace(ModulationHeader,
        HeaderConfig(std::nullopt, MinimizeButton, PresetBrowserComponent, std::nullopt,
                     "Modulation", ModulationHeader_Text, ModulationHeader_OutlineMain, ModulationHeader_OutlineAccent,
                     false, 1.0f, 5, 20));

    headerConfigs.emplace(OscillatorHeader,
        HeaderConfig(CloseButton, MinimizeButton, PresetBrowserComponent, std::nullopt,
                     "Overtone Generator", OscillatorHeader_Text, OscillatorHeader_OutlineMain, OscillatorHeader_OutlineAccent,
                     false, 1.0f, 5, 20));

    consoleConfigs.emplace(ConsoleComponent,
        ConsoleConfig(ConsoleComponent_Background, ConsoleHeader_Background, ConsoleTextTerminal,
                      ConsoleMenuButtonIcon, ConsoleMenuDropdown, ConsoleCompletionMenuDropdown, 10,
                      ConsoleTextEntry, ConsoleButtonIcon,
                      24, 26, 640, 360, ConsoleComponent_Padding));

    manualConfigs.emplace(Manual,
        ManualConfig(Manual_Background, Manual_Text, Manual_Heading, Manual_Link, Manual_CodeBackground,
                     Manual_TableLine, FontManager::Header, FontManager::Header_italic, FontManager::Main,
                     FontManager::Mono, FontManager::Header_italic, 14.0f, 22.0f, 18.0f, 15.0f, 1.25f, 8, 16, 4,
                     ManualViewport, 200, 22,
                     ManualViewerSidebarButton, ManualViewerSidebar_Background, 900, 640,
                     320, 360, 6, ManualTooltip_Outline, 1.0f, ManualTooltipLinkButton, 24,
                     ManualOverlay_Outline, 1.0f, 2.0f, 10, Manual_Padding));

    // 18px keys from C-1 (MIDI 12, middle C being C3), widening once the whole range fits; the three side widths are final so later sections never move the keys.
    keyboardStripConfigs.emplace(KeyboardStrip,
        KeyboardStripConfig(KeyboardStrip_Background, KeyboardStrip_Outline, PianoKey_White, PianoKey_Black,
                            PianoKey_ScaleMarker,
                            PianoKey_Outline, KeyboardScaleMenuDropdown, 18, 11, 0.62f, 4, 12, 100, 170, 120,
                            KeyboardWheel, BendRangeTextLabelDraggable, 20, 6, 44, 22, VoiceSection,
                            KeyboardHighlightTextLabelStatic, 4, KeyboardStrip_Padding));

    voiceSectionConfigs.emplace(VoiceSection,
        VoiceSectionConfig(VoiceTextLabelStatic, VoiceTextLabelDraggable, VoiceToggleButton, GlideOverlapButton,
                           VoiceKeyboardButtonIcon, VoiceKeyboardBox_Background, VoiceKeyboardBox_Outline,
                           58, 48, 56, 22, 3, 2, 3, 1.0f, 3.0f));

    wheelConfigs.emplace(KeyboardWheel,
        WheelConfig(KeyboardWheel_Track, KeyboardWheel_Thumb, KeyboardWheel_Outline, 10, 1.0f, 3.0f));

    menuItemConfigs.emplace(ConsoleMenuItem,
        MenuItemConfig(ConsoleMenu_Background, ConsoleMenu_BackgroundDeepest, ConsoleMenu_Outline, ConsoleMenu_Text,
                       FontManager::Main, 13, 1.0f, 22, std::nullopt, std::nullopt, ConsoleMenuItem_Padding));

    // A list style only: the header's icon button is the trigger, so there is no trigger box to style.
    menuDropdownConfigs.emplace(ConsoleMenuDropdown,
        MenuDropdownConfig(ConsoleMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 90, 200,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    // The console menu's list style, which is the other icon-triggered menu.
    menuDropdownConfigs.emplace(FloatingWindowMenuDropdown,
        MenuDropdownConfig(ConsoleMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 90, 200,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    menuItemConfigs.emplace(ConsoleCompletionMenuItem,
        MenuItemConfig(ConsoleMenu_Background, ConsoleMenu_BackgroundDeepest, ConsoleMenu_Outline, ConsoleMenu_Text,
                       FontManager::Mono, 13, 1.0f, 20, std::nullopt, std::nullopt, ConsoleMenuItem_Padding));

    // A list style only, anchored above the command field; wide, because a full config path is long.
    menuDropdownConfigs.emplace(ConsoleCompletionMenuDropdown,
        MenuDropdownConfig(ConsoleCompletionMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Mono, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 160, 480,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    menuItemConfigs.emplace(PresetBrowserMenuItem,
        MenuItemConfig(PresetBrowserMenu_Background, PresetBrowserMenu_BackgroundDeepest,
                       PresetBrowserMenu_Outline, PresetBrowserMenu_Text,
                       FontManager::Main, 13, 1.0f, 22,
                       std::nullopt, std::nullopt, MenuItem_Padding));

    menuDropdownConfigs.emplace(PresetBrowserMenuDropdown,
        MenuDropdownConfig(PresetBrowserMenuItem,
                            PresetBrowserMenu_Background, PresetBrowserMenu_Outline, PresetBrowserMenu_Text,
                            FontManager::Main, 14, 1.0f, 0.0f,
                            PresetBrowserMenuDropdown_ListBackground, PresetBrowserMenuDropdown_ListOutline,
                            // Six columns before scrolling: a preset library is browsed by scanning, and
                            // the editor is far wider than it is tall, so spending width to keep options
                            // visible beats spending a scrollbar to hide them.
                            6,
                            // A column sizes itself to the widest preset name, between these bounds.
                            // The floor is generous because six of them tile side by side and a ragged
                            // narrow grid reads worse than a roomy one; the ceiling is what stops a
                            // single long name multiplying by six across the window. The trigger's own
                            // width is a floor underneath both, so the list still lines up with it.
                            120, 320,
                            std::nullopt, std::nullopt, std::nullopt,
                            PresetBrowserMenuDropdown_Padding));

    menuDropdownConfigs.emplace(PresetBrowserMenuDropdownMain,
        MenuDropdownConfig(PresetBrowserMenuItem,
                            PresetBrowserMenu_Background, PresetBrowserMenu_Outline, PresetBrowserMenu_Text,
                            FontManager::Main, 14, 1.0f, 4.0f,
                            PresetBrowserMenuDropdown_ListBackground, PresetBrowserMenuDropdown_ListOutline,
                            6, 120, 320,
                            std::nullopt, std::nullopt, PresetBrowserMenuDropdown_Margin,
                            PresetBrowserMenuDropdown_Padding));

    menuItemConfigs.emplace(MusicalScaleMenuItem,
        MenuItemConfig(MusicalScaleMenu_Background, MusicalScaleMenu_BackgroundDeepest,
                       MusicalScaleMenu_Outline, MusicalScaleMenu_Text,
                       FontManager::Main, 13, 1.0f, 20,
                       std::nullopt, std::nullopt, MusicalScaleMenuItem_Padding));

    // One column. The scale menu is a folder list of eight collections, and its widest submenu row
    // is "Major (Ionian)" -- so the floor is what stops that row ellipsizing and the ceiling is what
    // stops a future long collection name covering the oscillator behind it. Both are the list's
    // own numbers rather than the trigger's, which is the whole point: this menu hangs off a
    // trigger roughly 150px wide and must not be measured from it.
    menuDropdownConfigs.emplace(MusicalScaleMenuDropdown,
        MenuDropdownConfig(MusicalScaleMenuItem,
                           MusicalScaleMenu_Background, MusicalScaleMenu_Outline, MusicalScaleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           MusicalScaleMenuDropdown_ListBackground, MusicalScaleMenuDropdown_ListOutline,
                           1, 130, 220,
                           std::nullopt, std::nullopt, MusicalScaleMenuDropdown_Margin,
                           MusicalScaleMenuDropdown_Padding));

    menuDropdownConfigs.emplace(KeyboardScaleMenuDropdown,
        MenuDropdownConfig(MusicalScaleMenuItem,
                           MusicalScaleMenu_Background, MusicalScaleMenu_Outline, MusicalScaleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           MusicalScaleMenuDropdown_ListBackground, MusicalScaleMenuDropdown_ListOutline,
                           1, 130, 220,
                           std::nullopt, std::nullopt, MusicalScaleMenuDropdown_Margin,
                           MusicalScaleMenuDropdown_Padding, juce::Justification::centredLeft, true));

    // The picker's rows reuse the waveform menu's colours: both are a plain list opened over the
    // generator's own surface, and a second palette would only be a second thing to keep in step.
    menuItemConfigs.emplace(InsertSlotMenuItem,
        MenuItemConfig(WaveformDisplayMenu_Background, WaveformDisplayMenu_BackgroundDeepest,
                       WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                       FontManager::Main, 13, 1.0f, 22,
                       std::nullopt, std::nullopt, WaveformDisplayMenuItem_Padding));

    menuItemConfigs.emplace(LfoMenuItem,
        MenuItemConfig(LfoMenu_Background, LfoMenu_BackgroundDeepest,
                       LfoMenu_Outline, LfoMenu_Text,
                       FontManager::Main, 12, 1.0f, 20));

    menuItemConfigs.emplace(WaveformDisplayMenuItem,
        MenuItemConfig(WaveformDisplayMenu_Background, WaveformDisplayMenu_BackgroundDeepest,
                       WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                       FontManager::Main, 13, 1.0f, 22,
                       std::nullopt, std::nullopt, WaveformDisplayMenuItem_Padding));

    // One column, where the preset browser allows six. This menu holds a handful of view and scale
    // options rather than a library, so it has nothing to spend width on -- and it opens over the
    // block's own trace, where a wide list would cover the thing being configured.
    // One column, and a width floor well below a slot's own: this list hangs off the WHOLE SLOT
    // rather than off a small button, so its anchor is already ~175px wide and the anchor width acts
    // as a floor. The ceiling is what stops a long effect name making the list wider than the bar.
    menuDropdownConfigs.emplace(InsertSlotMenuDropdown,
        MenuDropdownConfig(InsertSlotMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1, 90, 240,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    menuDropdownConfigs.emplace(EffectsCanvasMenuDropdown,
        MenuDropdownConfig(InsertSlotMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1, 90, 240,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    menuDropdownConfigs.emplace(CardMenuDropdown,
        MenuDropdownConfig(InsertSlotMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1, 90, 240,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    menuDropdownConfigs.emplace(HarmonicEditorMenuDropdown,
        MenuDropdownConfig(InsertSlotMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1, 90, 240,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    // One column, since both lists are three or four short words -- there is nothing here a second
    // column would relieve, and a wrapped list over a 320px card would open wider than the card.
    // Centred rather than the default left: the card's bottom row reads as one row of controls only
    // while all three centre their text.
    menuDropdownConfigs.emplace(LfoMenuDropdown,
        MenuDropdownConfig(LfoMenuItem,
                           LfoMenu_Background, LfoMenu_Outline, LfoMenu_Text,
                           FontManager::Main, 12, 1.0f, 0.0f,
                           LfoMenuDropdown_ListBackground, LfoMenuDropdown_ListOutline,
                           1, 70, 140,
                           std::nullopt, std::nullopt, LfoMenuDropdown_Margin,
                           MenuDropdown_Padding, juce::Justification::centred));

    menuDropdownConfigs.emplace(WaveformDisplayMenuDropdown,
        MenuDropdownConfig(WaveformDisplayMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1,
                           // Styles the display's two option dropdowns, Scale and Time; the floor clears
                           // the longest entry ("Normalised") and the ceiling keeps a list off the trace.
                           90, 200,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    // The waveform display's style, square and centred, so a "+" card reads as one of the card's buttons.
    menuDropdownConfigs.emplace(ModMatrixAddMenuDropdown,
        MenuDropdownConfig(WaveformDisplayMenuItem,
                           WaveformDisplayMenu_Background, WaveformDisplayMenu_Outline, WaveformDisplayMenu_Text,
                           FontManager::Main, 13, 1.0f, 0.0f,
                           WaveformDisplayMenuDropdown_ListBackground, WaveformDisplayMenuDropdown_ListOutline,
                           1, 120, 260,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding,
                           juce::Justification::centred));

    menuItemConfigs.emplace(ModulationChipMenuItem,
        MenuItemConfig(ModulationChipMenu_Background, ModulationChipMenu_BackgroundDeepest,
                       ModulationChipMenu_Outline, ModulationChipMenu_Text,
                       FontManager::Main, 13, 1.0f, 22, std::nullopt, std::nullopt, ModulationChipMenuItem_Padding));

    // A list style only: the chip itself is what the right-click lands on.
    menuDropdownConfigs.emplace(ModulationChipMenuDropdown,
        MenuDropdownConfig(ModulationChipMenuItem,
                           ModulationChipMenu_Background, ModulationChipMenu_Outline, ModulationChipMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ModulationChipMenuDropdown_ListBackground, ModulationChipMenuDropdown_ListOutline,
                           1, 140, 320,
                           std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding));

    panelConfigs.emplace(HarmonicBorderPanel,
        PanelConfig(std::nullopt,
                    HarmonicBorderPanel_Background, HarmonicBorderPanel_OutlineMain, HarmonicBorderPanel_OutlineAccent,
                    HarmonicBorderPanel_Selected, HarmonicBorderPanel_BackgroundHover, 1.0f));

    panelConfigs.emplace(HarmonicContentPanel,
        PanelConfig(std::nullopt,
                    HarmonicContentPanel_Background, HarmonicContentPanel_OutlineMain, HarmonicContentPanel_OutlineAccent,
                    HarmonicContentPanel_Selected, HarmonicContentPanel_BackgroundHover, 1.0f));

    panelConfigs.emplace(MainPanel,
        PanelConfig(std::nullopt,
                    MainPanel_Background, MainPanel_OutlineMain, MainPanel_OutlineAccent,
                    MainPanel_Selected, MainPanel_BackgroundHover, 1.0f));

    // Every colour role shared with ModulationPanel rather than declared separately. This is the
    // protection cue, not a coincidence of taste: the anchor envelope is fixed in place and cannot
    // be removed or reordered, so it has to read as part of the dock's chrome rather than as one
    // more card sitting in it. Separate keys holding matching colours would break that cue silently
    // the first time the panel was re-skinned -- which is exactly the case the shared-key rule is
    // for.
    //
    // Headerless, and that is the same argument again rather than a saving: a title strip labels
    // something that could be confused with something else, and this card is the only global
    // modulator, is always in the same place, and cannot be closed, removed or reordered. The 20px
    // its header used to cost goes back to the graph and the knob row.
    //
    // 204 since 2026-10-24, when 5px went to the gap under the assign bar.
    panelConfigs.emplace(AhdsrPanel,
        PanelConfig(std::nullopt,
                    ModulationPanel_Background, ModulationPanel_OutlineMain, ModulationPanel_OutlineAccent,
                    ModulationPanel_Selected, ModulationPanel_BackgroundHover, 1.0f,
                    357, 204, AhdsrPanel_Padding));

    // No fixed height here even though the dock has one. Constants::modulatorPanelHeight owns that
    // number, because Constants::minTabAreaHeight is derived from it at compile time and a config read at
    // runtime cannot feed a constexpr. A fixed height here as well would be a second copy of one
    // value, which is the drift the single-source rule exists to prevent -- and an inert one, since
    // PluginEditor positions this panel by hand rather than through layoutRow().
    // The only panel that minimizes downward: it is pinned to the bottom of the editor, so keeping
    // its top edge would send its header up into the tab area instead of collapsing it out of the way.
    panelConfigs.emplace(ModulationPanel,
        PanelConfig(ModulationHeader,
                    ModulationPanel_Background, ModulationPanel_OutlineMain, ModulationPanel_OutlineAccent,
                    ModulationPanel_Selected, ModulationPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, Panel_Padding, true));

    // Headerless and flexible on both axes: it is a container the modulator cards will size
    // themselves inside, so it takes whatever width the docked anchor card leaves.
    // 320x204: the height is the anchor card's, so the dock's arithmetic is unchanged, and the width
    // is what a sixteen-step grid needs before its lines start touching.
    panelConfigs.emplace(LfoPanel,
        PanelConfig(LfoHeader,
                    LfoPanel_Background, LfoPanel_OutlineMain, LfoPanel_OutlineAccent,
                    LfoPanel_Selected, LfoPanel_BackgroundHover, 1.0f,
                    320, 204, LfoCard_Padding));

    // The LFO card's interior, since the rack's cards share one.
    panelConfigs.emplace(ModWheelPanel,
        PanelConfig(ModWheelHeader,
                    LfoPanel_Background, LfoPanel_OutlineMain, LfoPanel_OutlineAccent,
                    LfoPanel_Selected, LfoPanel_BackgroundHover, 1.0f,
                    204, 204, LfoCard_Padding));

    panelConfigs.emplace(EnvelopePanel,
        PanelConfig(EnvelopeHeader,
                    LfoPanel_Background, LfoPanel_OutlineMain, LfoPanel_OutlineAccent,
                    LfoPanel_Selected, LfoPanel_BackgroundHover, 1.0f,
                    357, 204, EnvelopeCard_Padding));

    panelConfigs.emplace(ModulatorRackPanel,
        PanelConfig(std::nullopt,
                    ModulatorRackPanel_Background, ModulatorRackPanel_OutlineMain, ModulatorRackPanel_OutlineAccent,
                    ModulatorRackPanel_Selected, ModulatorRackPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, Panel_Padding));

    // Fixed on NEITHER axis, deliberately: the chain strip derives every slot's size by dividing
    // what is left of the bar after its gutters, so a slot declaring a width of its own would put
    // two owners on one number. Panel_Padding is not used either -- the slot's own padding is a
    // layout number of its own and lives in HarmonicGlobalsConfig.
    // Fixed on neither axis: the user resizes a floating window, so a fixed size here would be a
    // second owner of a number the resize grip already decides.
    panelConfigs.emplace(FloatingWindowPanel,
        PanelConfig(FloatingWindowHeader,
                    FloatingWindowPanel_Background, FloatingWindowPanel_OutlineMain,
                    FloatingWindowPanel_OutlineAccent, FloatingWindowPanel_Selected,
                    FloatingWindowPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, FloatingWindowComponent_Padding));

    panelConfigs.emplace(InsertSlotPanel,
        PanelConfig(InsertSlotHeader,
                    InsertSlotPanel_Background, InsertSlotPanel_OutlineMain,
                    InsertSlotPanel_OutlineAccent, InsertSlotPanel_Selected,
                    InsertSlotPanel_BackgroundHover, 1.0f));

    // Fixed on both axes, unlike the insert slot: every effect face is one size, scaled by the canvas.
    panelConfigs.emplace(EffectFacePanel,
        PanelConfig(EffectFaceHeader,
                    InsertSlotPanel_Background, InsertSlotPanel_OutlineMain,
                    InsertSlotPanel_OutlineAccent, InsertSlotPanel_Selected,
                    InsertSlotPanel_BackgroundHover, 1.0f,
                    176, 230, InsertSlotComponent_Padding));

    panelConfigs.emplace(NodePopupPanel,
        PanelConfig(std::nullopt,
                    InsertSlotPanel_Background, InsertSlotPanel_OutlineMain,
                    InsertSlotPanel_OutlineAccent, InsertSlotPanel_Selected,
                    InsertSlotPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, InsertSlotComponent_Padding));
    panelConfigs.emplace(UnisonPopupPanel,
        PanelConfig(std::nullopt,
                    InsertSlotPanel_Background, InsertSlotPanel_OutlineMain,
                    InsertSlotPanel_OutlineAccent, InsertSlotPanel_Selected,
                    InsertSlotPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, InsertSlotComponent_Padding));

    // Headerless as of 2026-09-06, and 200 wide to match the TuningPanel directly above it -- the
    // same number, and that agreement is the whole reason it is fixed at all. The width is the
    // PANEL's rather than the component's because PanelComponent already forwards getFixedWidth()
    // from here, and the chain strip reads it back through that same accessor: one owner.
    panelConfigs.emplace(HarmonicGlobalsPanel,
        PanelConfig(std::nullopt,
                    HarmonicGlobalsPanel_Background, HarmonicGlobalsPanel_OutlineMain,
                    HarmonicGlobalsPanel_OutlineAccent, HarmonicGlobalsPanel_Selected,
                    HarmonicGlobalsPanel_BackgroundHover, 1.0f,
                    200, std::nullopt));

    // Fixed-height as of 2026-09-10, flexible width. 400 is authored rather than derived: it is the
    // height the generator is meant to be READ at, where Constants::generatorMinHeight's 223 is only
    // the height below which its rows stop fitting. The tab viewport scrolls whenever the window
    // cannot give it 410 -- which includes the 1300x746 reference, deliberately, since a viewport
    // that fires only in a 33px band between two window sizes is one nobody ever sees.
    //
    // The space left below it at a tall window is accepted and temporary: it stops being empty when
    // the tab area holds a STACK of generators, which is the eight-slot allocation system this
    // fixedness is the first half of.
    //
    // The width stays flexible on purpose. There is no horizontal viewport over the tab area, so a
    // fixed width would strand space with nothing able to scroll it back.
    panelConfigs.emplace(OscillatorPanel,
        PanelConfig(OscillatorHeader,
                    OscillatorPanel_Background, OscillatorPanel_OutlineMain, OscillatorPanel_OutlineAccent,
                    OscillatorPanel_Selected, OscillatorPanel_BackgroundHover, 1.0f,
                    std::nullopt, 400, Panel_Padding));

    // Fixed-width, flexible-height: it keeps its 150px in the generator row and stretches to fill
    // the row's cross axis. Both numbers are inherited unchanged from the placeholder this replaced
    // on 2026-08-27 -- keeping the width is what keeps layoutRow()'s fixed/flexible mix exercised.
    panelConfigs.emplace(OutputSectionPanel,
        PanelConfig(std::nullopt,
                    OutputSectionPanel_Background, OutputSectionPanel_OutlineMain, OutputSectionPanel_OutlineAccent,
                    OutputSectionPanel_Selected, OutputSectionPanel_BackgroundHover, 1.0f, 150, std::nullopt));

    // Its own background, because being LIGHTER than the module is the whole point of it; its own
    // outline, because Transparent is what makes the two toggles read as connected rather than
    // boxed. The other three are the module's own keys, shared outright: a sub-panel that drifted
    // from its parent's hover and selected colours would drift silently.
    panelConfigs.emplace(OutputClipPanel,
        PanelConfig(std::nullopt,
                    OutputClipPanel_Background, OutputClipPanel_OutlineMain,
                    OutputSectionPanel_OutlineAccent, OutputSectionPanel_Selected,
                    OutputSectionPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, OutputClipPanel_Padding));

    panelConfigs.emplace(TabPanel,
        PanelConfig(std::nullopt,
                    TabPanel_Background, TabPanel_OutlineMain, TabPanel_OutlineAccent,
                    TabPanel_Selected, TabPanel_BackgroundHover, 1.0f));

    // The first fixed-size panel: width fixed at TuningComponent's own 200 (its 50/50 top half),
    // height flexes so the panel stretches to fill its row's cross axis instead of being centered
    // or starved (settled 2026-07-10 -- the first entry the per-axis rework exists for; before it,
    // a fixed-both-axes panel stayed frozen at its authored height and centered on the cross axis).
    panelConfigs.emplace(TuningPanel,
        PanelConfig(std::nullopt,
                    TuningPanel_Background, TuningPanel_OutlineMain, TuningPanel_OutlineAccent,
                    TuningPanel_Selected, TuningPanel_BackgroundHover, 1.0f, 200, std::nullopt));

    // Fully resizable: both axes flex, so the block splits the row's remainder with the harmonic
    // editor. Inherited unchanged from the placeholder it replaced on 2026-08-28, which is what kept
    // the row's fixed/flexible mix -- and layoutRow()'s hard cases with it -- exactly as it was. The
    // padding is the one addition: the trace needs room to be stroked inside the border.
    panelConfigs.emplace(WaveformDisplayPanel,
        PanelConfig(std::nullopt,
                    WaveformDisplayPanel_Background, WaveformDisplayPanel_OutlineMain, WaveformDisplayPanel_OutlineAccent,
                    WaveformDisplayPanel_Selected, WaveformDisplayPanel_BackgroundHover, 1.0f,
                    std::nullopt, std::nullopt, WaveformDisplay_Padding));

    // Outlined in Selected rather than in the labels' Foreground_2: a field that is taking
    // keystrokes has to be findable at a glance, and it is the only widget on screen that ever is.
    textEntryConfigs.emplace(TextEntry,
        TextEntryConfig(TextEntry_Background, TextEntry_Outline, TextEntry_Text, TextEntry_Caret,
                        TextEntry_Selection, FontManager::Main, 14, 1.0f,
                        std::nullopt, std::nullopt, TextEntry_Margin, TextEntry_Padding));

    textEntryConfigs.emplace(ConsoleTextEntry,
        TextEntryConfig(ConsoleTextEntry_Background, ConsoleTextEntry_Outline, ConsoleTextEntry_Text,
                        ConsoleTextEntry_Caret, ConsoleTextEntry_Selection, FontManager::Mono, 13, 1.0f,
                        std::nullopt, std::nullopt, ConsoleTextEntry_Margin, ConsoleTextEntry_Padding));

    textTerminalConfigs.emplace(ConsoleTextTerminal,
        TextTerminalConfig(ConsoleTextTerminal_Background, ConsoleTextTerminal_Outline, ConsoleTextTerminal_Text,
                           ConsoleTextTerminal_Highlight, ConsoleTextTerminal_Selection, ConsoleTextTerminal_ScrollBar,
                           FontManager::Mono, 13, 1.0f, 1.0f,
                           std::nullopt, std::nullopt, std::nullopt, ConsoleTextTerminal_Padding));

    // Two entries and not one, and the difference is sensitivity alone -- not decimal places, which
    // these configs no longer carry. A time spans 0.1 to 16000 ms against sustain's 60 dB, so the
    // same drag has to travel further on a time for the field to feel the same under the hand.
    textLabelDraggableConfigs.emplace(AhdsrTextLabelDraggable,
        TextLabelDraggableConfig(AhdsrTextLabelDraggable_Background, AhdsrTextLabelDraggable_Outline,
                                 AhdsrTextLabelDraggable_ValueDisplay, FontManager::Main, 14, 1.0f, 0.0025f,
                                 std::nullopt, std::nullopt, AhdsrTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(AhdsrTextLabelDraggable_Sustain,
        TextLabelDraggableConfig(AhdsrTextLabelDraggable_Background, AhdsrTextLabelDraggable_Outline,
                                 AhdsrTextLabelDraggable_ValueDisplay, FontManager::Main, 14, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, AhdsrTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(EffectEditorValueField,
        TextLabelDraggableConfig(AhdsrTextLabelDraggable_Background, AhdsrTextLabelDraggable_Outline,
                                 AhdsrTextLabelDraggable_ValueDisplay, FontManager::Main, 14, 1.0f, 0.0025f,
                                 std::nullopt, std::nullopt, AhdsrTextLabelDraggable_Margin));

    // Coarse pitch used to need an entry of its own here, purely to print two decimals where the
    // other fields printed none. Now that the parameter decides that, the two entries were identical
    // and collapsed into this one; octave keeps its own only because its sensitivity differs.
    // Sensitivity matches the envelope's sustain readout rather than its time readouts: both are a
    // 60 dB range, so the same drag distance covers the same span.
    // Font 12 rather than the output module's 14: three columns share ~175px, so a field is about
    // 55px wide and "359.9 " plus its degree sign has to fit inside 2px margins. Sensitivity
    // matches the output readout's -- 0.005 normalised per pixel puts a full sweep of any of the
    // three within about 200px of drag, which is the whole slot's width twice over.
    textLabelDraggableConfigs.emplace(HarmonicGlobalsTextLabelDraggable,
        TextLabelDraggableConfig(HarmonicGlobalsTextLabelDraggable_Background,
                                 HarmonicGlobalsTextLabelDraggable_Outline,
                                 HarmonicGlobalsTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, HarmonicGlobalsTextLabelDraggable_Margin));

    // Identical to the shared entry but for the skew: 1.3 is the exponent at which one pixel is one
    // harmonic at a count of 1, while a full 1..512 sweep still stays inside 200px.
    textLabelDraggableConfigs.emplace(HarmonicGlobalsTextLabelDraggable_Count,
        TextLabelDraggableConfig(HarmonicGlobalsTextLabelDraggable_Background,
                                 HarmonicGlobalsTextLabelDraggable_Outline,
                                 HarmonicGlobalsTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, HarmonicGlobalsTextLabelDraggable_Margin,
                                 1.3f));

    // Same drag sensitivity as the locked slot's fields, so the two kinds of slot feel identical
    // under the pointer -- 0.005 normalised per pixel is a full 0..100% sweep in about 200px.
    // A division count is a small whole number over a short range, so the drag is coarse: the insert
    // slot's 0.005 would take 200 pixels to cross a range of one.
    textLabelDraggableConfigs.emplace(CurveEditorTextLabelDraggable,
        TextLabelDraggableConfig(CurveEditor_Background, CurveEditor_GridStripOutline,
                                 CurveEditor_GridStripText,
                                 FontManager::Small, 10, 1.0f, 0.02f));

    textLabelDraggableConfigs.emplace(InsertSlotTextLabelDraggable,
        TextLabelDraggableConfig(InsertSlotTextLabelDraggable_Background,
                                 InsertSlotTextLabelDraggable_Outline,
                                 InsertSlotTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 11, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, InsertSlotTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(ModulationRowTextLabelDraggable,
        TextLabelDraggableConfig(ModulationRowTextLabelDraggable_Background,
                                 ModulationRowTextLabelDraggable_Outline,
                                 ModulationRowTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 11, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, ModulationRowTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(ModMatrixTextLabelDraggable_Depth,
        TextLabelDraggableConfig(ModulationRowTextLabelDraggable_Background,
                                 ModulationRowTextLabelDraggable_Outline,
                                 ModulationRowTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f));

    textLabelDraggableConfigs.emplace(LfoTextLabelDraggable,
        TextLabelDraggableConfig(LfoTextLabelDraggable_Background, LfoTextLabelDraggable_Outline,
                                 LfoTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, LfoTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(VoiceTextLabelDraggable,
        TextLabelDraggableConfig(VoiceTextLabelDraggable_Background, VoiceTextLabelDraggable_Outline,
                                 VoiceTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, VoiceTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(BendRangeTextLabelDraggable,
        TextLabelDraggableConfig(BendRangeTextLabelDraggable_Background, BendRangeTextLabelDraggable_Outline,
                                 BendRangeTextLabelDraggable_ValueDisplay,
                                 FontManager::Main, 12, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, BendRangeTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(MatrixCellField,
        TextLabelDraggableConfig(MatrixCellField_Background, MatrixCellField_Outline, MatrixCellField_Text,
                                 FontManager::Mono, 10, 1.0f, 0.005f));

    // The button's colours, so the draggable voice count looks like the box it replaced.
    textLabelDraggableConfigs.emplace(MatrixCellCountField,
        TextLabelDraggableConfig(MatrixCellButton_Background, MatrixCellButton_Outline, MatrixCellButton_Text,
                                 FontManager::Mono, 10, 1.0f, 0.005f));

    textLabelDraggableConfigs.emplace(UnisonPopupField,
        TextLabelDraggableConfig(MatrixCellField_Background, MatrixCellField_Outline, MatrixCellField_Text,
                                 FontManager::Mono, 11, 1.0f, 0.005f));

    textLabelDraggableConfigs.emplace(OutputTextLabelDraggable,
        TextLabelDraggableConfig(OutputTextLabelDraggable_Background, OutputTextLabelDraggable_Outline,
                                 OutputTextLabelDraggable_ValueDisplay, FontManager::Main, 14, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, OutputTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable,
        TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                                 TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 18, 1.0f, 0.0005f,
                                 std::nullopt, std::nullopt, TuningTextLabelDraggable_Margin));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_Octave,
        TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                                 TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 18, 1.0f, 0.005f,
                                 std::nullopt, std::nullopt, TuningTextLabelDraggable_Margin));

    // 14 because the band is 14 and carries no vertical margin, so 14 is what reaches the screen.
    textLabelStaticConfigs.emplace(HarmonicGlobalsTextLabelStatic,
        TextLabelStaticConfig(HarmonicGlobalsTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              HarmonicGlobalsTextLabelStatic_Margin));

    // The locked slot's label style on both, for the same reason their colour is shared: two label
    // styles in one plugin would read as two kinds of label. The band is 11 and carries no vertical
    // margin, so 11 is what renders; the band was halved from 22 to give the graph the height.
    textLabelStaticConfigs.emplace(LfoTextLabelStatic,
        TextLabelStaticConfig(LfoTextLabelStatic_Text, FontManager::Small, 11, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              LfoTextLabelStatic_Margin));

    textLabelStaticConfigs.emplace(HarmonicControlTextLabelStatic,
        TextLabelStaticConfig(HarmonicControlTextLabelStatic_Text, FontManager::Main, 11, false,
                              juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(CurveEditorTextLabelStatic,
        TextLabelStaticConfig(CurveEditorTextLabelStatic_Text, FontManager::Small, 11, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              CurveEditorTextLabelStatic_Margin));

    textLabelStaticConfigs.emplace(ChannelStripTitle,
        TextLabelStaticConfig(ChannelStripTitle_Text, FontManager::Small, 11, false, juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(ChannelStripLabel,
        TextLabelStaticConfig(ChannelStripLabel_Text, FontManager::Small, 10, false, juce::Justification::centred));

    textLabelStaticConfigs.emplace(OutputTextLabelStatic,
        TextLabelStaticConfig(OutputTextLabelStatic_Text, FontManager::Small, 12, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              OutputTextLabelStatic_Margin));

    // Two lines, so a long knob name wraps rather than shrinking below its neighbours' size.
    textLabelStaticConfigs.emplace(EffectFaceTextLabelStatic,
        TextLabelStaticConfig(OutputTextLabelStatic_Text, FontManager::Small, 12, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              EffectFaceTextLabelStatic_Margin, 2));

    textLabelStaticConfigs.emplace(NodePopupTextLabelStatic,
        TextLabelStaticConfig(OutputTextLabelStatic_Text, FontManager::Small, 12, false,
                              juce::Justification::centredLeft, std::nullopt, std::nullopt,
                              OutputTextLabelStatic_Margin));

    textLabelStaticConfigs.emplace(UnisonPopupLabel,
        TextLabelStaticConfig(OutputTextLabelStatic_Text, FontManager::Small, 11, false,
                              juce::Justification::centredLeft, std::nullopt, std::nullopt,
                              OutputTextLabelStatic_Margin));

    // Left-justified, unlike every other static label in the plugin: a row reads left to right as
    // "which modulator, how deep, which way, remove", and a centred name would float away from the
    // accent strip that identifies it.
    textLabelStaticConfigs.emplace(ModulationRowTextLabelStatic,
        TextLabelStaticConfig(ModulationRow_Text, FontManager::Main, 11, false,
                              juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(AhdsrTextLabelStatic,
        TextLabelStaticConfig(AhdsrTextLabelStatic_Text, FontManager::Small, 12, false,
                              juce::Justification::centred,
                              std::nullopt, std::nullopt, AhdsrTextLabelStatic_Margin));

    // Left-aligned throughout, so the name, the value field and the range all start on one line
    // down the popup's left edge rather than each centring in a row of its own width.
    textLabelStaticConfigs.emplace(ParameterPopupTextLabelStatic_Name,
        TextLabelStaticConfig(ParameterPopupTextLabelStatic_Name_Text, FontManager::Main, 15, false,
                              juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(ParameterPopupTextLabelStatic_Range,
        TextLabelStaticConfig(ParameterPopupTextLabelStatic_Range_Text, FontManager::Small, 11, false,
                              juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(ConfirmPopupTextLabelStatic_Message,
        TextLabelStaticConfig(ConfirmPopupTextLabelStatic_Message_Text, FontManager::Main, 14, false,
                              juce::Justification::centred));

    textLabelStaticConfigs.emplace(ModMatrixTextLabelStatic_Empty,
        TextLabelStaticConfig(ModMatrixTextLabelStatic_Empty_Text, FontManager::Main, 13, false,
                              juce::Justification::centred));
    // Two centred lines, so a long parameter name wraps under the card's top edge rather than shrinking.
    textLabelStaticConfigs.emplace(ModMatrixTextLabelStatic_Name,
        TextLabelStaticConfig(ModMatrixTextLabelStatic_Name_Text, FontManager::Main, 11, false,
                              juce::Justification::centred, std::nullopt, std::nullopt,
                              ModMatrixTextLabelStatic_Margin, 4));
    textLabelStaticConfigs.emplace(ModMatrixTextLabelStatic_Amount,
        TextLabelStaticConfig(ModMatrixTextLabelStatic_Amount_Text, FontManager::Main, 12, false,
                              juce::Justification::centred));
    textLabelStaticConfigs.emplace(ModMatrixTextLabelStatic_BlockName,
        TextLabelStaticConfig(ModulationRow_Text, FontManager::Main, 11, false,
                              juce::Justification::centredLeft));

    textLabelStaticConfigs.emplace(MusicalScaleTextLabelStatic,
        TextLabelStaticConfig(MusicalScaleTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centredLeft,
                              std::nullopt, std::nullopt, MusicalScaleTextLabelStatic_Margin));

    textLabelStaticConfigs.emplace(WaveformDisplayTextLabelStatic,
        TextLabelStaticConfig(WaveformDisplay_Label, FontManager::Small, 13, false, juce::Justification::centred));

    textLabelStaticConfigs.emplace(VoiceTextLabelStatic,
        TextLabelStaticConfig(VoiceTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centredLeft,
                              std::nullopt, std::nullopt, VoiceTextLabelStatic_Margin));

    // Shares the voice captions' text and margin keys, since both sit in the one strip.
    textLabelStaticConfigs.emplace(KeyboardHighlightTextLabelStatic,
        TextLabelStaticConfig(VoiceTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centred,
                              std::nullopt, std::nullopt, VoiceTextLabelStatic_Margin));

    textLabelStaticConfigs.emplace(TuningTextLabelStatic,
        TextLabelStaticConfig(TuningTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centredLeft,
                              std::nullopt, std::nullopt, TuningTextLabelStatic_Margin));

    viewportHorizontalConfigs.emplace(HarmonicViewportHorizontal,
        ViewportHorizontalConfig(150.0f));
    viewportHorizontalConfigs.emplace(ModMatrixViewportHorizontal,
        ViewportHorizontalConfig(150.0f));
    viewportHorizontalConfigs.emplace(ModulatorRackViewportHorizontal,
        ViewportHorizontalConfig(150.0f));
    viewportHorizontalConfigs.emplace(ModulationBarViewportHorizontal,
        ViewportHorizontalConfig(150.0f));

    // The same 150 the harmonic editor's horizontal viewport uses. One number for both axes is what
    // makes a wheel gesture feel the same wherever it lands.
    viewportVerticalConfigs.emplace(TabAreaViewportVertical,
        ViewportVerticalConfig(150.0f));
    viewportVerticalConfigs.emplace(ManualViewport,
        ViewportVerticalConfig(150.0f));
    viewportVerticalConfigs.emplace(ModMatrixBodyViewport,
        ViewportVerticalConfig(150.0f));

    // Scrim opacity 0.72: the truncated bars have to stay legible enough to drag -- shaping a
    // spectrum above the count and then raising it is the whole point of a wash rather than a
    // hidden or disabled bank -- while reading unmistakably as "not sounding". A feel value,
    // picked to be retuned.
    harmonicEditorConfigs.emplace(HarmonicEditor,
        HarmonicEditorConfig(5, 40, 15, 0.01, 0.0, 0.03f, HarmonicEditor_Scrim, 0.72f));

    // Holds OscillatorPanel as a child key, so OvertoneComponent takes one key rather than two.
    // All four rows in pixels. 68 is the knob's own 60 plus its 4px margin on both sides, so the
    // row is exactly the footprint the knob claims rather than a box it floats in. 22px of toggle
    // is the smallest that keeps an 11px label legible inside a 3px margin.
    //
    // controlWidth 60 equals the knob's own width, which is what "the three controls line up with
    // the knob" means -- they are two numbers rather than one so the band can move later without
    // resizing the knob, and the layout holds only controlWidth >= the knob's width. toggleSpacing
    // 4 sits on top of the two 3px toggle margins already meeting, for ~10px of visible gap. All
    // four are feel values, picked inside the range the developer gave and meant to be retuned.
    // Holds the locked slot as a child key, so the strip takes one key rather than two. There is no
    // left gutter: one existed at 24px to hold the flow's up-turn, and the arrow moved out of the
    // strip on 2026-09-06. Slot width is deliberately NOT here either -- the locked slot's width
    // comes from its own panel config and the strip divides whatever is left five ways, which is
    // what keeps one owner for each of those numbers.
    //
    // The path numbers are feel values. 1.5px of stroke matches the computed waveform's trace -- a
    // 2px line at this length reads as a rule rather than a signal path. A 5px arrow with 4px of
    // spread is the largest chevron that still clears a 22px gutter with the stroke's own width
    // around it. The 6px corner radius currently draws nothing, the flow having lost its only corner
    // with the up-turn; it is kept for the branching a slot will eventually need.
    effectsStripConfigs.emplace(EffectsStripComponent,
        EffectsStripConfig(HarmonicGlobalsComponent, InsertSlotComponent, 22,
                           1.5f, 6, 5, 4,
                           EffectsStrip_Path, EffectsStrip_PathInactive,
                           EffectsStripComponent_Padding));

    // The same row heights and gap as the locked slot's, deliberately: the two kinds of slot sit
    // side by side in one bar, so their rows have to line up across it. The plus is 12px, matching
    // the placeholder glyph the strip drew before real slots existed, and the square around it is
    // 24px -- the middle cell of a 3x3 division of the shortest slot the layout permits.
    // 520x300 is a remap curve's worth of room -- roughly 1 px per harmonic across a 512-point
    // axis, against the 0.36 px a compact slot gives, which is the whole reason this system exists.
    // The minimum is half of that on each axis; below it the axes stop being readable. cascadeStep
    // 28 clears a 22px title bar, so a stacked window's bar is never hidden by the one on top of it.
    // Every one of these is a feel value, meant to be retuned once a real editor is in one.
    floatingWindowConfigs.emplace(FloatingWindow,
        FloatingWindowConfig(FloatingWindowPanel, 520, 300, 260, 150, 28, 14, 22,
                             FloatingWindowMenuButtonIcon, FloatingWindowMenuDropdown,
                             FloatingWindowDetachedStrip_Background));

    insertSlotConfigs.emplace(InsertSlotComponent,
        InsertSlotConfig(InsertSlotPanel, InsertSlotMenuDropdown, InsertSlotToggleButton,
                         InsertSlotTextLabelDraggable, InsertSlot_Disabled, InsertSlot_Dummy,
                         18, 18, 24, 4, 5, 12, 24, InsertSlotButtonIcon, FloatingWindowMenuButtonIcon,
                         InsertSlotComponent_Padding));

    // First-look values: one size for every effect type, retuned by eye once the canvas is on screen.
    effectFaceConfigs.emplace(EffectFace,
        EffectFaceConfig(EffectFacePanel, EffectFaceKnob, EffectFaceTextLabelStatic, EffectFaceBypassButton,
                         EffectFace_NodeInput, EffectFace_NodeOutput, EffectFace_NodeHover, EffectFace_Selection,
                         EffectVisualizer_Background, EffectVisualizer_Trace, EffectVisualizer_Grid,
                         EffectVisualizer_Text, EffectVisualizer_Tail,
                         176, 230, 72, 24, 5, 3, 2.0f));

    nodePopupConfigs.emplace(NodePopup,
        NodePopupConfig(NodePopupPanel, NodePopupKnob, NodePopupToggleButton, NodePopupButtonIcon,
                        NodePopupTextLabelStatic, 168, 30, 300));

    effectsCanvasConfigs.emplace(EffectsCanvas,
        EffectsCanvasConfig(EffectFace, NodePopup, EffectsCanvasMenuDropdown, EffectsCanvasButtonIcon,
                            EffectsCanvas_Background, EffectsCanvas_Cable, EffectsCanvas_CableSilenced,
                            EffectsCanvas_CableSoloed, EffectsCanvas_CableDelete, EffectsCanvas_Marquee, EffectsCanvas_Toast,
                            2.0f, 27, 40, 1500));

    // Holds HarmonicGlobalsPanel as a child key, so the component takes one key rather than two.
    // 14 + 18 of rows is 32, which leaves 44px of slack inside a 76px slot, split evenly above and
    // below -- the slot reserves nothing and insets nothing, so the group is centred in the whole
    // square. No padding key is passed at all: this face fills the square the strip gives it, and an
    // inset of its own would put back the gap the strip's three-sided escape exists to remove.
    // columnGap 4 sits on top of the two 2px widget margins already meeting between neighbours, for
    // ~8px of visible separation. All three are feel values, meant to be retuned once the strip is
    // on screen.
    harmonicGlobalsConfigs.emplace(HarmonicGlobalsComponent,
        HarmonicGlobalsConfig(HarmonicGlobalsPanel, HarmonicGlobalsTextLabelDraggable,
                              HarmonicGlobalsTextLabelDraggable_Count,
                              HarmonicGlobalsTextLabelStatic, 14, 18, 4));

    outputSectionConfigs.emplace(OutputSectionComponent,
        OutputSectionConfig(OutputSectionPanel, OutputKnob, OutputTextLabelDraggable,
                            OutputTextLabelStatic, OutputToggleButton,
                            16, 68, 20, 22, 60, 4, OutputSectionComponent_Padding,
                            OutputClipPanel, 22, OutputClipPanel_Padding));

    // 1.5px of trace rather than the envelope curve's 2: this line is 2048 points wide and can
    // double back on itself within a pixel column, where a thicker stroke fills in as a solid band
    // instead of reading as a waveform.
    // 0.22 of alpha on the rectangle: it has to read as the window a cycle can be triggered from,
    // without competing with the trace itself.
    waveformComputedViewConfigs.emplace(WaveformComputedViewComponent,
        WaveformComputedViewConfig(WaveformComputedView_Trace, 1.5f, 0.22f,
                                   WaveformComputedView_PhaseLine, 1.0f));

    // 30 Hz of refresh rather than 60: this is a picture of audio rather than a control being
    // dragged, and half the redraws is half the tap reads and half the trigger searches for a
    // difference the eye does not resolve on a trace this size.
    // 0.5 of hysteresis, measured rather than guessed -- it is what stops a half-amplitude 15th
    // harmonic re-arming the trigger around the fundamental's own zero crossing, which is the
    // failure that makes an unbanded search land half a cycle out.
    // 20 ms of window, which is one cycle of a 50 Hz bass note and a few dozen of anything treble.
    waveformMeasuredViewConfigs.emplace(WaveformMeasuredViewComponent,
        WaveformMeasuredViewConfig(WaveformMeasuredView_Trace, 1.5f, 30, 0.5f, 20.0));

    // 20 ms of attack against 400 ms of decay, which is the asymmetry decision 9 exists for: fast
    // enough that a kick's spectrum is legible as it happens, slow enough that a steady tone stops
    // flickering. Both in milliseconds so a refresh-rate change cannot silently alter the feel, and
    // both on the config rather than in Core/ so promoting them to menu options later is a config
    // change rather than a refactor.
    // 20 Hz to 22.5 kHz, FIXED regardless of sample rate -- an axis that moved with the host's rate
    // could not be compared against a scope elsewhere in the chain, which is the whole argument for
    // this view. Below a 45 kHz rate the top of the axis is simply unreachable and reads empty.
    // -100 dB of range with a line every 20, and a 1px grid against the trace's 1.5.
    spectrumMeasuredViewConfigs.emplace(SpectrumMeasuredViewComponent,
        SpectrumMeasuredViewConfig(SpectrumMeasuredView_Trace, 1.5f,
                                   SpectrumMeasuredView_Grid, 1.0f,
                                   SpectrumMeasuredView_AxisText, FontManager::Small, 10,
                                   30, 20.0, 400.0, -100.0f, 20.0, 22500.0, 20.0f));

    // Holds WaveformDisplayPanel as a child key, so WaveformDisplayComponent takes one key rather
    // than two. It names no trace: the block hosts a view and the view owns its own line.
    // 18px of button, against the envelope graph's 27. That one is a fit action reached mid-drag and
    // wants a comfortable target; this one is opened rarely and sits over a picture, so it is sized
    // to stay out of the way rather than to invite a click.
    // Five time options, chosen by the developer after using the previous four (5/10/20/50 ms) and
    // finding low notes hard to read: at 50 ms a 40 Hz fundamental gets two cycles, which is the
    // hardest length at which to see anything. The list now spans a single cycle of anything treble
    // up to a full second, where the trace shows the note's amplitude envelope rather than its wave
    // -- which is the readable picture on a bass note. 20 ms is kept as the default and is the
    // shortest offered: below it the trace is a handful of line segments, and the two shortest
    // options it replaces were never the ones being reached for.
    // Every value must stay at or under Constants::analysisMaxWindowMilliseconds; the view clamps as
    // a backstop, but this list is where the rule is actually kept. MeasuredViewReadPlanTests reads
    // this list directly, so an option added here is swept against every sample rate automatically.
    // The label is Small and 14px: it names the view rather than labelling a control, so it is sized
    // to be readable and ignorable at once.
    waveformDisplayConfigs.emplace(WaveformDisplayComponent,
        WaveformDisplayConfig(WaveformDisplayPanel, WaveformComputedViewComponent,
                              WaveformDisplayButtonIcon, WaveformDisplayMenuDropdown, 18,
                              WaveformMeasuredViewComponent, WaveformDisplay_Label,
                              FontManager::Small, 14,
                              { 20.0, 50.0, 100.0, 500.0, 1000.0 },
                              SpectrumMeasuredViewComponent,
                              WaveformDisplayTextLabelStatic, 36, 64, 32, 64, 4, 8));

    // The arrow's three numbers match the chain strip's flow exactly -- 1.5px of stroke, a 5px
    // arrowhead with 4px of spread -- so the exit reads as the same line leaving rather than as a
    // second kind of mark. They are authored here rather than read from the strip because the two
    // components own different pictures; the agreement is intentional, not structural.
    overtoneConfigs.emplace(OvertoneComponent,
        OvertoneConfig(OscillatorPanel, 3, 5, 1.5f, 5, 4, 6, Overtone_ExitArrow, Overtone_RowDivider));

    // Sized for the widest thing it has to hold, which is a modulation row's source name: "Mod Wheel"
    // beside the row's three controls needs more than the range line "0.10 - 16000.00" does.
    parameterPopupConfigs.emplace(ParameterPopup,
        ParameterPopupConfig(ParameterPopup_Background, ParameterPopup_Outline,
                             ParameterPopupTextLabelStatic_Name,
                             ParameterPopupTextLabelStatic_Range, TextEntry,
                             1.0f, 190, 74, ParameterPopup_Padding));

    // The gap is Constants::generatorMargin, so the stack keeps the rhythm of the margins around it.
    generatorListConfigs.emplace(GeneratorList, GeneratorListConfig(GeneratorAddSlot, 5, 48));

    // Node 10, bridge 37, dots 6, slot 32 and gap 2 fill the 87 from the cards' right edge to the scroll bar; eight
    // 24-tall slots with 8 between them are 276 of the tab.
    // The card is 4 + 16 + 16 + 2 + 8 rows of 38 with 2 between + 4 = 360 tall, and with 4 above it, 12 below it, the
    // 200-tall strips and 4 under them the tab is 580.
    channelStripConfigs.emplace(ChannelStrip,
        ChannelStripConfig(ChannelStripFader, ChannelStripKnob, ChannelStripPanKnob, MatrixCellField, ChannelStripTitle, ChannelStripLabel,
                           ChannelStripButton, ChannelStrip_Background, ChannelStrip_Outline, ChannelStrip_Meter,
                           4, 60, 36, 12, 14, 18, 16, 2, 14, 4, 12, 156, 40, 116));

    // The unison popup's six rows of 24 with 2 between, inside 4 of padding, are its 162.
    mixMatrixConfigs.emplace(MixMatrix,
        MixMatrixConfig(MatrixCellField, MatrixCellButton, MixMatrix_ModTint, MixMatrix_OutputTint, MixMatrix_Label,
                        EffectsCanvasMenuDropdown, MixMatrix_Glow, UnisonPopupPanel, UnisonPopupLabel, UnisonPopupField, MatrixDetuneKnob,
                        0.06f, 0.25f, 4, 24, 16, 38, 2, 2, 1, 18, 150, 188, 4, 24, 2, 46, 6,
                        MixMatrix_DiagonalTint, MixMatrix_LabelEmpty, 0.12f,
                        MixMatrix_Background, MixMatrix_Outline, MixMatrix_Arrow, 16, 12, 6, 8, MatrixCellCountField, 0.4f));

    routingStripConfigs.emplace(RoutingStrip,
        RoutingStripConfig(ConfirmPopup_Background, ConfirmPopup_Outline, ConfirmPopupButton_Text, EffectFace_Selection,
                           EffectsCanvas_Cable, EffectsCanvas_CableDelete, EffectFace_NodeOutput, EffectFace_NodeInput,
                           10, 37, 6, 32, 24, 8, 4, 1, 2, 2.0f, 1.0f));
    generatorAddSlotConfigs.emplace(GeneratorAddSlot, GeneratorAddSlotConfig(InsertSlotComponent));

    // 280x100 holds a two-line question over one row of 80x24 buttons inside 10px of padding.
    confirmPopupConfigs.emplace(ConfirmPopup,
        ConfirmPopupConfig(ConfirmPopup_Backdrop, 0.5f, ConfirmPopup_Background, ConfirmPopup_Outline,
                           ConfirmPopupTextLabelStatic_Message, ConfirmPopupButton,
                           1.0f, 280, 100, 80, 24, 8, ConfirmPopup_Padding));

    presetBrowserConfigs.emplace(PresetBrowserComponent,
        PresetBrowserConfig(PresetBrowserComponent_Background,
                            PresetBrowserButtonIcon, PresetBrowserMenuDropdown, 328, 28,
                            std::nullopt, PresetBrowserButtonIcon));

    presetBrowserConfigs.emplace(PresetBrowserComponentMain,
        // Its own button and dropdown keys, so the main window keeps its look while header-hosted browsers fill their strip.
        PresetBrowserConfig(PresetBrowserComponent_Background,
                            PresetBrowserButtonIconMain, PresetBrowserMenuDropdownMain, 500, 28, std::nullopt, ManualModeButtonIcon));

    // 200x60, the tuning unit's own authored size, because the two stack as a pair and a mismatched
    // width would read as two unrelated blocks. NO row height is authored: the three rows are equal
    // thirds of the padded content, which is how the tuning unit divides its own left column -- so
    // the two share a pitch by construction rather than by two numbers kept equal by hand.
    //
    // NO descriptor width either, as of 2026-09-11: the column is TuningComponent::labelBandWidth(),
    // so the two units share one implementation instead of an authored 48 here and a computed 56
    // there -- 8px apart at every width but the one they were measured at.
    musicalScaleConfigs.emplace(MusicalScaleComponent,
        MusicalScaleConfig(MusicalScaleMenuDropdown, MusicalScaleTextLabelStatic,
                           MusicalScaleToggleButton,
                           MusicalScaleComponent_Background, MusicalScaleComponent_Outline,
                           200, 60, MusicalScaleComponent_Padding));

    menuStepperConfigs.emplace(EffectEditorMenuStepper, MenuStepperConfig(MenuStepperButtonIcon, EffectsCanvasMenuDropdown));

    tuningConfigs.emplace(TuningComponent,
        TuningConfig(TuningTextLabelDraggable, TuningTextLabelDraggable_Octave,
                     TuningTextLabelStatic, TuningComponent_Background, TuningComponent_Outline,
                     200, 60, TuningComponent_Padding));
}

ConfigFactory& ConfigFactory::getInstance()
{
    static ConfigFactory instance;
    return instance;
}

const AhdsrConfig& ConfigFactory::getAhdsrConfig(ConfigKeys::AhdsrType key)
{
    return ahdsrConfigs.at(key);
}

const LfoConfig& ConfigFactory::getLfoConfig(ConfigKeys::LfoType key)
{
    return lfoConfigs.at(key);
}

const ModWheelConfig& ConfigFactory::getModWheelConfig(ConfigKeys::ModWheelType key)
{
    return modWheelConfigs.at(key);
}

const ModulationRowConfig& ConfigFactory::getModulationRowConfig(ConfigKeys::ModulationRowType key)
{
    return modulationRowConfigs.at(key);
}

const ModulationBarConfig& ConfigFactory::getModulationBarConfig(ConfigKeys::ModulationBarType key)
{
    return modulationBarConfigs.at(key);
}

const ModMatrixConfig& ConfigFactory::getModMatrixConfig(ConfigKeys::ModMatrixType key)
{
    return modMatrixConfigs.at(key);
}

const ModulationChipConfig& ConfigFactory::getModulationChipConfig(ConfigKeys::ModulationChipType key)
{
    return modulationChipConfigs.at(key);
}

const AhdsrGraphConfig& ConfigFactory::getAhdsrGraphConfig(ConfigKeys::AhdsrGraphType key)
{
    return ahdsrGraphConfigs.at(key);
}

const ChannelStripConfig& ConfigFactory::getChannelStripConfig(ConfigKeys::ChannelStripType key)
{
    return channelStripConfigs.at(key);
}

const MixMatrixConfig& ConfigFactory::getMixMatrixConfig(ConfigKeys::MixMatrixType key)
{
    return mixMatrixConfigs.at(key);
}

const RoutingStripConfig& ConfigFactory::getRoutingStripConfig(ConfigKeys::RoutingStripType key)
{
    return routingStripConfigs.at(key);
}

const GeneratorListConfig& ConfigFactory::getGeneratorListConfig(ConfigKeys::GeneratorListType key)
{
    return generatorListConfigs.at(key);
}

const GeneratorAddSlotConfig& ConfigFactory::getGeneratorAddSlotConfig(ConfigKeys::GeneratorAddSlotType key)
{
    return generatorAddSlotConfigs.at(key);
}

const ConfirmPopupConfig& ConfigFactory::getConfirmPopupConfig(ConfigKeys::ConfirmPopupType key)
{
    return confirmPopupConfigs.at(key);
}

const ConsoleConfig& ConfigFactory::getConsoleConfig(ConfigKeys::ConsoleType key)
{
    return consoleConfigs.at(key);
}

const KeyboardStripConfig& ConfigFactory::getKeyboardStripConfig(ConfigKeys::KeyboardStripType key)
{
    return keyboardStripConfigs.at(key);
}

const ManualConfig& ConfigFactory::getManualConfig(ConfigKeys::ManualType key)
{
    return manualConfigs.at(key);
}

const WheelConfig& ConfigFactory::getWheelConfig(ConfigKeys::WheelType key)
{
    return wheelConfigs.at(key);
}

const VoiceSectionConfig& ConfigFactory::getVoiceSectionConfig(ConfigKeys::VoiceSectionType key)
{
    return voiceSectionConfigs.at(key);
}

const CurveEditorConfig& ConfigFactory::getCurveEditorConfig(ConfigKeys::CurveEditorType key)
{
    return curveEditorConfigs.at(key);
}

const BoxSliderHorizontalConfig& ConfigFactory::getBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key)
{
    return boxSliderHorizontalConfigs.at(key);
}

const BoxSliderVerticalConfig& ConfigFactory::getBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key)
{
    return boxSliderVerticalConfigs.at(key);
}

const ButtonIconConfig& ConfigFactory::getButtonIconConfig(ConfigKeys::ButtonIconType key)
{
    return buttonIconConfigs.at(key);
}

const ButtonTextConfig& ConfigFactory::getButtonTextConfig(ConfigKeys::ButtonTextType key)
{
    return buttonTextConfigs.at(key);
}

const EdgeConfig& ConfigFactory::getEdgeConfig(ConfigKeys::EdgeType key)
{
    return edgeConfigs.at(key);
}

const HeaderConfig& ConfigFactory::getHeaderConfig(ConfigKeys::HeaderType key)
{
    return headerConfigs.at(key);
}

const FaderConfig& ConfigFactory::getFaderConfig(ConfigKeys::FaderType key)
{
    return faderConfigs.at(key);
}

const KnobConfig& ConfigFactory::getKnobConfig(ConfigKeys::KnobType key)
{
    return knobConfigs.at(key);
}

const MenuDropdownConfig& ConfigFactory::getMenuDropdownConfig(ConfigKeys::MenuDropdownType key)
{
    return menuDropdownConfigs.at(key);
}

const MenuItemConfig& ConfigFactory::getMenuItemConfig(ConfigKeys::MenuItemType key)
{
    return menuItemConfigs.at(key);
}

const PanelConfig& ConfigFactory::getPanelConfig(ConfigKeys::PanelType key)
{
    return panelConfigs.at(key);
}

const TextLabelDraggableConfig& ConfigFactory::getTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key)
{
    return textLabelDraggableConfigs.at(key);
}

const TextEntryConfig& ConfigFactory::getTextEntryConfig(ConfigKeys::TextEntryType key)
{
    return textEntryConfigs.at(key);
}

const TextLabelStaticConfig& ConfigFactory::getTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key)
{
    return textLabelStaticConfigs.at(key);
}

const TextTerminalConfig& ConfigFactory::getTextTerminalConfig(ConfigKeys::TextTerminalType key)
{
    return textTerminalConfigs.at(key);
}

const ViewportHorizontalConfig& ConfigFactory::getViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key)
{
    return viewportHorizontalConfigs.at(key);
}

const ViewportVerticalConfig& ConfigFactory::getViewportVerticalConfig(ConfigKeys::ViewportVerticalType key)
{
    return viewportVerticalConfigs.at(key);
}

const HarmonicEditorConfig& ConfigFactory::getHarmonicEditorConfig(ConfigKeys::HarmonicEditorType key)
{
    return harmonicEditorConfigs.at(key);
}

const MusicalScaleConfig& ConfigFactory::getMusicalScaleConfig(ConfigKeys::MusicalScaleType key)
{
    return musicalScaleConfigs.at(key);
}

const EffectsStripConfig& ConfigFactory::getEffectsStripConfig(ConfigKeys::EffectsStripType key)
{
    return effectsStripConfigs.at(key);
}

const FloatingWindowConfig& ConfigFactory::getFloatingWindowConfig(ConfigKeys::FloatingWindowType key)
{
    return floatingWindowConfigs.at(key);
}

const InsertSlotConfig& ConfigFactory::getInsertSlotConfig(ConfigKeys::InsertSlotType key)
{
    return insertSlotConfigs.at(key);
}

const EffectFaceConfig& ConfigFactory::getEffectFaceConfig(ConfigKeys::EffectFaceType key)
{
    return effectFaceConfigs.at(key);
}

const NodePopupConfig& ConfigFactory::getNodePopupConfig(ConfigKeys::NodePopupType key)
{
    return nodePopupConfigs.at(key);
}

const EffectsCanvasConfig& ConfigFactory::getEffectsCanvasConfig(ConfigKeys::EffectsCanvasType key)
{
    return effectsCanvasConfigs.at(key);
}

const HarmonicGlobalsConfig& ConfigFactory::getHarmonicGlobalsConfig(ConfigKeys::HarmonicGlobalsType key)
{
    return harmonicGlobalsConfigs.at(key);
}

const OutputSectionConfig& ConfigFactory::getOutputSectionConfig(ConfigKeys::OutputSectionType key)
{
    return outputSectionConfigs.at(key);
}

const OvertoneConfig& ConfigFactory::getOvertoneConfig(ConfigKeys::OvertoneType key)
{
    return overtoneConfigs.at(key);
}

const ScrollBarHorizontalConfig& ConfigFactory::getScrollBarHorizontalConfig(ConfigKeys::ScrollBarHorizontalType key)
{
    return scrollBarHorizontalConfigs.at(key);
}

const ParameterPopupConfig& ConfigFactory::getParameterPopupConfig(ConfigKeys::ParameterPopupType key)
{
    return parameterPopupConfigs.at(key);
}

const PresetBrowserConfig& ConfigFactory::getPresetBrowserConfig(ConfigKeys::PresetType key)
{
    return presetBrowserConfigs.at(key);
}

const MenuStepperConfig& ConfigFactory::getMenuStepperConfig(ConfigKeys::MenuStepperType key)
{
    return menuStepperConfigs.at(key);
}

const TuningConfig& ConfigFactory::getTuningConfig(ConfigKeys::TuningType key)
{
    return tuningConfigs.at(key);
}

const WaveformComputedViewConfig& ConfigFactory::getWaveformComputedViewConfig(ConfigKeys::WaveformComputedViewType key)
{
    return waveformComputedViewConfigs.at(key);
}

const SpectrumMeasuredViewConfig& ConfigFactory::getSpectrumMeasuredViewConfig(ConfigKeys::SpectrumMeasuredViewType key)
{
    return spectrumMeasuredViewConfigs.at(key);
}

const WaveformMeasuredViewConfig& ConfigFactory::getWaveformMeasuredViewConfig(ConfigKeys::WaveformMeasuredViewType key)
{
    return waveformMeasuredViewConfigs.at(key);
}

const WaveformDisplayConfig& ConfigFactory::getWaveformDisplayConfig(ConfigKeys::WaveformDisplayType key)
{
    return waveformDisplayConfigs.at(key);
}

const StateColorConfig& ConfigFactory::getStateColorConfig(ConfigKeys::StateColorType key)
{
    return stateColorConfigs.at(key);
}

void ConfigFactory::setAhdsrConfig(ConfigKeys::AhdsrType key, const AhdsrConfig& config)
{
    ahdsrConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setLfoConfig(ConfigKeys::LfoType key, const LfoConfig& config)
{
    lfoConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setModWheelConfig(ConfigKeys::ModWheelType key, const ModWheelConfig& config)
{
    modWheelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setModulationRowConfig(ConfigKeys::ModulationRowType key, const ModulationRowConfig& config)
{
    modulationRowConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setModulationBarConfig(ConfigKeys::ModulationBarType key, const ModulationBarConfig& config)
{
    modulationBarConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setModMatrixConfig(ConfigKeys::ModMatrixType key, const ModMatrixConfig& config)
{
    modMatrixConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setModulationChipConfig(ConfigKeys::ModulationChipType key, const ModulationChipConfig& config)
{
    modulationChipConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setAhdsrGraphConfig(ConfigKeys::AhdsrGraphType key, const AhdsrGraphConfig& config)
{
    ahdsrGraphConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setChannelStripConfig(ConfigKeys::ChannelStripType key, const ChannelStripConfig& config)
{
    channelStripConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMixMatrixConfig(ConfigKeys::MixMatrixType key, const MixMatrixConfig& config)
{
    mixMatrixConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setRoutingStripConfig(ConfigKeys::RoutingStripType key, const RoutingStripConfig& config)
{
    routingStripConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setGeneratorListConfig(ConfigKeys::GeneratorListType key, const GeneratorListConfig& config)
{
    generatorListConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setGeneratorAddSlotConfig(ConfigKeys::GeneratorAddSlotType key, const GeneratorAddSlotConfig& config)
{
    generatorAddSlotConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setConfirmPopupConfig(ConfigKeys::ConfirmPopupType key, const ConfirmPopupConfig& config)
{
    confirmPopupConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setConsoleConfig(ConfigKeys::ConsoleType key, const ConsoleConfig& config)
{
    consoleConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setManualConfig(ConfigKeys::ManualType key, const ManualConfig& config)
{
    manualConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setKeyboardStripConfig(ConfigKeys::KeyboardStripType key, const KeyboardStripConfig& config)
{
    keyboardStripConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setWheelConfig(ConfigKeys::WheelType key, const WheelConfig& config)
{
    wheelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setVoiceSectionConfig(ConfigKeys::VoiceSectionType key, const VoiceSectionConfig& config)
{
    voiceSectionConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setCurveEditorConfig(ConfigKeys::CurveEditorType key, const CurveEditorConfig& config)
{
    curveEditorConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key, const BoxSliderHorizontalConfig& config)
{
    boxSliderHorizontalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key, const BoxSliderVerticalConfig& config)
{
    boxSliderVerticalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setButtonIconConfig(ConfigKeys::ButtonIconType key, const ButtonIconConfig& config)
{
    buttonIconConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setButtonTextConfig(ConfigKeys::ButtonTextType key, const ButtonTextConfig& config)
{
    buttonTextConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setEdgeConfig(ConfigKeys::EdgeType key, const EdgeConfig& config)
{
    edgeConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHeaderConfig(ConfigKeys::HeaderType key, const HeaderConfig& config)
{
    headerConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setFaderConfig(ConfigKeys::FaderType key, const FaderConfig& config)
{
    faderConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setKnobConfig(ConfigKeys::KnobType key, const KnobConfig& config)
{
    knobConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMenuDropdownConfig(ConfigKeys::MenuDropdownType key, const MenuDropdownConfig& config)
{
    menuDropdownConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMenuItemConfig(ConfigKeys::MenuItemType key, const MenuItemConfig& config)
{
    menuItemConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setPanelConfig(ConfigKeys::PanelType key, const PanelConfig& config)
{
    panelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key, const TextLabelDraggableConfig& config)
{
    textLabelDraggableConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextEntryConfig(ConfigKeys::TextEntryType key, const TextEntryConfig& config)
{
    textEntryConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key, const TextLabelStaticConfig& config)
{
    textLabelStaticConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextTerminalConfig(ConfigKeys::TextTerminalType key, const TextTerminalConfig& config)
{
    textTerminalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key, const ViewportHorizontalConfig& config)
{
    viewportHorizontalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setViewportVerticalConfig(ConfigKeys::ViewportVerticalType key, const ViewportVerticalConfig& config)
{
    viewportVerticalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHarmonicEditorConfig(ConfigKeys::HarmonicEditorType key, const HarmonicEditorConfig& config)
{
    harmonicEditorConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMusicalScaleConfig(ConfigKeys::MusicalScaleType key, const MusicalScaleConfig& config)
{
    musicalScaleConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setEffectsStripConfig(ConfigKeys::EffectsStripType key, const EffectsStripConfig& config)
{
    effectsStripConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setFloatingWindowConfig(ConfigKeys::FloatingWindowType key, const FloatingWindowConfig& config)
{
    floatingWindowConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setInsertSlotConfig(ConfigKeys::InsertSlotType key, const InsertSlotConfig& config)
{
    insertSlotConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setEffectFaceConfig(ConfigKeys::EffectFaceType key, const EffectFaceConfig& config)
{
    effectFaceConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setNodePopupConfig(ConfigKeys::NodePopupType key, const NodePopupConfig& config)
{
    nodePopupConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setEffectsCanvasConfig(ConfigKeys::EffectsCanvasType key, const EffectsCanvasConfig& config)
{
    effectsCanvasConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHarmonicGlobalsConfig(ConfigKeys::HarmonicGlobalsType key, const HarmonicGlobalsConfig& config)
{
    harmonicGlobalsConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setOutputSectionConfig(ConfigKeys::OutputSectionType key, const OutputSectionConfig& config)
{
    outputSectionConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setOvertoneConfig(ConfigKeys::OvertoneType key, const OvertoneConfig& config)
{
    overtoneConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setScrollBarHorizontalConfig(ConfigKeys::ScrollBarHorizontalType key,
                                                const ScrollBarHorizontalConfig& config)
{
    scrollBarHorizontalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setParameterPopupConfig(ConfigKeys::ParameterPopupType key, const ParameterPopupConfig& config)
{
    parameterPopupConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setPresetBrowserConfig(ConfigKeys::PresetType key, const PresetBrowserConfig& config)
{
    presetBrowserConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMenuStepperConfig(ConfigKeys::MenuStepperType key, const MenuStepperConfig& config)
{
    menuStepperConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTuningConfig(ConfigKeys::TuningType key, const TuningConfig& config)
{
    tuningConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setWaveformComputedViewConfig(ConfigKeys::WaveformComputedViewType key, const WaveformComputedViewConfig& config)
{
    waveformComputedViewConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setSpectrumMeasuredViewConfig(ConfigKeys::SpectrumMeasuredViewType key, const SpectrumMeasuredViewConfig& config)
{
    spectrumMeasuredViewConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setWaveformMeasuredViewConfig(ConfigKeys::WaveformMeasuredViewType key, const WaveformMeasuredViewConfig& config)
{
    waveformMeasuredViewConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setWaveformDisplayConfig(ConfigKeys::WaveformDisplayType key, const WaveformDisplayConfig& config)
{
    waveformDisplayConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setStateColorConfig(ConfigKeys::StateColorType key, const StateColorConfig& config)
{
    stateColorConfigs.insert_or_assign(key, config);
}

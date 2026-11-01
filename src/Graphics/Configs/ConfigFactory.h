/*
  ==============================================================================

    ConfigFactory.h
    Created: 27 Jun 2026 11:03:15am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <map>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Configs/Components/BoxSliderHorizontalConfig.h"
#include "Graphics/Configs/Components/BoxSliderVerticalConfig.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"
#include "Graphics/Configs/Components/ButtonTextConfig.h"
#include "Graphics/Configs/Components/CurveEditorConfig.h"
#include "Graphics/Configs/Components/ModulationRowConfig.h"
#include "Graphics/Configs/Components/FaderConfig.h"
#include "Graphics/Configs/Components/HeaderConfig.h"
#include "Graphics/Configs/Components/KnobConfig.h"
#include "Graphics/Configs/Components/ScrollBarHorizontalConfig.h"
#include "Graphics/Configs/Components/MenuDropdownConfig.h"
#include "Graphics/Configs/Components/MenuItemConfig.h"
#include "Graphics/Configs/Components/PanelConfig.h"
#include "Graphics/Configs/Components/TextEntryConfig.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"
#include "Graphics/Configs/Components/TextLabelStaticConfig.h"
#include "Graphics/Configs/Components/TextTerminalConfig.h"
#include "Graphics/Configs/Components/ViewportHorizontalConfig.h"
#include "Graphics/Configs/Components/ViewportVerticalConfig.h"
#include "Graphics/Configs/Shared/EdgeConfig.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"
#include "Graphics/Configs/Units/MusicalScaleConfig.h"
#include "Generate/Overtone/Units/EffectsStripConfig.h"
#include "Generate/Overtone/Units/HarmonicGlobalsConfig.h"
#include "Generate/Overtone/Units/InsertSlotConfig.h"
#include "Effects/Canvas/EffectFaceConfig.h"
#include "Effects/Canvas/EffectsCanvasConfig.h"
#include "Effects/Canvas/NodePopupConfig.h"
#include "Graphics/Configs/Components/FloatingWindowConfig.h"
#include "Graphics/Configs/Units/OutputSectionConfig.h"
#include "Generate/GeneratorListConfig.h"
#include "Generate/Routing/RoutingStripConfig.h"
#include "Mix/UI/ChannelStripConfig.h"
#include "Mix/UI/MixMatrixConfig.h"
#include "Graphics/Configs/Units/ConfirmPopupConfig.h"
#include "Graphics/Configs/Units/ParameterPopupConfig.h"
#include "Graphics/Configs/Units/PresetBrowserConfig.h"
#include "Graphics/Configs/Units/MenuStepperConfig.h"
#include "Graphics/Configs/Units/TuningConfig.h"

// The configs that live outside Graphics/, because their components are generator-specific rather
// than part of the reusable component library.
// Plugin-specific rather than generator-specific: the console is not a reusable widget.
#include "Console/ConsoleConfig.h"
#include "Keyboard/KeyboardStripConfig.h"
#include "Keyboard/VoiceSectionConfig.h"
#include "Keyboard/WheelConfig.h"
#include "Manual/ManualConfig.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"
#include "Modulation/Ahdsr/AhdsrGraphConfig.h"
#include "Modulation/Lfo/LfoConfig.h"
#include "Modulation/ModWheel/ModWheelConfig.h"
#include "Modulation/ModulationBarConfig.h"
#include "Modulation/ModulationChipConfig.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Generate/Overtone/Units/HarmonicEditorConfig.h"
#include "Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h"
#include "Generate/Overtone/Units/Views/WaveformComputedViewConfig.h"
#include "Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h"
#include "Generate/Overtone/Units/WaveformDisplayConfig.h"
#include "Generate/Overtone/OvertoneConfig.h"

//==============================================================================

/**
    The single owner of every component's style config, keyed by the enums in ConfigKeys.h.

    One map, one getter and one setter per config type, all held in the same alphabetical order
    as the key enums themselves. That ordering is the only thing keeping twenty parallel
    families navigable, so keep it when adding an eighteenth. StateColorConfig is the one
    deliberate exception, kept last because every other family's colour fields are keys into it.

    Contract shared by every getter below -- stated once here rather than repeated thirty times:

    - A key with no entry **throws** std::out_of_range. There is no default config and no
      fallback; an unpopulated key is a programming error, not a runtime condition to handle.
    - The returned reference stays valid for the factory's lifetime, which is the program's.
      But the *value* behind it does not: the matching setter assigns in place, so a caller
      holding a reference sees the new style rather than keeping the old one. That is what makes
      live style editing possible, and it means a reference must never be treated as a snapshot.
    - Configs are populated once, in the private constructor. Nothing is lazily built, so the
      first getter call is no more expensive than the last.

    Ownership: singleton held in a function-local static. Not synchronized -- the setters mutate
    maps the getters read, so this is message-thread territory.
*/
class ConfigFactory
{
public:
    static ConfigFactory& getInstance();

    ConfigFactory(const ConfigFactory&) = delete;
    ConfigFactory& operator=(const ConfigFactory&) = delete;

    /** The AhdsrConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const AhdsrConfig&               getAhdsrConfig(ConfigKeys::AhdsrType key);
    /** The AhdsrGraphConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const AhdsrGraphConfig&          getAhdsrGraphConfig(ConfigKeys::AhdsrGraphType key);
    /** The ChannelStripConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ChannelStripConfig&        getChannelStripConfig(ConfigKeys::ChannelStripType key);

    /** The MixMatrixConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const MixMatrixConfig&           getMixMatrixConfig(ConfigKeys::MixMatrixType key);

    /** The RoutingStripConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const RoutingStripConfig&        getRoutingStripConfig(ConfigKeys::RoutingStripType key);

    /** The GeneratorListConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const GeneratorListConfig&       getGeneratorListConfig(ConfigKeys::GeneratorListType key);

    /** The GeneratorAddSlotConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const GeneratorAddSlotConfig&    getGeneratorAddSlotConfig(ConfigKeys::GeneratorAddSlotType key);

    /** The ConfirmPopupConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ConfirmPopupConfig&        getConfirmPopupConfig(ConfigKeys::ConfirmPopupType key);
    /** The ConsoleConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ConsoleConfig&             getConsoleConfig(ConfigKeys::ConsoleType key);
    /** The KeyboardStripConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const KeyboardStripConfig&       getKeyboardStripConfig(ConfigKeys::KeyboardStripType key);
    /** The ManualConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ManualConfig&              getManualConfig(ConfigKeys::ManualType key);
    /** The WheelConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const WheelConfig&               getWheelConfig(ConfigKeys::WheelType key);
    /** The VoiceSectionConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const VoiceSectionConfig&        getVoiceSectionConfig(ConfigKeys::VoiceSectionType key);
    /** The CurveEditorConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const CurveEditorConfig&         getCurveEditorConfig(ConfigKeys::CurveEditorType key);
    /** The LfoConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const LfoConfig&                 getLfoConfig(ConfigKeys::LfoType key);
    /** The ModWheelConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ModWheelConfig&            getModWheelConfig(ConfigKeys::ModWheelType key);
    /** The ModulationRowConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ModulationRowConfig&       getModulationRowConfig(ConfigKeys::ModulationRowType key);
    /** The ModulationBarConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ModulationBarConfig&       getModulationBarConfig(ConfigKeys::ModulationBarType key);
    /** The ModMatrixConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ModMatrixConfig&           getModMatrixConfig(ConfigKeys::ModMatrixType key);
    /** The ModulationChipConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ModulationChipConfig&      getModulationChipConfig(ConfigKeys::ModulationChipType key);
    /** The BoxSliderHorizontalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const BoxSliderHorizontalConfig& getBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key);
    /** The BoxSliderVerticalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const BoxSliderVerticalConfig&   getBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key);
    /** The ButtonIconConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ButtonIconConfig&          getButtonIconConfig(ConfigKeys::ButtonIconType key);
    /** The ButtonTextConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ButtonTextConfig&          getButtonTextConfig(ConfigKeys::ButtonTextType key);
    /** The EdgeConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const EdgeConfig&                getEdgeConfig(ConfigKeys::EdgeType key);
    /** The HeaderConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const HeaderConfig&              getHeaderConfig(ConfigKeys::HeaderType key);
    /** The FaderConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const FaderConfig&               getFaderConfig(ConfigKeys::FaderType key);
    /** The KnobConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const KnobConfig&                getKnobConfig(ConfigKeys::KnobType key);

    /** The ScrollBarHorizontalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ScrollBarHorizontalConfig& getScrollBarHorizontalConfig(ConfigKeys::ScrollBarHorizontalType key);
    /** The MenuDropdownConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const MenuDropdownConfig&        getMenuDropdownConfig(ConfigKeys::MenuDropdownType key);
    /** The MenuItemConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const MenuItemConfig&            getMenuItemConfig(ConfigKeys::MenuItemType key);
    /** The PanelConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const PanelConfig&               getPanelConfig(ConfigKeys::PanelType key);
    /** The TextEntryConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const TextEntryConfig&           getTextEntryConfig(ConfigKeys::TextEntryType key);
    /** The TextLabelDraggableConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const TextLabelDraggableConfig&  getTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key);
    /** The TextLabelStaticConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const TextLabelStaticConfig&     getTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key);
    /** The TextTerminalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const TextTerminalConfig&        getTextTerminalConfig(ConfigKeys::TextTerminalType key);
    /** The ViewportHorizontalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ViewportHorizontalConfig&  getViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key);
    /** The ViewportVerticalConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ViewportVerticalConfig&    getViewportVerticalConfig(ConfigKeys::ViewportVerticalType key);
    /** The HarmonicEditorConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const HarmonicEditorConfig&      getHarmonicEditorConfig(ConfigKeys::HarmonicEditorType key);
    /** The MusicalScaleConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const MusicalScaleConfig&        getMusicalScaleConfig(ConfigKeys::MusicalScaleType key);

    /** The EffectsStripConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const EffectsStripConfig&        getEffectsStripConfig(ConfigKeys::EffectsStripType key);

    /** The FloatingWindowConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const FloatingWindowConfig&      getFloatingWindowConfig(ConfigKeys::FloatingWindowType key);

    /** The InsertSlotConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const InsertSlotConfig&          getInsertSlotConfig(ConfigKeys::InsertSlotType key);

    /** The EffectFaceConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const EffectFaceConfig&          getEffectFaceConfig(ConfigKeys::EffectFaceType key);

    /** The NodePopupConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const NodePopupConfig&           getNodePopupConfig(ConfigKeys::NodePopupType key);

    /** The EffectsCanvasConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const EffectsCanvasConfig&       getEffectsCanvasConfig(ConfigKeys::EffectsCanvasType key);

    /** The HarmonicGlobalsConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const HarmonicGlobalsConfig&     getHarmonicGlobalsConfig(ConfigKeys::HarmonicGlobalsType key);

    /** The OutputSectionConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const OutputSectionConfig&       getOutputSectionConfig(ConfigKeys::OutputSectionType key);
    /** The OvertoneConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const OvertoneConfig&            getOvertoneConfig(ConfigKeys::OvertoneType key);
    /** The ParameterPopupConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const ParameterPopupConfig&      getParameterPopupConfig(ConfigKeys::ParameterPopupType key);
    /** The PresetBrowserConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const PresetBrowserConfig&       getPresetBrowserConfig(ConfigKeys::PresetType key);
    /** The MenuStepperConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const MenuStepperConfig&         getMenuStepperConfig(ConfigKeys::MenuStepperType key);
    /** The TuningConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const TuningConfig&              getTuningConfig(ConfigKeys::TuningType key);
    /** The WaveformComputedViewConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const WaveformComputedViewConfig& getWaveformComputedViewConfig(ConfigKeys::WaveformComputedViewType key);
    /** The SpectrumMeasuredViewConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const SpectrumMeasuredViewConfig& getSpectrumMeasuredViewConfig(ConfigKeys::SpectrumMeasuredViewType key);
    /** The WaveformMeasuredViewConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const WaveformMeasuredViewConfig& getWaveformMeasuredViewConfig(ConfigKeys::WaveformMeasuredViewType key);
    /** The WaveformDisplayConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const WaveformDisplayConfig&     getWaveformDisplayConfig(ConfigKeys::WaveformDisplayType key);
    /** The StateColorConfig registered for `key`. Throws if that key was never populated. */
    [[nodiscard]] const StateColorConfig&          getStateColorConfig(ConfigKeys::StateColorType key);

    /** Registers or replaces `key`'s AhdsrConfig. Existing references to it see the new value. */
    void setAhdsrConfig(ConfigKeys::AhdsrType key, const AhdsrConfig& config);
    /** Registers or replaces `key`'s AhdsrGraphConfig. Existing references to it see the new value. */
    void setAhdsrGraphConfig(ConfigKeys::AhdsrGraphType key, const AhdsrGraphConfig& config);
    /** Registers or replaces `key`'s ChannelStripConfig. Existing references to it see the new value. */
    void setChannelStripConfig(ConfigKeys::ChannelStripType key, const ChannelStripConfig& config);

    /** Registers or replaces `key`'s MixMatrixConfig. Existing references to it see the new value. */
    void setMixMatrixConfig(ConfigKeys::MixMatrixType key, const MixMatrixConfig& config);

    /** Registers or replaces `key`'s RoutingStripConfig. Existing references to it see the new value. */
    void setRoutingStripConfig(ConfigKeys::RoutingStripType key, const RoutingStripConfig& config);

    /** Registers or replaces `key`'s GeneratorListConfig. Existing references to it see the new value. */
    void setGeneratorListConfig(ConfigKeys::GeneratorListType key, const GeneratorListConfig& config);

    /** Registers or replaces `key`'s GeneratorAddSlotConfig. Existing references to it see the new value. */
    void setGeneratorAddSlotConfig(ConfigKeys::GeneratorAddSlotType key, const GeneratorAddSlotConfig& config);

    /** Registers or replaces `key`'s ConfirmPopupConfig. Existing references to it see the new value. */
    void setConfirmPopupConfig(ConfigKeys::ConfirmPopupType key, const ConfirmPopupConfig& config);
    /** Registers or replaces `key`'s ConsoleConfig. Existing references to it see the new value. */
    void setConsoleConfig(ConfigKeys::ConsoleType key, const ConsoleConfig& config);
    /** Registers or replaces `key`'s KeyboardStripConfig. Existing references to it see the new value. */
    void setKeyboardStripConfig(ConfigKeys::KeyboardStripType key, const KeyboardStripConfig& config);
    /** Registers or replaces `key`'s ManualConfig. Existing references to it see the new value. */
    void setManualConfig(ConfigKeys::ManualType key, const ManualConfig& config);
    /** Registers or replaces `key`'s WheelConfig. Existing references to it see the new value. */
    void setWheelConfig(ConfigKeys::WheelType key, const WheelConfig& config);
    /** Registers or replaces `key`'s VoiceSectionConfig. Existing references to it see the new value. */
    void setVoiceSectionConfig(ConfigKeys::VoiceSectionType key, const VoiceSectionConfig& config);
    /** Registers or replaces `key`'s CurveEditorConfig. Existing references to it see the new value. */
    void setCurveEditorConfig(ConfigKeys::CurveEditorType key, const CurveEditorConfig& config);
    /** Registers or replaces `key`'s LfoConfig. Existing references to it see the new value. */
    void setLfoConfig(ConfigKeys::LfoType key, const LfoConfig& config);
    /** Registers or replaces `key`'s ModWheelConfig. Existing references to it see the new value. */
    void setModWheelConfig(ConfigKeys::ModWheelType key, const ModWheelConfig& config);
    /** Registers or replaces `key`'s ModulationRowConfig. Existing references to it see the new value. */
    void setModulationRowConfig(ConfigKeys::ModulationRowType key, const ModulationRowConfig& config);
    /** Registers or replaces `key`'s ModulationBarConfig. Existing references to it see the new value. */
    void setModulationBarConfig(ConfigKeys::ModulationBarType key, const ModulationBarConfig& config);
    /** Registers or replaces `key`'s ModMatrixConfig. Existing references to it see the new value. */
    void setModMatrixConfig(ConfigKeys::ModMatrixType key, const ModMatrixConfig& config);
    /** Registers or replaces `key`'s ModulationChipConfig. Existing references to it see the new value. */
    void setModulationChipConfig(ConfigKeys::ModulationChipType key, const ModulationChipConfig& config);
    /** Registers or replaces `key`'s BoxSliderHorizontalConfig. Existing references to it see the new value. */
    void setBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key, const BoxSliderHorizontalConfig& config);
    /** Registers or replaces `key`'s BoxSliderVerticalConfig. Existing references to it see the new value. */
    void setBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key, const BoxSliderVerticalConfig& config);
    /** Registers or replaces `key`'s ButtonIconConfig. Existing references to it see the new value. */
    void setButtonIconConfig(ConfigKeys::ButtonIconType key, const ButtonIconConfig& config);
    /** Registers or replaces `key`'s ButtonTextConfig. Existing references to it see the new value. */
    void setButtonTextConfig(ConfigKeys::ButtonTextType key, const ButtonTextConfig& config);
    /** Registers or replaces `key`'s EdgeConfig. Existing references to it see the new value. */
    void setEdgeConfig(ConfigKeys::EdgeType key, const EdgeConfig& config);
    /** Registers or replaces `key`'s HeaderConfig. Existing references to it see the new value. */
    void setHeaderConfig(ConfigKeys::HeaderType key, const HeaderConfig& config);
    /** Registers or replaces `key`'s FaderConfig. Existing references to it see the new value. */
    void setFaderConfig(ConfigKeys::FaderType key, const FaderConfig& config);
    /** Registers or replaces `key`'s KnobConfig. Existing references to it see the new value. */
    void setKnobConfig(ConfigKeys::KnobType key, const KnobConfig& config);

    /** Registers or replaces `key`'s ScrollBarHorizontalConfig. Existing references to it see the new value. */
    void setScrollBarHorizontalConfig(ConfigKeys::ScrollBarHorizontalType key, const ScrollBarHorizontalConfig& config);
    /** Registers or replaces `key`'s MenuDropdownConfig. Existing references to it see the new value. */
    void setMenuDropdownConfig(ConfigKeys::MenuDropdownType key, const MenuDropdownConfig& config);
    /** Registers or replaces `key`'s MenuItemConfig. Existing references to it see the new value. */
    void setMenuItemConfig(ConfigKeys::MenuItemType key, const MenuItemConfig& config);
    /** Registers or replaces `key`'s PanelConfig. Existing references to it see the new value. */
    void setPanelConfig(ConfigKeys::PanelType key, const PanelConfig& config);
    /** Registers or replaces `key`'s TextEntryConfig. Existing references to it see the new value. */
    void setTextEntryConfig(ConfigKeys::TextEntryType key, const TextEntryConfig& config);
    /** Registers or replaces `key`'s TextLabelDraggableConfig. Existing references to it see the new value. */
    void setTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key, const TextLabelDraggableConfig& config);
    /** Registers or replaces `key`'s TextLabelStaticConfig. Existing references to it see the new value. */
    void setTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key, const TextLabelStaticConfig& config);
    /** Registers or replaces `key`'s TextTerminalConfig. Existing references to it see the new value. */
    void setTextTerminalConfig(ConfigKeys::TextTerminalType key, const TextTerminalConfig& config);
    /** Registers or replaces `key`'s ViewportHorizontalConfig. Existing references to it see the new value. */
    void setViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key, const ViewportHorizontalConfig& config);
    /** Registers or replaces `key`'s ViewportVerticalConfig. Existing references to it see the new value. */
    void setViewportVerticalConfig(ConfigKeys::ViewportVerticalType key, const ViewportVerticalConfig& config);
    /** Registers or replaces `key`'s HarmonicEditorConfig. Existing references to it see the new value. */
    void setHarmonicEditorConfig(ConfigKeys::HarmonicEditorType key, const HarmonicEditorConfig& config);
    /** Registers or replaces `key`'s MusicalScaleConfig. Existing references to it see the new value. */
    void setMusicalScaleConfig(ConfigKeys::MusicalScaleType key, const MusicalScaleConfig& config);

    /** Registers or replaces `key`'s EffectsStripConfig. Existing references to it see the new value. */
    void setEffectsStripConfig(ConfigKeys::EffectsStripType key, const EffectsStripConfig& config);

    /** Registers or replaces `key`'s FloatingWindowConfig. Existing references to it see the new value. */
    void setFloatingWindowConfig(ConfigKeys::FloatingWindowType key, const FloatingWindowConfig& config);

    /** Registers or replaces `key`'s InsertSlotConfig. Existing references to it see the new value. */
    void setInsertSlotConfig(ConfigKeys::InsertSlotType key, const InsertSlotConfig& config);

    /** Registers or replaces `key`'s EffectFaceConfig. Existing references to it see the new value. */
    void setEffectFaceConfig(ConfigKeys::EffectFaceType key, const EffectFaceConfig& config);

    /** Registers or replaces `key`'s NodePopupConfig. Existing references to it see the new value. */
    void setNodePopupConfig(ConfigKeys::NodePopupType key, const NodePopupConfig& config);

    /** Registers or replaces `key`'s EffectsCanvasConfig. Existing references to it see the new value. */
    void setEffectsCanvasConfig(ConfigKeys::EffectsCanvasType key, const EffectsCanvasConfig& config);

    /** Registers or replaces `key`'s HarmonicGlobalsConfig. Existing references to it see the new value. */
    void setHarmonicGlobalsConfig(ConfigKeys::HarmonicGlobalsType key, const HarmonicGlobalsConfig& config);

    /** Registers or replaces `key`'s OutputSectionConfig. Existing references to it see the new value. */
    void setOutputSectionConfig(ConfigKeys::OutputSectionType key, const OutputSectionConfig& config);
    /** Registers or replaces `key`'s OvertoneConfig. Existing references to it see the new value. */
    void setOvertoneConfig(ConfigKeys::OvertoneType key, const OvertoneConfig& config);
    /** Registers or replaces `key`'s ParameterPopupConfig. Existing references to it see the new value. */
    void setParameterPopupConfig(ConfigKeys::ParameterPopupType key, const ParameterPopupConfig& config);
    /** Registers or replaces `key`'s PresetBrowserConfig. Existing references to it see the new value. */
    void setPresetBrowserConfig(ConfigKeys::PresetType key, const PresetBrowserConfig& config);
    /** Registers or replaces `key`'s MenuStepperConfig. Existing references to it see the new value. */
    void setMenuStepperConfig(ConfigKeys::MenuStepperType key, const MenuStepperConfig& config);
    /** Registers or replaces `key`'s TuningConfig. Existing references to it see the new value. */
    void setTuningConfig(ConfigKeys::TuningType key, const TuningConfig& config);
    /** Registers or replaces `key`'s WaveformComputedViewConfig. Existing references to it see the new value. */
    void setWaveformComputedViewConfig(ConfigKeys::WaveformComputedViewType key, const WaveformComputedViewConfig& config);
    /** Registers or replaces `key`'s SpectrumMeasuredViewConfig. Existing references to it see the new value. */
    void setSpectrumMeasuredViewConfig(ConfigKeys::SpectrumMeasuredViewType key, const SpectrumMeasuredViewConfig& config);
    /** Registers or replaces `key`'s WaveformMeasuredViewConfig. Existing references to it see the new value. */
    void setWaveformMeasuredViewConfig(ConfigKeys::WaveformMeasuredViewType key, const WaveformMeasuredViewConfig& config);
    /** Registers or replaces `key`'s WaveformDisplayConfig. Existing references to it see the new value. */
    void setWaveformDisplayConfig(ConfigKeys::WaveformDisplayType key, const WaveformDisplayConfig& config);
    /** Registers or replaces `key`'s StateColorConfig. Existing references to it see the new value. */
    void setStateColorConfig(ConfigKeys::StateColorType key, const StateColorConfig& config);

private:
    /**
        Populates every map with the project's authored styles.

        This is where all style data actually lives -- the configs are constructed here, in one
        pass, rather than being loaded or built lazily. StateColorConfigs are emplaced first,
        because every other family's colour fields are keys into them.
    */
    ConfigFactory();

    std::map<ConfigKeys::AhdsrType,               AhdsrConfig>               ahdsrConfigs;
    std::map<ConfigKeys::AhdsrGraphType,          AhdsrGraphConfig>          ahdsrGraphConfigs;
    std::map<ConfigKeys::ConfirmPopupType,        ConfirmPopupConfig>        confirmPopupConfigs;
    std::map<ConfigKeys::GeneratorListType,       GeneratorListConfig>       generatorListConfigs;
    std::map<ConfigKeys::RoutingStripType,        RoutingStripConfig>        routingStripConfigs;
    std::map<ConfigKeys::MixMatrixType,           MixMatrixConfig>           mixMatrixConfigs;
    std::map<ConfigKeys::ChannelStripType,        ChannelStripConfig>        channelStripConfigs;
    std::map<ConfigKeys::GeneratorAddSlotType,    GeneratorAddSlotConfig>    generatorAddSlotConfigs;
    std::map<ConfigKeys::ConsoleType,             ConsoleConfig>             consoleConfigs;
    std::map<ConfigKeys::KeyboardStripType,       KeyboardStripConfig>       keyboardStripConfigs;
    std::map<ConfigKeys::ManualType,              ManualConfig>              manualConfigs;
    std::map<ConfigKeys::WheelType,               WheelConfig>               wheelConfigs;
    std::map<ConfigKeys::VoiceSectionType,        VoiceSectionConfig>        voiceSectionConfigs;
    std::map<ConfigKeys::CurveEditorType,         CurveEditorConfig>         curveEditorConfigs;
    std::map<ConfigKeys::LfoType,                 LfoConfig>                 lfoConfigs;
    std::map<ConfigKeys::ModWheelType,            ModWheelConfig>            modWheelConfigs;
    std::map<ConfigKeys::ModulationRowType,       ModulationRowConfig>       modulationRowConfigs;
    std::map<ConfigKeys::ModulationBarType,       ModulationBarConfig>       modulationBarConfigs;
    std::map<ConfigKeys::ModMatrixType,           ModMatrixConfig>           modMatrixConfigs;
    std::map<ConfigKeys::ModulationChipType,      ModulationChipConfig>      modulationChipConfigs;
    std::map<ConfigKeys::BoxSliderHorizontalType, BoxSliderHorizontalConfig> boxSliderHorizontalConfigs;
    std::map<ConfigKeys::BoxSliderVerticalType,   BoxSliderVerticalConfig>   boxSliderVerticalConfigs;
    std::map<ConfigKeys::ButtonIconType,          ButtonIconConfig>          buttonIconConfigs;
    std::map<ConfigKeys::ButtonTextType,          ButtonTextConfig>          buttonTextConfigs;
    std::map<ConfigKeys::EdgeType,                EdgeConfig>                edgeConfigs;
    std::map<ConfigKeys::HeaderType,              HeaderConfig>              headerConfigs;
    std::map<ConfigKeys::FaderType,               FaderConfig>               faderConfigs;
    std::map<ConfigKeys::KnobType,                KnobConfig>                knobConfigs;
    std::map<ConfigKeys::ScrollBarHorizontalType, ScrollBarHorizontalConfig> scrollBarHorizontalConfigs;
    std::map<ConfigKeys::MenuDropdownType,        MenuDropdownConfig>        menuDropdownConfigs;
    std::map<ConfigKeys::MenuItemType,            MenuItemConfig>            menuItemConfigs;
    std::map<ConfigKeys::PanelType,               PanelConfig>               panelConfigs;
    std::map<ConfigKeys::TextEntryType,           TextEntryConfig>           textEntryConfigs;
    std::map<ConfigKeys::TextLabelDraggableType,  TextLabelDraggableConfig>  textLabelDraggableConfigs;
    std::map<ConfigKeys::TextLabelStaticType,     TextLabelStaticConfig>     textLabelStaticConfigs;
    std::map<ConfigKeys::TextTerminalType,        TextTerminalConfig>        textTerminalConfigs;
    std::map<ConfigKeys::ViewportHorizontalType,  ViewportHorizontalConfig>  viewportHorizontalConfigs;
    std::map<ConfigKeys::ViewportVerticalType,    ViewportVerticalConfig>    viewportVerticalConfigs;
    std::map<ConfigKeys::HarmonicEditorType,      HarmonicEditorConfig>      harmonicEditorConfigs;
    std::map<ConfigKeys::MusicalScaleType,        MusicalScaleConfig>        musicalScaleConfigs;
    std::map<ConfigKeys::EffectsStripType,        EffectsStripConfig>        effectsStripConfigs;
    std::map<ConfigKeys::FloatingWindowType,      FloatingWindowConfig>      floatingWindowConfigs;
    std::map<ConfigKeys::InsertSlotType,          InsertSlotConfig>          insertSlotConfigs;
    std::map<ConfigKeys::EffectFaceType,          EffectFaceConfig>          effectFaceConfigs;
    std::map<ConfigKeys::NodePopupType,           NodePopupConfig>           nodePopupConfigs;
    std::map<ConfigKeys::EffectsCanvasType,       EffectsCanvasConfig>       effectsCanvasConfigs;
    std::map<ConfigKeys::HarmonicGlobalsType,     HarmonicGlobalsConfig>     harmonicGlobalsConfigs;
    std::map<ConfigKeys::OutputSectionType,       OutputSectionConfig>       outputSectionConfigs;
    std::map<ConfigKeys::OvertoneType,            OvertoneConfig>            overtoneConfigs;
    std::map<ConfigKeys::ParameterPopupType,      ParameterPopupConfig>      parameterPopupConfigs;
    std::map<ConfigKeys::PresetType,              PresetBrowserConfig>       presetBrowserConfigs;
    std::map<ConfigKeys::MenuStepperType,         MenuStepperConfig>         menuStepperConfigs;
    std::map<ConfigKeys::TuningType,              TuningConfig>              tuningConfigs;
    std::map<ConfigKeys::WaveformComputedViewType, WaveformComputedViewConfig> waveformComputedViewConfigs;
    std::map<ConfigKeys::WaveformMeasuredViewType, WaveformMeasuredViewConfig> waveformMeasuredViewConfigs;
    std::map<ConfigKeys::SpectrumMeasuredViewType, SpectrumMeasuredViewConfig> spectrumMeasuredViewConfigs;
    std::map<ConfigKeys::WaveformDisplayType,     WaveformDisplayConfig>     waveformDisplayConfigs;
    std::map<ConfigKeys::StateColorType,          StateColorConfig>          stateColorConfigs;
};

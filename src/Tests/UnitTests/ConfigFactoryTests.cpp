/*
  ==============================================================================

    ConfigFactoryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    One whole-object round-trip per ConfigFactory get/set pair: rebuild the stored config from
    every one of its getters, flip a single field, store it, read it back and compare the whole
    object, then put the original back — ConfigFactory is a process-wide singleton, so a value
    left flipped would leak into whatever runs next (other tests, or real usage in this process).

    Comparing whole objects is the point, and it is what these tests used to get wrong. Each one
    asserted only on the field it flipped, and rebuilt the config from a getter list that stopped
    at getFixedHeight() — so every field added after that (the margin and padding keys of the
    2026-08 box-model rollout) was silently reconstructed as std::nullopt, and eight of these
    families were round-tripping less than they claimed. A serialization bug in a margin key would
    have passed. The rebuild lambdas below therefore name *every* constructor parameter, and
    roundTrip()'s first assertion is what fails if a future field is added without being named here.

    The flipped field is fixedWidth for most families: toggled between std::nullopt and a sentinel
    no real config entry uses, so the flip is meaningful whether the entry starts out flexible or
    already fixed on that axis. AhdsrGraphConfig, EdgeConfig, HarmonicEditorConfig, OvertoneConfig,
    WaveformComputedViewConfig, WaveformMeasuredViewConfig, SpectrumMeasuredViewConfig,
    WaveformDisplayConfig, CurveEditorConfig, ConsoleConfig, KeyboardStripConfig, WheelConfig, VoiceSectionConfig and StateColorConfig carry no
    fixed size, so each flips a field it does have.
*/
class ConfigFactoryTests : public juce::UnitTest
{
public:
    ConfigFactoryTests() : juce::UnitTest("ConfigFactory", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        beginTest("AhdsrConfig");
        {
            const auto key = ConfigKeys::Ahdsr;
            const auto original = factory.getAhdsrConfig(key);
            roundTrip([&] { return factory.getAhdsrConfig(key); },
                      [&](const AhdsrConfig& config) { factory.setAhdsrConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return AhdsrConfig(original.getPanelKey(), original.getGraphKey(),
                                             original.getKnobKey(), original.getTimeFieldKey(),
                                             original.getSustainFieldKey(), original.getDescriptorKey(),
                                             original.getScrollBarKey(),
                                             original.getGraphHeightRatio(), original.getStageNameHeight(),
                                             original.getStageValueHeight(), original.getScrollBarHeight(),
                                             fixedWidth, original.getFixedHeight(),
                                             original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("AhdsrGraphConfig");
        {
            const auto key = ConfigKeys::AhdsrGraph;
            const auto original = factory.getAhdsrGraphConfig(key);
            roundTrip([&] { return factory.getAhdsrGraphConfig(key); },
                      [&](const AhdsrGraphConfig& config) { factory.setAhdsrGraphConfig(key, config); },
                      [&](const std::optional<int> sustainPlateauWidth)
                      {
                          return AhdsrGraphConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                  original.getCurveKey(), original.getHandleKey(),
                                                  original.getTensionHandleKey(), original.getFitButtonKey(),
                                                  original.getOutlineWidth(), original.getCurveThickness(),
                                                  original.getCurveFillOpacity(), original.getHandleRadius(),
                                                  original.getTensionHandleRadius(), original.getGrabRadius(),
                                                  original.getMinTensionStageWidth(),
                                                  sustainPlateauWidth.value_or(0), original.getDefaultVisibleMs(),
                                                  original.getMinEnvelopeWidthFraction(),
                                                  original.getFitButtonSize(),
                                                  original.getMarginKey(), original.getPaddingKey());
                      },
                      // This family carries no fixed size, so it flips the plateau width instead --
                      // wrapped in an optional only because that is the shape roundTrip() takes.
                      std::optional<int>(original.getSustainPlateauWidth()),
                      std::optional<int>(original.getSustainPlateauWidth() + 7));
        }

        beginTest("ScrollBarHorizontalConfig");
        {
            const auto key = ConfigKeys::AhdsrScrollBarHorizontal;
            const auto original = factory.getScrollBarHorizontalConfig(key);
            roundTrip([&] { return factory.getScrollBarHorizontalConfig(key); },
                      [&](const ScrollBarHorizontalConfig& config) { factory.setScrollBarHorizontalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ScrollBarHorizontalConfig(original.getTrackKey(), original.getThumbKey(),
                                                           original.getBarThickness(), original.getCornerRadius(),
                                                           original.getMinThumbWidth(),
                                                           fixedWidth, original.getFixedHeight(),
                                                           original.getMarginKey(), original.getPaddingKey(),
                                                           original.getZoomHandleWidth());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("BoxSliderHorizontalConfig");
        {
            const auto key = ConfigKeys::ControlBoxSliderHorizontal;
            const auto original = factory.getBoxSliderHorizontalConfig(key);
            roundTrip([&] { return factory.getBoxSliderHorizontalConfig(key); },
                      [&](const BoxSliderHorizontalConfig& config) { factory.setBoxSliderHorizontalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return BoxSliderHorizontalConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                           original.getValueDisplayKey(), original.getOutlineWidth(),
                                                           original.isModulatable(), original.isReverseValue(),
                                                           original.getDragSensitivity(),
                                                           fixedWidth, original.getFixedHeight(),
                                                           original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("BoxSliderVerticalConfig");
        {
            const auto key = ConfigKeys::HarmonicBoxSliderVertical;
            const auto original = factory.getBoxSliderVerticalConfig(key);
            roundTrip([&] { return factory.getBoxSliderVerticalConfig(key); },
                      [&](const BoxSliderVerticalConfig& config) { factory.setBoxSliderVerticalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return BoxSliderVerticalConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                         original.getValueDisplayKey(), original.getOutlineWidth(),
                                                         original.isModulatable(), original.isReverseValue(),
                                                         original.getDragSensitivity(),
                                                         fixedWidth, original.getFixedHeight(),
                                                         original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("ButtonIconConfig");
        {
            const auto key = ConfigKeys::PresetBrowserButtonIcon;
            const auto original = factory.getButtonIconConfig(key);
            roundTrip([&] { return factory.getButtonIconConfig(key); },
                      [&](const ButtonIconConfig& config) { factory.setButtonIconConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ButtonIconConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                  original.getIconKey(), original.getFont(), original.getTextHeight(),
                                                  original.getOutlineWidth(), original.getOutlineRounding(),
                                                  fixedWidth, original.getFixedHeight(), original.getMarginKey(),
                                                  original.isLatching());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("ButtonTextConfig");
        {
            const auto key = ConfigKeys::CloseButton;
            const auto original = factory.getButtonTextConfig(key);
            roundTrip([&] { return factory.getButtonTextConfig(key); },
                      [&](const ButtonTextConfig& config) { factory.setButtonTextConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ButtonTextConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                  original.getTextKey(), original.getFont(), original.getTextHeight(),
                                                  original.getOutlineWidth(), original.getOutlineRounding(),
                                                  original.isLatching(),
                                                  fixedWidth, original.getFixedHeight());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("EdgeConfig");
        {
            // No fixed size to flip, so this flips the left edge instead -- the same "a field it
            // does have" substitution the other three sizeless configs make below.
            const auto key = ConfigKeys::PresetBrowserButtonIcon_Margin;
            const auto original = factory.getEdgeConfig(key);
            constexpr int flippedLeft = 41;
            roundTrip([&] { return factory.getEdgeConfig(key); },
                      [&](const EdgeConfig& config) { factory.setEdgeConfig(key, config); },
                      [&](const int left)
                      {
                          return EdgeConfig(original.getTop(), original.getRight(), original.getBottom(), left);
                      },
                      original.getLeft(), flippedLeft);
        }

        beginTest("HeaderConfig");
        {
            const auto key = ConfigKeys::OscillatorHeader;
            const auto original = factory.getHeaderConfig(key);
            roundTrip([&] { return factory.getHeaderConfig(key); },
                      [&](const HeaderConfig& config) { factory.setHeaderConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return HeaderConfig(
                              original.hasCloseButton() ? std::optional(original.getCloseButtonKey()) : std::nullopt,
                              original.hasMinimizeButton() ? std::optional(original.getMinimizeButtonKey()) : std::nullopt,
                              original.hasPresetBrowser() ? std::optional(original.getPresetBrowserKey()) : std::nullopt,
                              original.hasPopOutButton() ? std::optional(original.getPopOutButtonKey()) : std::nullopt,
                              original.getName(), original.getTextKey(), original.getOutlineMainKey(),
                              original.getOutlineAccentKey(), original.isItalic(), original.getTextHeightRatio(),
                              original.getTextOffset(), original.getHeight(),
                              fixedWidth, original.getFixedHeight(), original.getButtonStripClearance());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("KnobConfig");
        {
            const auto key = ConfigKeys::AhdsrKnob;
            const auto original = factory.getKnobConfig(key);
            roundTrip([&] { return factory.getKnobConfig(key); },
                      [&](const KnobConfig& config) { factory.setKnobConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return KnobConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                            original.getValueDisplayKey(), original.getOutlineWidth(),
                                            original.getArcThickness(), original.getStartAngleRadians(),
                                            original.getEndAngleRadians(), original.isBipolar(),
                                            original.isModulatable(), original.getDragSensitivity(),
                                            fixedWidth, original.getFixedHeight(),
                                            original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("FaderConfig");
        {
            const auto key = ConfigKeys::ChannelStripFader;
            const auto original = factory.getFaderConfig(key);
            roundTrip([&] { return factory.getFaderConfig(key); },
                      [&](const FaderConfig& config) { factory.setFaderConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return FaderConfig(original.getTrackKey(), original.getFillKey(), original.getThumbKey(),
                                             original.getOutlineKey(), original.getTrackWidth(), original.getThumbHeight(),
                                             fixedWidth, original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("MenuDropdownConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuDropdown;
            const auto original = factory.getMenuDropdownConfig(key);
            roundTrip([&] { return factory.getMenuDropdownConfig(key); },
                      [&](const MenuDropdownConfig& config) { factory.setMenuDropdownConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return MenuDropdownConfig(original.getItemKey(), original.getBackgroundKey(),
                                                    original.getOutlineKey(), original.getTextKey(),
                                                    original.getFont(), original.getTextHeight(),
                                                    original.getOutlineWidth(), original.getOutlineRounding(),
                                                    original.getListBackgroundKey(), original.getListOutlineKey(),
                                                    original.getMaxColumns(),
                                                    original.getMinColumnWidth(), original.getMaxColumnWidth(),
                                                    fixedWidth, original.getFixedHeight(),
                                                    original.getMarginKey(), original.getPaddingKey(),
                                                    original.getJustification(), original.isOpeningUpward());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("ConsoleConfig");
        {
            // Flips the OS window's opening width: the console carries no fixed size of its own.
            const auto key = ConfigKeys::ConsoleComponent;
            const auto original = factory.getConsoleConfig(key);
            roundTrip([&] { return factory.getConsoleConfig(key); },
                      [&](const ConsoleConfig& config) { factory.setConsoleConfig(key, config); },
                      [&](const int osWindowWidth)
                      {
                          return ConsoleConfig(original.getBackgroundKey(), original.getHeaderBackgroundKey(),
                                               original.getTerminalKey(), original.getMenuButtonKey(),
                                               original.getMenuDropdownKey(), original.getCompletionDropdownKey(),
                                               original.getCompletionRows(), original.getEntryKey(),
                                               original.getSendButtonKey(), original.getHeaderHeight(),
                                               original.getRowHeight(), osWindowWidth, original.getOsWindowHeight(),
                                               original.getPaddingKey());
                      },
                      original.getOsWindowWidth(), original.getOsWindowWidth() + 1);
        }

        beginTest("KeyboardStripConfig");
        {
            // Flips the white key width: the strip carries no fixed size of its own.
            const auto key = ConfigKeys::KeyboardStrip;
            const auto original = factory.getKeyboardStripConfig(key);
            roundTrip([&] { return factory.getKeyboardStripConfig(key); },
                      [&](const KeyboardStripConfig& config) { factory.setKeyboardStripConfig(key, config); },
                      [&](const int whiteKeyWidth)
                      {
                          return KeyboardStripConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                     original.getWhiteKeyKey(), original.getBlackKeyKey(),
                                                     original.getScaleMarkerKey(),
                                                     original.getKeyOutlineKey(), original.getScaleMenuKey(), whiteKeyWidth,
                                                     original.getBlackKeyWidth(), original.getBlackKeyHeightRatio(), original.getScaleMarkerHeight(),
                                                     original.getLowestNote(), original.getWheelSectionWidth(),
                                                     original.getVoiceSectionWidth(), original.getScaleSectionWidth(),
                                                     original.getWheelKey(), original.getRangeLabelKey(),
                                                     original.getWheelWidth(), original.getWheelGap(),
                                                     original.getRangeLabelWidth(), original.getRangeLabelHeight(),
                                                     original.getVoiceSectionKey(), original.getScaleCaptionKey(),
                                                     original.getSectionGap(),
                                                     original.getPaddingKey());
                      },
                      original.getWhiteKeyWidth(), original.getWhiteKeyWidth() + 1);
        }

        beginTest("WheelConfig");
        {
            // Flips the thumb's height: the wheel carries no fixed size of its own.
            const auto key = ConfigKeys::KeyboardWheel;
            const auto original = factory.getWheelConfig(key);
            roundTrip([&] { return factory.getWheelConfig(key); },
                      [&](const WheelConfig& config) { factory.setWheelConfig(key, config); },
                      [&](const int thumbHeight)
                      {
                          return WheelConfig(original.getTrackKey(), original.getThumbKey(), original.getOutlineKey(),
                                             thumbHeight, original.getOutlineWidth(), original.getCornerRadius());
                      },
                      original.getThumbHeight(), original.getThumbHeight() + 1);
        }

        beginTest("ModWheelConfig");
        {
            // Flips the marker's diameter rather than the fixed width, which this entry already sets.
            const auto key = ConfigKeys::ModWheel;
            const auto original = factory.getModWheelConfig(key);
            roundTrip([&] { return factory.getModWheelConfig(key); },
                      [&](const ModWheelConfig& config) { factory.setModWheelConfig(key, config); },
                      [&](const float markerDiameter)
                      {
                          return ModWheelConfig(original.getPanelKey(), original.getEditorKey(), original.getMarkerKey(),
                                                markerDiameter, original.getFixedWidth(), original.getFixedHeight());
                      },
                      original.getMarkerDiameter(), original.getMarkerDiameter() + 1.0f);
        }

        beginTest("VoiceSectionConfig");
        {
            // Flips the gap between the rows: the section carries no fixed size of its own.
            const auto key = ConfigKeys::VoiceSection;
            const auto original = factory.getVoiceSectionConfig(key);
            roundTrip([&] { return factory.getVoiceSectionConfig(key); },
                      [&](const VoiceSectionConfig& config) { factory.setVoiceSectionConfig(key, config); },
                      [&](const int rowGap)
                      {
                          return VoiceSectionConfig(original.getCaptionKey(), original.getValueKey(),
                                                    original.getToggleKey(), original.getModeKey(),
                                                    original.getKeyboardKey(),
                                                    original.getKeyboardBoxBackgroundKey(),
                                                    original.getKeyboardBoxOutlineKey(),
                                                    original.getCaptionWidth(), original.getValueWidth(),
                                                    original.getToggleWidth(),
                                                    original.getRowHeight(), rowGap,
                                                    original.getKeyboardBoxInset(),
                                                    original.getCaptionIndent(),
                                                    original.getKeyboardBoxOutlineWidth(),
                                                    original.getKeyboardBoxRounding());
                      },
                      original.getRowGap(), original.getRowGap() + 1);
        }

        beginTest("CurveEditorConfig");
        {
            const auto key = ConfigKeys::LfoCurveEditor;
            const auto original = factory.getCurveEditorConfig(key);
            roundTrip([&] { return factory.getCurveEditorConfig(key); },
                      [&](const CurveEditorConfig& config) { factory.setCurveEditorConfig(key, config); },
                      [&](const int labelHeight)
                      {
                          // Flips the label band's height: this config carries no fixed size, and the
                          // band is the one field whose meaning is unambiguous to perturb.
                          return CurveEditorConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                   original.getGridKey(), original.getCurveKey(),
                                                   original.getHandleKey(), original.getBendHandleKey(),
                                                   original.getOutlineWidth(), original.getGridWidth(),
                                                   original.getCurveThickness(), original.getCurveFillOpacity(),
                                                   original.getHandleRadius(), original.getBendHandleRadius(),
                                                   original.getGrabRadius(), original.getCurveResolution(),
                                                   original.getSnapGridKey(), original.getSnapGridWidth(),
                                                   original.getSnapGridOpacity(), original.getGridStripHeight(),
                                                   original.getDivisionFieldKey(), original.getSnapToggleKey(),
                                                   original.getMarginKey(), original.getPaddingKey(),
                                                   original.getLabelKey(), labelHeight);
                      },
                      original.getLabelHeight(), original.getLabelHeight() + 1);
        }

        beginTest("LfoConfig");
        {
            const auto key = ConfigKeys::Lfo;
            const auto original = factory.getLfoConfig(key);
            roundTrip([&] { return factory.getLfoConfig(key); },
                      [&](const LfoConfig& config) { factory.setLfoConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return LfoConfig(original.getPanelKey(), original.getEditorKey(),
                                           original.getMenuKey(), original.getRateFieldKey(),
                                           original.getControlRowHeight(), original.getControlRowGap(),
                                           fixedWidth, original.getFixedHeight(),
                                           original.getPaddingKey(),
                                           original.getLabelKey(), original.getLabelHeight());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("MenuItemConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuItem;
            const auto original = factory.getMenuItemConfig(key);
            roundTrip([&] { return factory.getMenuItemConfig(key); },
                      [&](const MenuItemConfig& config) { factory.setMenuItemConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return MenuItemConfig(original.getBackgroundKey(), original.getDeepestBackgroundKey(),
                                                original.getOutlineKey(), original.getTextKey(),
                                                original.getFont(), original.getTextHeight(),
                                                original.getOutlineWidth(), original.getRowHeight(),
                                                fixedWidth, original.getFixedHeight(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("PanelConfig");
        {
            const auto key = ConfigKeys::MainPanel;
            const auto original = factory.getPanelConfig(key);
            roundTrip([&] { return factory.getPanelConfig(key); },
                      [&](const PanelConfig& config) { factory.setPanelConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return PanelConfig(original.hasHeader() ? std::optional(original.getHeaderKey()) : std::nullopt,
                                             original.getBackgroundKey(), original.getOutlineMainKey(),
                                             original.getOutlineAccentKey(), original.getSelectedKey(),
                                             original.getBackgroundHoverKey(), original.getOutlineWidth(),
                                             fixedWidth, original.getFixedHeight(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("TextEntryConfig");
        {
            const auto key = ConfigKeys::TextEntry;
            const auto original = factory.getTextEntryConfig(key);
            roundTrip([&] { return factory.getTextEntryConfig(key); },
                      [&](const TextEntryConfig& config) { factory.setTextEntryConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return TextEntryConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                 original.getTextKey(), original.getCaretKey(),
                                                 original.getSelectionKey(), original.getFont(),
                                                 original.getTextHeight(), original.getOutlineWidth(),
                                                 fixedWidth, original.getFixedHeight(),
                                                 original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("TextLabelDraggableConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelDraggable;
            const auto original = factory.getTextLabelDraggableConfig(key);
            roundTrip([&] { return factory.getTextLabelDraggableConfig(key); },
                      [&](const TextLabelDraggableConfig& config) { factory.setTextLabelDraggableConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return TextLabelDraggableConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                          original.getValueDisplayKey(), original.getFont(),
                                                          original.getTextHeight(), original.getOutlineWidth(),
                                                          original.getSensitivity(),
                                                          fixedWidth, original.getFixedHeight(),
                                                          original.getMarginKey(),
                                                          original.getDragSkewExponent());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("TextLabelStaticConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelStatic;
            const auto original = factory.getTextLabelStaticConfig(key);
            roundTrip([&] { return factory.getTextLabelStaticConfig(key); },
                      [&](const TextLabelStaticConfig& config) { factory.setTextLabelStaticConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return TextLabelStaticConfig(original.getTextKey(), original.getFont(),
                                                       original.getTextHeight(), original.isItalic(),
                                                       original.getJustification(),
                                                       fixedWidth, original.getFixedHeight(),
                                                       original.getMarginKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("TextTerminalConfig");
        {
            const auto key = ConfigKeys::ConsoleTextTerminal;
            const auto original = factory.getTextTerminalConfig(key);
            roundTrip([&] { return factory.getTextTerminalConfig(key); },
                      [&](const TextTerminalConfig& config) { factory.setTextTerminalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return TextTerminalConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                    original.getTextKey(), original.getHighlightKey(),
                                                    original.getSelectionKey(), original.getScrollBarKey(),
                                                    original.getFont(), original.getTextHeight(),
                                                    original.getLineSpacing(), original.getOutlineWidth(),
                                                    fixedWidth, original.getFixedHeight(),
                                                    original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("ViewportHorizontalConfig");
        {
            const auto key = ConfigKeys::HarmonicViewportHorizontal;
            const auto original = factory.getViewportHorizontalConfig(key);
            roundTrip([&] { return factory.getViewportHorizontalConfig(key); },
                      [&](const ViewportHorizontalConfig& config) { factory.setViewportHorizontalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ViewportHorizontalConfig(original.getScrollAmount(),
                                                          fixedWidth, original.getFixedHeight(),
                                                          original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("ViewportVerticalConfig");
        {
            const auto key = ConfigKeys::TabAreaViewportVertical;
            const auto original = factory.getViewportVerticalConfig(key);
            roundTrip([&] { return factory.getViewportVerticalConfig(key); },
                      [&](const ViewportVerticalConfig& config) { factory.setViewportVerticalConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ViewportVerticalConfig(original.getScrollAmount(),
                                                        fixedWidth, original.getFixedHeight(),
                                                        original.getMarginKey(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("HarmonicEditorConfig");
        {
            const auto key = ConfigKeys::HarmonicEditor;
            const auto original = factory.getHarmonicEditorConfig(key);
            roundTrip([&] { return factory.getHarmonicEditorConfig(key); },
                      [&](const HarmonicEditorConfig& config) { factory.setHarmonicEditorConfig(key, config); },
                      [&](const int zoomMax)
                      {
                          return HarmonicEditorConfig(original.getZoomMin(), zoomMax, original.getZoomDefault(),
                                                      original.getSlopeStep(), original.getSlopeDefault(),
                                                      original.getSnapAmount(),
                                                      original.getScrimKey(), original.getScrimOpacity());
                      },
                      original.getZoomMax(), original.getZoomMax() + 1);
        }

        beginTest("MusicalScaleConfig");
        {
            // Flips the fixed width, which is the unit's only authored layout number left: its rows
            // are equal thirds of its own content rather than an authored height, and its descriptor
            // column became TuningComponent::labelBandWidth() on 2026-09-11 -- so there is
            // deliberately nothing else here for this case to move.
            const auto key = ConfigKeys::MusicalScaleComponent;
            const auto original = factory.getMusicalScaleConfig(key);
            roundTrip([&] { return factory.getMusicalScaleConfig(key); },
                      [&](const MusicalScaleConfig& config) { factory.setMusicalScaleConfig(key, config); },
                      [&](const std::optional<int>& fixedWidth)
                      {
                          return MusicalScaleConfig(original.getMenuKey(), original.getDescriptorKey(),
                                                    original.getToggleKey(), original.getBackgroundKey(),
                                                    original.getOutlineKey(),
                                                    fixedWidth, original.getFixedHeight(),
                                                    original.getPaddingKey());
                      },
                      original.getFixedWidth(), std::optional<int>(original.getFixedWidth().value_or(0) + 1));
        }

        beginTest("OutputSectionConfig");
        {
            const auto key = ConfigKeys::OutputSectionComponent;
            const auto original = factory.getOutputSectionConfig(key);
            roundTrip([&] { return factory.getOutputSectionConfig(key); },
                      [&](const OutputSectionConfig& config) { factory.setOutputSectionConfig(key, config); },
                      [&](const int knobHeight)
                      {
                          return OutputSectionConfig(original.getPanelKey(), original.getKnobKey(),
                                                     original.getValueKey(), original.getDescriptorKey(),
                                                     original.getToggleKey(), original.getLabelHeight(),
                                                     knobHeight, original.getValueHeight(),
                                                     original.getToggleHeight(), original.getControlWidth(),
                                                     original.getToggleSpacing(), original.getPaddingKey(),
                                                     original.getClipPanelKey(), original.getClipToggleHeight(),
                                                     original.getClipPanelPaddingKey());
                      },
                      original.getKnobHeight(), original.getKnobHeight() + 1);
        }

        beginTest("OvertoneConfig");
        {
            const auto key = ConfigKeys::OvertoneComponent;
            const auto original = factory.getOvertoneConfig(key);
            roundTrip([&] { return factory.getOvertoneConfig(key); },
                      [&](const OvertoneConfig& config) { factory.setOvertoneConfig(key, config); },
                      [&](const int topRowNumerator)
                      {
                          return OvertoneConfig(original.getPanelKey(), topRowNumerator,
                                                original.getTopRowDenominator(),
                                                original.getArrowThickness(),
                                                original.getArrowLength(),
                                                original.getArrowWidth(),
                                                original.getArrowGap(),
                                                original.getArrowKey(),
                                                original.getDividerKey());
                      },
                      original.getTopRowNumerator(), original.getTopRowNumerator() + 1);
        }

        beginTest("ParameterPopupConfig");
        {
            const auto key = ConfigKeys::ParameterPopup;
            const auto original = factory.getParameterPopupConfig(key);
            roundTrip([&] { return factory.getParameterPopupConfig(key); },
                      [&](const ParameterPopupConfig& config) { factory.setParameterPopupConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return ParameterPopupConfig(original.getBackgroundKey(), original.getOutlineKey(),
                                                      original.getNameKey(),
                                                      original.getRangeKey(), original.getValueKey(),
                                                      original.getOutlineWidth(),
                                                      fixedWidth, original.getFixedHeight(),
                                                      original.getPaddingKey(), original.getMarginKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("PresetBrowserConfig");
        {
            const auto key = ConfigKeys::PresetBrowserComponent;
            const auto original = factory.getPresetBrowserConfig(key);
            roundTrip([&] { return factory.getPresetBrowserConfig(key); },
                      [&](const PresetBrowserConfig& config) { factory.setPresetBrowserConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return PresetBrowserConfig(original.getBackgroundKey(), original.getButtonIconKey(),
                                                     original.getMenuDropdownKey(),
                                                     fixedWidth, original.getFixedHeight(), original.getMarginKey(),
                                                     original.getManualButtonKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("TuningConfig");
        {
            const auto key = ConfigKeys::TuningComponent;
            const auto original = factory.getTuningConfig(key);
            roundTrip([&] { return factory.getTuningConfig(key); },
                      [&](const TuningConfig& config) { factory.setTuningConfig(key, config); },
                      [&](const std::optional<int> fixedWidth)
                      {
                          return TuningConfig(original.getFieldKey(), original.getOctaveFieldKey(),
                                              original.getDescriptorKey(),
                                              original.getBackgroundKey(), original.getOutlineKey(),
                                              fixedWidth, original.getFixedHeight(), original.getPaddingKey());
                      },
                      original.getFixedWidth(), flipWidth(original.getFixedWidth()));
        }

        beginTest("WaveformComputedViewConfig");
        {
            // Flips the trace thickness: this config carries no fixed size, since the view is laid
            // out into whatever content box its host hands it.
            const auto key = ConfigKeys::WaveformComputedViewComponent;
            const auto original = factory.getWaveformComputedViewConfig(key);
            roundTrip([&] { return factory.getWaveformComputedViewConfig(key); },
                      [&](const WaveformComputedViewConfig& config) { factory.setWaveformComputedViewConfig(key, config); },
                      [&](const float traceThickness)
                      {
                          return WaveformComputedViewConfig(original.getTraceKey(), traceThickness,
                                                            original.getBandOpacity(),
                                                            original.getPhaseLineKey(),
                                                            original.getPhaseLineThickness());
                      },
                      original.getTraceThickness(), original.getTraceThickness() + 1.0f);
        }

        beginTest("SpectrumMeasuredViewConfig");
        {
            // Flips the refresh rate, the same field its sibling flips and for the same reason: it
            // is the one value whose meaning is unambiguous to perturb, where flipping a smoothing
            // constant or an axis bound would read as a claim about what it should be.
            const auto key = ConfigKeys::SpectrumMeasuredViewComponent;
            const auto original = factory.getSpectrumMeasuredViewConfig(key);
            roundTrip([&] { return factory.getSpectrumMeasuredViewConfig(key); },
                      [&](const SpectrumMeasuredViewConfig& config) { factory.setSpectrumMeasuredViewConfig(key, config); },
                      [&](const int refreshHz)
                      {
                          return SpectrumMeasuredViewConfig(original.getTraceKey(), original.getTraceThickness(),
                                                            original.getGridKey(), original.getGridThickness(),
                                                            original.getAxisTextKey(), original.getAxisFont(),
                                                            original.getAxisTextHeight(), refreshHz,
                                                            original.getAttackMilliseconds(),
                                                            original.getDecayMilliseconds(),
                                                            original.getFloorDb(),
                                                            original.getMinFrequencyHz(),
                                                            original.getMaxFrequencyHz(),
                                                            original.getDecibelGridInterval());
                      },
                      original.getRefreshHz(), original.getRefreshHz() + 1);
        }

        beginTest("WaveformMeasuredViewConfig");
        {
            // Flips the refresh rate: this config carries no fixed size either, and the rate is the
            // one field whose meaning is unambiguous to perturb -- flipping the window length or the
            // hysteresis would read as a claim about what those values should be.
            const auto key = ConfigKeys::WaveformMeasuredViewComponent;
            const auto original = factory.getWaveformMeasuredViewConfig(key);
            roundTrip([&] { return factory.getWaveformMeasuredViewConfig(key); },
                      [&](const WaveformMeasuredViewConfig& config) { factory.setWaveformMeasuredViewConfig(key, config); },
                      [&](const int refreshHz)
                      {
                          return WaveformMeasuredViewConfig(original.getTraceKey(), original.getTraceThickness(),
                                                            refreshHz, original.getHysteresisFraction(),
                                                            original.getDefaultWindowMilliseconds());
                      },
                      original.getRefreshHz(), original.getRefreshHz() + 1);
        }

        beginTest("WaveformDisplayConfig");
        {
            // Flips the options button's size: this config carries no fixed size, since the block's
            // shape is decided entirely by the PanelConfig its panel key resolves -- and it no
            // longer carries a trace thickness either, that having moved to the view it hosts.
            const auto key = ConfigKeys::WaveformDisplayComponent;
            const auto original = factory.getWaveformDisplayConfig(key);
            roundTrip([&] { return factory.getWaveformDisplayConfig(key); },
                      [&](const WaveformDisplayConfig& config) { factory.setWaveformDisplayConfig(key, config); },
                      [&](const int viewButtonSize)
                      {
                          return WaveformDisplayConfig(original.getPanelKey(), original.getComputedViewKey(),
                                                       original.getViewButtonKey(), original.getMenuKey(),
                                                       viewButtonSize, original.getMeasuredViewKey(),
                                                       original.getLabelKey(), original.getLabelFont(),
                                                       original.getLabelHeight(),
                                                       original.getTimeOptionsMilliseconds(),
                                                       original.getSpectrumViewKey(),
                                                       original.getCaptionKey(),
                                                       original.getScaleCaptionWidth(), original.getScaleMenuWidth(),
                                                       original.getTimeCaptionWidth(), original.getTimeMenuWidth(),
                                                       original.getControlGap(), original.getLabelInset());
                      },
                      original.getViewButtonSize(), original.getViewButtonSize() + 1);
        }

        beginTest("StateColorConfig");
        {
            // The one family whose rebuild cannot be structural: the states map is private with no
            // getter, so a rebuild can only restate hover and select through the getters. That is
            // exactly why this config's operator== compares resolved colours rather than fields --
            // an absent state and one set explicitly to base are the same role.
            const auto key = ConfigKeys::MainPanel_Background;
            const auto original = factory.getStateColorConfig(key);
            const auto flippedBase = (original.getBase() == ColorManager::White) ? ColorManager::Black
                                                                                : ColorManager::White;
            roundTrip([&] { return factory.getStateColorConfig(key); },
                      [&](const StateColorConfig& config) { factory.setStateColorConfig(key, config); },
                      [&](const ColorManager::Type base)
                      {
                          return StateColorConfig(base, { { StateColorConfig::State::Hover, original.getHover() },
                                                          { StateColorConfig::State::Select, original.getSelect() } });
                      },
                      original.getBase(), flippedBase);
        }
    }

private:
    // Not used by any real config entry, so the flip is a visible change whichever value the entry
    // under test starts with.
    static constexpr int sentinelFixedWidth = 999;

    /** Toggles a fixed width between absent and the sentinel, so the flip is never a no-op. */
    static std::optional<int> flipWidth(const std::optional<int> fixedWidth)
    {
        return fixedWidth.has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
    }

    /**
        Runs one config family's whole-object round-trip.

        @param get      The factory's typed getter for the key under test.
        @param set      Its matching setter.
        @param rebuild  Reconstructs the config from every one of the original's getters,
                        substituting its argument for the single field this family flips.
        @param unflipped The original's value for that field.
        @param flipped   A different value for it.

        Three assertions, each catching a failure the others cannot see. The rebuild reproduces the
        original, so a field the rebuild does not name is caught -- this is the assertion the old
        per-field tests were missing, and the reason a margin key added after them went unchecked.
        The factory returns exactly what it was given, over every field rather than the flipped one.
        And the original is actually back afterwards, since this singleton outlives the test.
    */
    template <typename Get, typename Set, typename Rebuild, typename Field>
    void roundTrip(Get get, Set set, Rebuild rebuild, const Field& unflipped, const Field& flipped)
    {
        const auto original = get();
        expect(rebuild(unflipped) == original, "rebuilding from the getters did not reproduce the config");

        const auto modified = rebuild(flipped);
        set(modified);
        expect(get() == modified, "the factory did not return the config it was given");

        set(original);
        expect(get() == original, "the original config was not restored");
    }
};

static ConfigFactoryTests configFactoryTests;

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
    One round-trip test per ConfigFactory get/set pair: fetch the existing config, construct a
    copy with one field flipped, set() it, get() it back and check the flip stuck, then set()
    the original back — ConfigFactory is a process-wide singleton, so leaving a flipped value
    behind would leak into whatever runs next (other tests, or real usage in this process).

    Since the per-axis fixed-size rework (2026-07-10), the flipped field for most configs is
    fixedWidth: toggled between std::nullopt and a sentinel value not used by any real config
    entry, so the round trip is meaningful regardless of whether the entry under test starts out
    flexible or already fixed on that axis. StateColorConfig, HarmonicEditorConfig and
    OvertoneConfig carry no fixed size at all, so each flips a field it does have instead.
*/
class ConfigFactoryTests : public juce::UnitTest
{
public:
    ConfigFactoryTests() : juce::UnitTest("ConfigFactory", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();
        constexpr int sentinelFixedWidth = 999;

        beginTest("BoxSliderHorizontalConfig");
        {
            const auto key = ConfigKeys::ControlBoxSliderHorizontal;
            const auto original = factory.getBoxSliderHorizontalConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const BoxSliderHorizontalConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                       original.getValueDisplayKey(), original.getOutlineWidth(),
                                                       original.isModulatable(),
                                                       original.isReverseValue(), original.getDragSensitivity(),
                                                       flippedWidth, original.getFixedHeight());
            factory.setBoxSliderHorizontalConfig(key, modified);
            expect(factory.getBoxSliderHorizontalConfig(key).getFixedWidth() == flippedWidth);
            factory.setBoxSliderHorizontalConfig(key, original);
        }

        beginTest("BoxSliderVerticalConfig");
        {
            const auto key = ConfigKeys::HarmonicBoxSliderVertical;
            const auto original = factory.getBoxSliderVerticalConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const BoxSliderVerticalConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                     original.getValueDisplayKey(), original.getOutlineWidth(),
                                                     original.isModulatable(),
                                                     original.isReverseValue(), original.getDragSensitivity(),
                                                     flippedWidth, original.getFixedHeight());
            factory.setBoxSliderVerticalConfig(key, modified);
            expect(factory.getBoxSliderVerticalConfig(key).getFixedWidth() == flippedWidth);
            factory.setBoxSliderVerticalConfig(key, original);
        }

        beginTest("ButtonIconConfig");
        {
            const auto key = ConfigKeys::PresetBrowserButtonIcon;
            const auto original = factory.getButtonIconConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const ButtonIconConfig modified(original.getBackgroundKey(), original.getOutlineKey(), original.getIconKey(),
                                              original.getFont(), original.getTextHeight(),
                                              original.getOutlineWidth(), original.getOutlineRounding(),
                                              flippedWidth, original.getFixedHeight());
            factory.setButtonIconConfig(key, modified);
            expect(factory.getButtonIconConfig(key).getFixedWidth() == flippedWidth);
            factory.setButtonIconConfig(key, original);
        }

        beginTest("ButtonTextConfig");
        {
            const auto key = ConfigKeys::CloseButton;
            const auto original = factory.getButtonTextConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const ButtonTextConfig modified(original.getBackgroundKey(), original.getOutlineKey(), original.getTextKey(),
                                              original.getFont(), original.getTextHeight(),
                                              original.getOutlineWidth(), original.getOutlineRounding(),
                                              flippedWidth, original.getFixedHeight());
            factory.setButtonTextConfig(key, modified);
            expect(factory.getButtonTextConfig(key).getFixedWidth() == flippedWidth);
            factory.setButtonTextConfig(key, original);
        }

        beginTest("EdgeConfig");
        {
            // EdgeConfig has no fixed size to flip, so this flips the left edge instead -- the same
            // "field it does have" substitution StateColorConfig/HarmonicEditorConfig/OvertoneConfig
            // already make below.
            const auto key = ConfigKeys::PresetBrowserButtonIcon_Margin;
            const auto original = factory.getEdgeConfig(key);
            constexpr int flippedLeft = 41;
            const EdgeConfig modified(original.getTop(), original.getRight(), original.getBottom(), flippedLeft);
            factory.setEdgeConfig(key, modified);
            expectEquals(factory.getEdgeConfig(key).getLeft(), flippedLeft);
            factory.setEdgeConfig(key, original);
        }

        beginTest("HeaderConfig");
        {
            const auto key = ConfigKeys::OscillatorHeader;
            const auto original = factory.getHeaderConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const HeaderConfig modified(
                original.hasCloseButton() ? std::optional(original.getCloseButtonKey()) : std::nullopt,
                original.hasMinimizeButton() ? std::optional(original.getMinimizeButtonKey()) : std::nullopt,
                original.hasPresetBrowser() ? std::optional(original.getPresetBrowserKey()) : std::nullopt,
                original.getName(), original.getTextKey(), original.getOutlineMainKey(), original.getOutlineAccentKey(),
                original.isItalic(), original.getTextHeightRatio(), original.getTextOffset(), original.getHeight(),
                flippedWidth, original.getFixedHeight());
            factory.setHeaderConfig(key, modified);
            expect(factory.getHeaderConfig(key).getFixedWidth() == flippedWidth);
            factory.setHeaderConfig(key, original);
        }

        beginTest("MenuDropdownConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuDropdown;
            const auto original = factory.getMenuDropdownConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const MenuDropdownConfig modified(original.getItemKey(), original.getBackgroundKey(), original.getOutlineKey(),
                                                original.getTextKey(), original.getFont(), original.getTextHeight(),
                                                original.getOutlineWidth(), original.getOutlineRounding(),
                                                original.getListBackgroundKey(), original.getListOutlineKey(),
                                                original.getMaxColumns(),
                                                flippedWidth, original.getFixedHeight(),
                                                original.getMarginKey(), original.getPaddingKey());
            factory.setMenuDropdownConfig(key, modified);
            expect(factory.getMenuDropdownConfig(key).getFixedWidth() == flippedWidth);
            factory.setMenuDropdownConfig(key, original);
        }

        beginTest("MenuItemConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuItem;
            const auto original = factory.getMenuItemConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const MenuItemConfig modified(original.getBackgroundKey(), original.getDeepestBackgroundKey(),
                                            original.getOutlineKey(), original.getTextKey(),
                                            original.getFont(), original.getTextHeight(),
                                            original.getOutlineWidth(), original.getRowHeight(),
                                            flippedWidth, original.getFixedHeight(), original.getPaddingKey());
            factory.setMenuItemConfig(key, modified);
            expect(factory.getMenuItemConfig(key).getFixedWidth() == flippedWidth);
            factory.setMenuItemConfig(key, original);
        }

        beginTest("PanelConfig");
        {
            const auto key = ConfigKeys::MainPanel;
            const auto original = factory.getPanelConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const PanelConfig modified(original.hasHeader() ? std::optional(original.getHeaderKey()) : std::nullopt,
                                         original.getBackgroundKey(), original.getOutlineMainKey(),
                                         original.getOutlineAccentKey(), original.getSelectedKey(),
                                         original.getBackgroundHoverKey(), original.getOutlineWidth(),
                                         flippedWidth, original.getFixedHeight());
            factory.setPanelConfig(key, modified);
            expect(factory.getPanelConfig(key).getFixedWidth() == flippedWidth);
            factory.setPanelConfig(key, original);
        }

        beginTest("TextLabelDraggableConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelDraggable;
            const auto original = factory.getTextLabelDraggableConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const TextLabelDraggableConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                      original.getValueDisplayKey(), original.getFont(),
                                                      original.getTextHeight(), original.getOutlineWidth(),
                                                      original.getDecimalPlaces(), original.getSensitivity(),
                                                      flippedWidth, original.getFixedHeight());
            factory.setTextLabelDraggableConfig(key, modified);
            expect(factory.getTextLabelDraggableConfig(key).getFixedWidth() == flippedWidth);
            factory.setTextLabelDraggableConfig(key, original);
        }

        beginTest("TextLabelStaticConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelStatic;
            const auto original = factory.getTextLabelStaticConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const TextLabelStaticConfig modified(original.getTextKey(), original.getFont(), original.getTextHeight(),
                                                   original.isItalic(), original.getJustification(),
                                                   flippedWidth, original.getFixedHeight());
            factory.setTextLabelStaticConfig(key, modified);
            expect(factory.getTextLabelStaticConfig(key).getFixedWidth() == flippedWidth);
            factory.setTextLabelStaticConfig(key, original);
        }

        beginTest("ViewportHorizontalConfig");
        {
            const auto key = ConfigKeys::HarmonicViewportHorizontal;
            const auto original = factory.getViewportHorizontalConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const ViewportHorizontalConfig modified(original.getScrollAmount(), flippedWidth, original.getFixedHeight());
            factory.setViewportHorizontalConfig(key, modified);
            expect(factory.getViewportHorizontalConfig(key).getFixedWidth() == flippedWidth);
            factory.setViewportHorizontalConfig(key, original);
        }

        beginTest("HarmonicEditorConfig");
        {
            const auto key = ConfigKeys::HarmonicEditor;
            const auto original = factory.getHarmonicEditorConfig(key);
            const int flippedZoomMax = original.getZoomMax() + 1;
            const HarmonicEditorConfig modified(original.getZoomMin(), flippedZoomMax, original.getZoomDefault(),
                                                  original.getSlopeStep(), original.getSlopeDefault(), original.getSnapAmount());
            factory.setHarmonicEditorConfig(key, modified);
            expect(factory.getHarmonicEditorConfig(key).getZoomMax() == flippedZoomMax);
            factory.setHarmonicEditorConfig(key, original);
        }

        beginTest("OvertoneConfig");
        {
            const auto key = ConfigKeys::OvertoneComponent;
            const auto original = factory.getOvertoneConfig(key);
            const int flippedNumerator = original.getTopRowNumerator() + 1;
            const OvertoneConfig modified(original.getPanelKey(), flippedNumerator, original.getTopRowDenominator());
            factory.setOvertoneConfig(key, modified);
            expect(factory.getOvertoneConfig(key).getTopRowNumerator() == flippedNumerator);
            factory.setOvertoneConfig(key, original);
        }

        beginTest("PresetBrowserConfig");
        {
            const auto key = ConfigKeys::PresetBrowserComponent;
            const auto original = factory.getPresetBrowserConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const PresetBrowserConfig modified(original.getBackgroundKey(),
                                                 original.getButtonIconKey(), original.getMenuDropdownKey(),
                                                 flippedWidth, original.getFixedHeight(), original.getMarginKey());
            factory.setPresetBrowserConfig(key, modified);
            expect(factory.getPresetBrowserConfig(key).getFixedWidth() == flippedWidth);
            factory.setPresetBrowserConfig(key, original);
        }

        beginTest("TuningConfig");
        {
            const auto key = ConfigKeys::TuningComponent;
            const auto original = factory.getTuningConfig(key);
            const std::optional<int> flippedWidth = original.getFixedWidth().has_value() ? std::nullopt : std::optional(sentinelFixedWidth);
            const TuningConfig modified(original.getWholeFieldKey(), original.getWholeFieldOctaveKey(),
                                          original.getDecimalFieldKey(), original.getDescriptorKey(),
                                          original.getBackgroundKey(), original.getOutlineKey(),
                                          flippedWidth, original.getFixedHeight());
            factory.setTuningConfig(key, modified);
            expect(factory.getTuningConfig(key).getFixedWidth() == flippedWidth);
            factory.setTuningConfig(key, original);
        }

        beginTest("StateColorConfig");
        {
            const auto key = ConfigKeys::MainPanel_Background;
            const auto original = factory.getStateColorConfig(key);
            const auto newBase = (original.getBase() == ColorManager::White) ? ColorManager::Black : ColorManager::White;
            const StateColorConfig modified(newBase);
            factory.setStateColorConfig(key, modified);
            expect(factory.getStateColorConfig(key).getBase() == newBase);

            // Restore — rebuilding hover/select explicitly is functionally equivalent to the
            // original for any caller, since every getter always resolves to a real value either way.
            const StateColorConfig restored(original.getBase(),
                                             { { StateColorConfig::State::Hover, original.getHover() },
                                               { StateColorConfig::State::Select, original.getSelect() } });
            factory.setStateColorConfig(key, restored);
        }
    }
};

static ConfigFactoryTests configFactoryTests;

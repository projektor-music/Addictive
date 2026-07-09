#include <JuceHeader.h>

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/*
    One round-trip test per ConfigFactory get/set pair: fetch the existing config, construct a
    copy with one field flipped, set() it, get() it back and check the flip stuck, then set()
    the original back — ConfigFactory is a process-wide singleton, so leaving a flipped value
    behind would leak into whatever runs next (other tests, or real usage in this process).
*/
class ConfigFactoryTests : public juce::UnitTest
{
public:
    ConfigFactoryTests() : juce::UnitTest("ConfigFactory", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        beginTest("BoxSliderHorizontalConfig");
        {
            const auto key = ConfigKeys::ControlBoxSliderHorizontal;
            const auto original = factory.getBoxSliderHorizontalConfig(key);
            const BoxSliderHorizontalConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                       original.getValueDisplayKey(), original.isModulatable(),
                                                       original.isReverseValue(), original.getDragSensitivity(),
                                                       !original.isResizable());
            factory.setBoxSliderHorizontalConfig(key, modified);
            expect(factory.getBoxSliderHorizontalConfig(key).isResizable() == !original.isResizable());
            factory.setBoxSliderHorizontalConfig(key, original);
        }

        beginTest("BoxSliderVerticalConfig");
        {
            const auto key = ConfigKeys::HarmonicBoxSliderVertical;
            const auto original = factory.getBoxSliderVerticalConfig(key);
            const BoxSliderVerticalConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                     original.getValueDisplayKey(), original.isModulatable(),
                                                     original.isReverseValue(), original.getDragSensitivity(),
                                                     !original.isResizable());
            factory.setBoxSliderVerticalConfig(key, modified);
            expect(factory.getBoxSliderVerticalConfig(key).isResizable() == !original.isResizable());
            factory.setBoxSliderVerticalConfig(key, original);
        }

        beginTest("ButtonIconConfig");
        {
            const auto key = ConfigKeys::PresetBrowserButtonIcon;
            const auto original = factory.getButtonIconConfig(key);
            const ButtonIconConfig modified(original.getBackgroundKey(), original.getOutlineKey(), original.getIconKey(),
                                              original.getFont(), original.getOutlineWidth(), original.getOutlineRounding(),
                                              !original.isResizable());
            factory.setButtonIconConfig(key, modified);
            expect(factory.getButtonIconConfig(key).isResizable() == !original.isResizable());
            factory.setButtonIconConfig(key, original);
        }

        beginTest("ButtonTextConfig");
        {
            const auto key = ConfigKeys::CloseButton;
            const auto original = factory.getButtonTextConfig(key);
            const ButtonTextConfig modified(original.getBackgroundKey(), original.getOutlineKey(), original.getTextKey(),
                                              original.getFont(), original.getOutlineWidth(), original.getOutlineRounding(),
                                              !original.isResizable());
            factory.setButtonTextConfig(key, modified);
            expect(factory.getButtonTextConfig(key).isResizable() == !original.isResizable());
            factory.setButtonTextConfig(key, original);
        }

        beginTest("HeaderConfig");
        {
            const auto key = ConfigKeys::OscillatorHeader;
            const auto original = factory.getHeaderConfig(key);
            const HeaderConfig modified(
                original.hasCloseButton() ? std::optional(original.getCloseButtonKey()) : std::nullopt,
                original.hasMinimizeButton() ? std::optional(original.getMinimizeButtonKey()) : std::nullopt,
                original.hasPresetBrowser() ? std::optional(original.getPresetBrowserKey()) : std::nullopt,
                original.getName(), original.getTextKey(), original.getOutlineMainKey(), original.getOutlineAccentKey(),
                original.isItalic(), original.getTextHeight(), original.getTextOffset(), original.getHeight(),
                !original.isResizable());
            factory.setHeaderConfig(key, modified);
            expect(factory.getHeaderConfig(key).isResizable() == !original.isResizable());
            factory.setHeaderConfig(key, original);
        }

        beginTest("MenuDropdownConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuDropdown;
            const auto original = factory.getMenuDropdownConfig(key);
            const MenuDropdownConfig modified(original.getItemKey(), original.getBackgroundKey(), original.getOutlineKey(),
                                                original.getTextKey(), original.getFont(), original.getOutlineWidth(),
                                                original.getOutlineRounding(), original.getTextOffset(),
                                                original.getListBackgroundKey(), original.getListOutlineKey(),
                                                !original.isResizable());
            factory.setMenuDropdownConfig(key, modified);
            expect(factory.getMenuDropdownConfig(key).isResizable() == !original.isResizable());
            factory.setMenuDropdownConfig(key, original);
        }

        beginTest("MenuItemConfig");
        {
            const auto key = ConfigKeys::PresetBrowserMenuItem;
            const auto original = factory.getMenuItemConfig(key);
            const MenuItemConfig modified(original.getBackgroundKey(), original.getOutlineKey(), original.getTextKey(),
                                            original.getFont(), original.getTextHeight(), original.getTextOffset(),
                                            original.getOutlineWidth(), original.getRowHeight(), !original.isResizable());
            factory.setMenuItemConfig(key, modified);
            expect(factory.getMenuItemConfig(key).isResizable() == !original.isResizable());
            factory.setMenuItemConfig(key, original);
        }

        beginTest("PanelConfig");
        {
            const auto key = ConfigKeys::MainPanel;
            const auto original = factory.getPanelConfig(key);
            const PanelConfig modified(original.hasHeader() ? std::optional(original.getHeaderKey()) : std::nullopt,
                                         original.getBackgroundKey(), original.getOutlineMainKey(),
                                         original.getOutlineAccentKey(), original.getSelectedKey(),
                                         original.getBackgroundHoverKey(), !original.isResizable());
            factory.setPanelConfig(key, modified);
            expect(factory.getPanelConfig(key).isResizable() == !original.isResizable());
            factory.setPanelConfig(key, original);
        }

        beginTest("TextLabelDraggableConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelDraggable;
            const auto original = factory.getTextLabelDraggableConfig(key);
            const TextLabelDraggableConfig modified(original.getBackgroundKey(), original.getOutlineKey(),
                                                      original.getValueDisplayKey(), original.getFont(),
                                                      original.getDecimalPlaces(), !original.isResizable(),
                                                      original.getSensitivity());
            factory.setTextLabelDraggableConfig(key, modified);
            expect(factory.getTextLabelDraggableConfig(key).isResizable() == !original.isResizable());
            factory.setTextLabelDraggableConfig(key, original);
        }

        beginTest("TextLabelStaticConfig");
        {
            const auto key = ConfigKeys::TuningTextLabelStatic;
            const auto original = factory.getTextLabelStaticConfig(key);
            const TextLabelStaticConfig modified(original.getTextKey(), original.getFont(), original.getTextHeight(),
                                                   original.isItalic(), original.getJustification(),
                                                   !original.isResizable());
            factory.setTextLabelStaticConfig(key, modified);
            expect(factory.getTextLabelStaticConfig(key).isResizable() == !original.isResizable());
            factory.setTextLabelStaticConfig(key, original);
        }

        beginTest("ViewportHorizontalConfig");
        {
            const auto key = ConfigKeys::HarmonicViewportHorizontal;
            const auto original = factory.getViewportHorizontalConfig(key);
            const ViewportHorizontalConfig modified(!original.isResizable());
            factory.setViewportHorizontalConfig(key, modified);
            expect(factory.getViewportHorizontalConfig(key).isResizable() == !original.isResizable());
            factory.setViewportHorizontalConfig(key, original);
        }

        beginTest("PresetBrowserConfig");
        {
            const auto key = ConfigKeys::PresetBrowserComponent;
            const auto original = factory.getPresetBrowserConfig(key);
            const PresetBrowserConfig modified(original.getButtonIconKey(), original.getMenuDropdownKey(),
                                                 original.getFixedWidth(), original.getFixedHeight(),
                                                 original.getVerticalOffset(), !original.isResizable());
            factory.setPresetBrowserConfig(key, modified);
            expect(factory.getPresetBrowserConfig(key).isResizable() == !original.isResizable());
            factory.setPresetBrowserConfig(key, original);
        }

        beginTest("TuningConfig");
        {
            const auto key = ConfigKeys::TuningComponent;
            const auto original = factory.getTuningConfig(key);
            const TuningConfig modified(original.getWholeFieldKey(), original.getWholeFieldOctaveKey(),
                                          original.getDecimalFieldKey(), original.getDescriptorKey(),
                                          original.getOutlineKey(), original.getFixedWidth(),
                                          original.getFixedHeight(), !original.isResizable());
            factory.setTuningConfig(key, modified);
            expect(factory.getTuningConfig(key).isResizable() == !original.isResizable());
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

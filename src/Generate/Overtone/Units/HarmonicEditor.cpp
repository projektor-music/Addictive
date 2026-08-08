/*
  ==============================================================================

    HarmonicEditor.cpp
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicEditor.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h"

//==============================================================================

HarmonicEditor::HarmonicEditor(const ConfigKeys::HarmonicEditorType key, ParameterRegistry& registry)
    : config(ConfigFactory::getInstance().getHarmonicEditorConfig(key)), registry(registry),
      harmonicSliderWidth(config.getZoomDefault())
{
    harmonic_border_panel  = std::make_unique<PanelComponent>(ConfigKeys::HarmonicBorderPanel);
    harmonic_viewport      = std::make_unique<ViewportHorizontalComponent>(ConfigKeys::HarmonicViewportHorizontal);
    harmonic_content_panel = std::make_unique<PanelComponent>(ConfigKeys::HarmonicContentPanel);

    createControls();
}

HarmonicEditor::~HarmonicEditor()
{
    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        registry.getAudioProcessorValueTreeState()
            .removeParameterListener(ParameterConfigs::harmonicVolumeID(i), this);
        registry.getAudioProcessorValueTreeState()
            .removeParameterListener(ParameterConfigs::harmonicPhaseID(i), this);
    }
}

void HarmonicEditor::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(ColorManager::Background_2));
}

void HarmonicEditor::resized()
{
    auto bounds = getLocalBounds();

    // 1. The border panel frames the whole widget, control bar included, so it takes the full
    //    bounds before anything is sliced off them. The control widgets are siblings added after
    //    it in createControls(), so they paint over its background rather than being hidden by it.
    harmonic_border_panel->setBounds(bounds);

    // 2. Slice control bar and gap off the bottom
    // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
    auto controlBar = bounds.removeFromBottom(layout.controlBarHeight);
    bounds.removeFromBottom(layout.controlGap);

    // 3. The viewport has to be sized before the sliders are, because its visible height is what
    //    the slider heights below are derived from -- and that height is only correct once its
    //    own bounds and scrollbar state are settled.
    repositionViewport(bounds);

    // 4. Lay out sliders inside the content panel using the actual visible height
    const int contentH = harmonic_viewport->getMaximumVisibleHeight();
    const int heightSlider = (contentH - layout.labelHeight - layout.contentPadding) / 2;

    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        const int x = i * harmonicSliderWidth;

        harmonic_volumes[i]->setBounds(x, layout.contentPadding,harmonicSliderWidth, heightSlider);
        harmonic_phases[i]->setBounds(x, layout.contentPadding + heightSlider + layout.labelHeight,harmonicSliderWidth, heightSlider);

        if (harmonicSliderWidth > layout.textWidthThreshold)
        {
            harmonic_labels[i]->setBounds(x - 3, layout.contentPadding + heightSlider - 3,harmonicSliderWidth + 6, layout.labelHeight + 6);
            harmonic_labels[i]->setVisible(true);
        }
        else
        {
            harmonic_labels[i]->setBounds(x, layout.contentPadding + heightSlider, 0, 0);
            harmonic_labels[i]->setVisible(false);
        }
        harmonic_labels[i]->setFont(juce::Font(juce::FontOptions(layout.harmonicTextScale * static_cast<float>(harmonicSliderWidth))));
    }

    const int controlWidth = controlBar.getWidth() / 4;
    const int labelWidth = controlWidth / 4;

    // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
    auto zoomZone = controlBar.removeFromLeft(controlWidth);
    zoomLabel->setBounds(zoomZone.removeFromLeft(labelWidth));
    zoomSlider->setBounds(zoomZone);
    // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
    auto slopeZone = controlBar.removeFromLeft(controlWidth);
    slopeLabel->setBounds(slopeZone.removeFromLeft(labelWidth));
    slopeSlider->setBounds(slopeZone);
}

void HarmonicEditor::parameterChanged(const juce::String& paramID, float newValue)
{
    if (paramID.endsWith("_volume"))
    {
        int i = ParameterConfigs::harmonicIndexFromVolumeID(paramID);
        juce::MessageManager::callAsync([this, i, newValue]
        {
            // Match the onValueChange snap state so a Ctrl fine-drag isn't re-snapped on the
            // round-trip back from the parameter.
            const bool snapToHalf = ! juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
            float sloped = juce::jlimit(0.0f, 1.0f,
                HarmonicEditor::calculateSlopedSliderValue(newValue, i, static_cast<float>(slopeSlider->getValue()),
                                                           config.getSnapAmount(), snapToHalf));
            harmonic_volumes[i]->setValue(sloped, juce::dontSendNotification);
        });
    }
    else if (paramID.endsWith("_phase"))
    {
        int i = ParameterConfigs::harmonicIndexFromPhaseID(paramID);
        juce::MessageManager::callAsync([this, i, newValue]
        {
            harmonic_phases[i]->setValue(newValue, juce::dontSendNotification);
        });
    }
}

void HarmonicEditor::createControls()
{
    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        harmonic_volumes[i] = std::make_unique<BoxSliderVerticalComponent>(ConfigKeys::HarmonicBoxSliderVertical);
        harmonic_volumes[i]->setValue(ParameterConfigs::harmonicVolumeDefault(i));
        harmonic_volumes[i]->setDoubleClickReturnValue(true, ParameterConfigs::harmonicVolumeDefault(i));
        harmonic_volumes[i]->setScrollWheelEnabled(false);
        harmonic_volumes[i]->setVisible(true);
        harmonic_volumes[i]->getProperties().set("HarmonicIndex", i);

        registry.getAudioProcessorValueTreeState()
            .addParameterListener(ParameterConfigs::harmonicVolumeID(i), this);

        harmonic_volumes[i]->onDragStart = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never); };
        harmonic_volumes[i]->onDragEnd   = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);   };

        harmonic_volumes[i]->onValueChange = [this, i]()
            {
                // Holding Ctrl disables the 0.5 (standard-series) snap so the user can edit
                // finely right around it. Polled live so it tracks the key mid-drag.
                const bool snapToHalf = ! juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();

                const auto raw = static_cast<float>(harmonic_volumes[i]->getValue());
                const float deSloped = HarmonicEditor::calculateInverseSlopedSliderValue(raw, i, static_cast<float>(slopeSlider->getValue()),
                                                                                          config.getSnapAmount(), snapToHalf);

                if (auto* param = registry.getAudioProcessorValueTreeState()
                    .getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(deSloped);
                    param->endChangeGesture();
                }
                // 0.5f is the snap target rather than a configured value: at slope 1.0 the display
                // is relative to the standard series, so the midpoint is "no deviation from it".
                const float snap = config.getSnapAmount();
                if (snapToHalf && raw > (0.5f - snap) && raw < (0.5f + snap) && slopeSlider->getValue() == 1.0)
                    harmonic_volumes[i]->setValue(0.5f, juce::dontSendNotification);
            };

        harmonic_phases[i] = std::make_unique<BoxSliderVerticalComponent>(ConfigKeys::HarmonicBoxSliderVertical);
        harmonic_phases[i]->setValue(ParameterConfigs::harmonicPhaseDefault(i));
        harmonic_phases[i]->setDoubleClickReturnValue(true, ParameterConfigs::harmonicPhaseDefault(i));
        harmonic_phases[i]->setScrollWheelEnabled(false);
        harmonic_phases[i]->setVisible(true);

        registry.getAudioProcessorValueTreeState()
            .addParameterListener(ParameterConfigs::harmonicPhaseID(i), this);

        harmonic_phases[i]->onDragStart = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never); };
        harmonic_phases[i]->onDragEnd   = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);   };

        harmonic_phases[i]->onValueChange = [this, i]()
            {
                const auto raw = static_cast<float>(harmonic_phases[i]->getValue());
                if (auto* param = registry.getAudioProcessorValueTreeState()
                    .getParameter(ParameterConfigs::harmonicPhaseID(i)))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(raw);
                    param->endChangeGesture();
                }
            };

        harmonic_labels[i] = std::make_unique<juce::Label>();
        harmonic_labels[i]->setText(juce::String(i + 1), juce::dontSendNotification);
        harmonic_labels[i]->setJustificationType(juce::Justification::centred);
        harmonic_labels[i]->setMinimumHorizontalScale(0.5f);

        harmonic_content_panel->addChildComponent(harmonic_volumes[i].get());
        harmonic_content_panel->addChildComponent(harmonic_labels[i].get());
        harmonic_content_panel->addChildComponent(harmonic_phases[i].get());
    }

    harmonic_content_panel->setVisible(true);
    harmonic_viewport->setViewedComponent(harmonic_content_panel.get(), false);
    harmonic_viewport->setVisible(true);
    harmonic_viewport->setScrollBarsShown(false, true);
    harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);
    harmonic_border_panel->addChildComponent(harmonic_viewport.get());
    addAndMakeVisible(harmonic_border_panel.get());

    zoomLabel = std::make_unique<juce::Label>();
    zoomLabel->setText("Zoom:", juce::dontSendNotification);
    addAndMakeVisible(zoomLabel.get());

    zoomSlider = std::make_unique<BoxSliderHorizontalComponent>(ConfigKeys::ControlBoxSliderHorizontal);
    // The step of 1.0 is not configured: a zoom value is a column width in whole pixels, and the
    // onValueChange below casts it into an int, so a fractional step could not survive the cast.
    zoomSlider->setRange(config.getZoomMin(), config.getZoomMax(), 1.0);
    zoomSlider->setValue(config.getZoomDefault());
    zoomSlider->setDoubleClickReturnValue(true, config.getZoomDefault());
    zoomSlider->onValueChange = [this]()
        {
            harmonicSliderWidth = static_cast<int>(zoomSlider->getValue());
            resized();
        };
    addAndMakeVisible(zoomSlider.get());

    slopeLabel = std::make_unique<juce::Label>();
    slopeLabel->setText("Slope:", juce::dontSendNotification);
    addAndMakeVisible(slopeLabel.get());

    slopeSlider = std::make_unique<BoxSliderHorizontalComponent>(ConfigKeys::ControlBoxSliderHorizontal);
    // The 0.0..1.0 domain is not configured: calculateSlopedSliderValue() is defined on a 0..1
    // slopeAmount and its midpoint snap fires only at exactly 1.0, so any other bound would put
    // the transform outside its own domain and silently disable the snap.
    slopeSlider->setRange(0.0, 1.0, config.getSlopeStep());
    slopeSlider->setValue(config.getSlopeDefault());
    // Resetting here is not the cheap operation it looks like: onValueChange below rewrites every
    // harmonic slider's display value and its own double-click target, exactly as a drag would.
    slopeSlider->setDoubleClickReturnValue(true, config.getSlopeDefault());
    slopeSlider->onValueChange = [this]()
        {
            auto& tree = registry.getAudioProcessorValueTreeState();
            const double slope = slopeSlider->getValue();
            for (auto& slider : harmonic_volumes)
            {
                int i = slider->getProperties()["HarmonicIndex"];

                // The double-click reset value is in slider (display) space, so it must track
                // the slope — otherwise resetting under a non-zero slope jumps to the slope=0
                // position instead of the standard series at the current slope.
                slider->setDoubleClickReturnValue(true, juce::jlimit(0.0f, 1.0f,
                    HarmonicEditor::calculateSlopedSliderValue(ParameterConfigs::harmonicVolumeDefault(i), i, slope, config.getSnapAmount())));

                if (auto* param = tree.getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    double sloped = juce::jlimit(0.0f, 1.0f,
                        HarmonicEditor::calculateSlopedSliderValue(param->getValue(), i, slope, config.getSnapAmount()));
                    slider->setValue(sloped, juce::dontSendNotification);
                    slider->repaint();
                }
            }
        };
    addAndMakeVisible(slopeSlider.get());
}

void HarmonicEditor::repositionViewport(const juce::Rectangle<int> viewportArea)
{
    const auto oldPos = harmonic_viewport->getViewPosition();
    const int  oldWidth = harmonic_content_panel->getWidth();
    const int  viewWidth = harmonic_viewport->getWidth();
    const bool anchoredLeft = (oldPos.getX() < 10);

    float centerFraction = 0.0f;
    if (!anchoredLeft && oldWidth > 0)
        centerFraction = (static_cast<float>(oldPos.getX()) + static_cast<float>(viewWidth) / 2.0f) / static_cast<float>(oldWidth);

    // The border panel's bounds are resized()'s job, not this method's -- it frames the whole
    // widget including the control bar, while `viewportArea` is only the scrollable region above
    // that bar. The viewport is a child of the border panel, and the panel is positioned at the
    // editor's origin, so the two share a coordinate space and `viewportArea` needs no translation.
    // The 1px inset keeps the viewport off the panel's own 1px outline.
    harmonic_viewport->setBounds(viewportArea.reduced(1));
    harmonic_content_panel->setBounds(0, 0,
        harmonicSliderWidth * Constants::harmonicAmount,
        harmonic_viewport->getMaximumVisibleHeight());

    int newViewX = 0;
    if (!anchoredLeft)
    {
        // jlimit requires lowerLimit <= upperLimit; when the content panel is narrower than
        // the viewport (zoomed far out on a wide window) there's nothing to scroll, so pin to 0
        // instead of handing jlimit an inverted range.
        const int maxViewX = juce::jmax(0, harmonic_content_panel->getWidth() - viewWidth);
        newViewX = static_cast<int>(centerFraction * static_cast<float>(harmonic_content_panel->getWidth()) - static_cast<float>(viewWidth) / 2.0f);
        newViewX = juce::jlimit(0, maxViewX, newViewX);
    }
    harmonic_viewport->setViewPosition(newViewX, oldPos.getY());
}

float HarmonicEditor::calculateSlopedSliderValue(const double paramValue, const int harmonicIndex, const double slopeAmount,
                                                 const float snapAmount, const bool snapToHalf)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double relative = (paramValue < defaultValue)
        ? 0.5 * (paramValue / defaultValue)
        : 0.5 + 0.5 * ((paramValue - defaultValue) / (1.0 - defaultValue));

    double result = (1.0 - slopeAmount) * paramValue + slopeAmount * relative;
    if (snapToHalf && result > (0.5f - snapAmount) && result < (0.5f + snapAmount) && slopeAmount == 1.0)
        result = 0.5;

    return static_cast<float>(result);
}

float HarmonicEditor::calculateInverseSlopedSliderValue(const double sliderValue, const int harmonicIndex, const double slopeAmount,
                                                        const float snapAmount, const bool snapToHalf)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double pivot = (1.0 - slopeAmount) * defaultValue + slopeAmount * 0.5;
    double tmp = sliderValue;

    if (snapToHalf && tmp > (0.5f - snapAmount) && tmp < (0.5f + snapAmount) && slopeAmount == 1.0)
        tmp = 0.5;

    const double result = (tmp < pivot)
        ? (defaultValue / pivot) * tmp
        : defaultValue + ((1.0 - defaultValue) / (1.0 - pivot)) * (tmp - pivot);

    return static_cast<float>(result);
}
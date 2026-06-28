/*
  ==============================================================================

    HarmonicEditor.cpp
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicEditor.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/VerticalBoxSliderComponent.h"
#include "Graphics/Components/HorizontalBoxSliderComponent.h"

//==============================================================================

HarmonicEditor::HarmonicEditor(ParameterRegistry& registry)
    : registry(registry),
      borderPanelConfig(std::nullopt, true,
          ColorManager::Background_1, ColorManager::Foreground_2, ColorManager::Color_1,
          ColorManager::Selected, ColorManager::Background_3, true),
      contentPanelConfig(std::nullopt, false,
          ColorManager::Background_2, ColorManager::Foreground_3, ColorManager::Color_1,
          ColorManager::Selected, ColorManager::Background_3, true)
{
    harmonic_border_panel  = std::make_unique<PanelComponent>(borderPanelConfig);
    harmonic_viewport      = std::make_unique<HorizontalViewport>(
        ConfigFactory::getInstance().getHorizontalViewportConfig(ConfigFactory::HarmonicViewport));
    harmonic_content_panel = std::make_unique<PanelComponent>(contentPanelConfig);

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

    // 1. Slice control bar and gap off the bottom
    auto controlBar = bounds.removeFromBottom(layout.controlBarHeight);
    bounds.removeFromBottom(layout.controlGap);

    // 2. Size viewport first so getMaximumVisibleHeight() is accurate
    repositionViewport(bounds);

    // 3. Lay out sliders inside the content panel using the actual visible height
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
        harmonic_labels[i]->setFont(juce::Font(juce::FontOptions(0.561f * harmonicSliderWidth)));
    }

    const int halfWidth = controlBar.getWidth() / 2;
    const int labelWidth = halfWidth / 4;

    auto zoomZone = controlBar.removeFromLeft(halfWidth);
    zoomLabel->setBounds(zoomZone.removeFromLeft(labelWidth));
    zoomSlider->setBounds(zoomZone);

    slopeLabel->setBounds(controlBar.removeFromLeft(labelWidth));
    slopeSlider->setBounds(controlBar);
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
                calculateSlopedSliderValue(newValue, i, (float)slopeSlider->getValue(), snapToHalf));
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
        harmonic_volumes[i] = std::make_unique<VerticalBoxSliderComponent>(
            ConfigFactory::getInstance().getVerticalBoxSliderConfig(ConfigFactory::HarmonicSlider));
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

                const float raw = (float)harmonic_volumes[i]->getValue();
                const float deSloped = calculateInverseSlopedSliderValue(raw, i, (float)slopeSlider->getValue(), snapToHalf);

                if (auto* param = registry.getAudioProcessorValueTreeState()
                    .getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(deSloped);
                    param->endChangeGesture();
                }
                if (snapToHalf && raw > (0.5f - snapAmount) && raw < (0.5f + snapAmount) && slopeSlider->getValue() == 1.0)
                    harmonic_volumes[i]->setValue(0.5f, juce::dontSendNotification);
            };

        harmonic_phases[i] = std::make_unique<VerticalBoxSliderComponent>(
            ConfigFactory::getInstance().getVerticalBoxSliderConfig(ConfigFactory::HarmonicSlider));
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
                const float raw = (float)harmonic_phases[i]->getValue();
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

    zoomSlider = std::make_unique<HorizontalBoxSliderComponent>(
        ConfigFactory::getInstance().getHorizontalBoxSliderConfig(ConfigFactory::ControlSlider));
    zoomSlider->setRange(layout.minZoom, layout.maxZoom, 1.0);
    zoomSlider->setValue(layout.defaultSliderWidth);
    zoomSlider->setDoubleClickReturnValue(true, layout.defaultSliderWidth);
    zoomSlider->onValueChange = [this]()
        {
            harmonicSliderWidth = (int)zoomSlider->getValue();
            resized();
        };
    addAndMakeVisible(zoomSlider.get());

    slopeLabel = std::make_unique<juce::Label>();
    slopeLabel->setText("Slope:", juce::dontSendNotification);
    addAndMakeVisible(slopeLabel.get());

    slopeSlider = std::make_unique<HorizontalBoxSliderComponent>(
        ConfigFactory::getInstance().getHorizontalBoxSliderConfig(ConfigFactory::ControlSlider));
    slopeSlider->setRange(0.0, 1.0, 0.01);
    slopeSlider->setValue(0.0);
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
                    calculateSlopedSliderValue(ParameterConfigs::harmonicVolumeDefault(i), i, slope)));

                if (auto* param = tree.getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    double sloped = juce::jlimit(0.0f, 1.0f,
                        calculateSlopedSliderValue(param->getValue(), i, slope));
                    slider->setValue(sloped, juce::dontSendNotification);
                    slider->repaint();
                }
            }
        };
    addAndMakeVisible(slopeSlider.get());
}

void HarmonicEditor::repositionViewport(juce::Rectangle<int> viewportArea)
{
    const auto oldPos = harmonic_viewport->getViewPosition();
    const int  oldWidth = harmonic_content_panel->getWidth();
    const int  viewWidth = harmonic_viewport->getWidth();
    const bool anchoredLeft = (oldPos.getX() < 10);

    float centerFraction = 0.0f;
    if (!anchoredLeft && oldWidth > 0)
        centerFraction = (oldPos.getX() + viewWidth / 2.0f) / oldWidth;

    harmonic_border_panel->setBounds(viewportArea);
    harmonic_viewport->setBounds(harmonic_border_panel->getLocalBounds().reduced(1));
    harmonic_content_panel->setBounds(0, 0,
        harmonicSliderWidth * Constants::harmonicAmount,
        harmonic_viewport->getMaximumVisibleHeight());

    int newViewX = 0;
    if (!anchoredLeft)
    {
        newViewX = (int)(centerFraction * harmonic_content_panel->getWidth() - viewWidth / 2.0f);
        newViewX = juce::jlimit(0, harmonic_content_panel->getWidth() - viewWidth, newViewX);
    }
    harmonic_viewport->setViewPosition(newViewX, oldPos.getY());
}

float HarmonicEditor::calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount, bool snapToHalf)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double relative = (paramValue < defaultValue)
        ? 0.5 * (paramValue / defaultValue)
        : 0.5 + 0.5 * ((paramValue - defaultValue) / (1.0 - defaultValue));

    double result = (1.0 - slopeAmount) * paramValue + slopeAmount * relative;
    if (snapToHalf && result > (0.5f - snapAmount) && result < (0.5f + snapAmount) && slopeAmount == 1.0)
        result = 0.5;

    return (float)result;
}

float HarmonicEditor::calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount, bool snapToHalf)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double pivot = (1.0 - slopeAmount) * defaultValue + slopeAmount * 0.5;
    double tmp = sliderValue;

    if (snapToHalf && tmp > (0.5f - snapAmount) && tmp < (0.5f + snapAmount) && slopeAmount == 1.0)
        tmp = 0.5;

    const double result = (tmp < pivot)
        ? (defaultValue / pivot) * tmp
        : defaultValue + ((1.0 - defaultValue) / (1.0 - pivot)) * (tmp - pivot);

    return (float)result;
}
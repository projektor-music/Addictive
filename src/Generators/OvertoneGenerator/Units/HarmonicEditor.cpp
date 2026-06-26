/*
  ==============================================================================

    HarmonicEditor.cpp
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicEditor.h"

//==============================================================================

HarmonicEditor::HarmonicEditor(ParameterRegistry& registry)
    : registry(registry)
{
    harmonic_border_panel = std::make_unique<PanelComponent>(
        "", false, false, false, false, true, false, 0, 0,
        ColorManager::Background_1, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Text_header, ColorManager::Selected, ColorManager::Background_3
    );
    harmonic_viewport = std::make_unique<HorizontalViewport>();
    harmonic_content_panel = std::make_unique<PanelComponent>(
        "", false, false, false, false, false, false, 0, 0,
        ColorManager::Background_2, ColorManager::Foreground_3, ColorManager::Color_1,
        ColorManager::Text_header, ColorManager::Selected, ColorManager::Background_3
    );

    createControls();
}

HarmonicEditor::~HarmonicEditor()
{
    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        harmonic_volumes[i]->setLookAndFeel(nullptr);
        harmonic_phases[i]->setLookAndFeel(nullptr);
        registry.getAudioProcessorValueTreeState()
            .removeParameterListener(ParameterConfigs::harmonicVolumeID(i), this);
        registry.getAudioProcessorValueTreeState()
            .removeParameterListener(ParameterConfigs::harmonicPhaseID(i), this);
    }
    zoomSlider->setLookAndFeel(nullptr);
    slopeSlider->setLookAndFeel(nullptr);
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
            float sloped = juce::jlimit(0.0f, 1.0f,
                calculateSlopedSliderValue(newValue, i, (float)slopeSlider->getValue()));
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
        harmonic_volumes[i] = std::make_unique<juce::Slider>();
        harmonic_volumes[i]->setSliderStyle(juce::Slider::LinearVertical);
        harmonic_volumes[i]->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        harmonic_volumes[i]->setVelocityBasedMode(false);
        harmonic_volumes[i]->setRange(0.0, 1.0, 0.0000001f);
        harmonic_volumes[i]->setSkewFactor(1.0);
        harmonic_volumes[i]->setValue(ParameterConfigs::harmonicVolumeDefault(i));
        harmonic_volumes[i]->setDoubleClickReturnValue(true, ParameterConfigs::harmonicVolumeDefault(i));
        harmonic_volumes[i]->setScrollWheelEnabled(false);
        harmonic_volumes[i]->setVisible(true);
        harmonic_volumes[i]->setLookAndFeel(&boxSliderLookAndFeel);
        harmonic_volumes[i]->getProperties().set("HarmonicIndex", i);

        registry.getAudioProcessorValueTreeState()
            .addParameterListener(ParameterConfigs::harmonicVolumeID(i), this);

        harmonic_volumes[i]->onDragStart = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never); };
        harmonic_volumes[i]->onDragEnd   = [this] { harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);   };

        harmonic_volumes[i]->onValueChange = [this, i]()
            {
                const float raw = (float)harmonic_volumes[i]->getValue();
                const float deSloped = calculateInverseSlopedSliderValue(raw, i, (float)slopeSlider->getValue());

                if (auto* param = registry.getAudioProcessorValueTreeState()
                    .getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(deSloped);
                    param->endChangeGesture();
                }
                if (raw > (0.5f - snapAmount) && raw < (0.5f + snapAmount) && slopeSlider->getValue() == 1.0)
                    harmonic_volumes[i]->setValue(0.5f, juce::dontSendNotification);
            };

        harmonic_phases[i] = std::make_unique<juce::Slider>();
        harmonic_phases[i]->setSliderStyle(juce::Slider::LinearVertical);
        harmonic_phases[i]->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        harmonic_phases[i]->setVelocityBasedMode(false);
        harmonic_phases[i]->setRange(0.0, 1.0, 0.0000001f);
        harmonic_phases[i]->setValue(ParameterConfigs::harmonicPhaseDefault(i));
        harmonic_phases[i]->setDoubleClickReturnValue(true, ParameterConfigs::harmonicPhaseDefault(i));
        harmonic_phases[i]->setScrollWheelEnabled(false);
        harmonic_phases[i]->setVisible(true);
        harmonic_phases[i]->setLookAndFeel(&boxSliderLookAndFeel);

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

    zoomSlider = std::make_unique<juce::Slider>();
    zoomSlider->setSliderStyle(juce::Slider::LinearHorizontal);
    zoomSlider->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    zoomSlider->setRange(layout.minZoom, layout.maxZoom, 1.0);
    zoomSlider->setValue(layout.defaultSliderWidth);
    zoomSlider->setDoubleClickReturnValue(true, layout.defaultSliderWidth);
    zoomSlider->setLookAndFeel(&boxSliderLookAndFeel);
    zoomSlider->onValueChange = [this]()
        {
            harmonicSliderWidth = (int)zoomSlider->getValue();
            resized();
        };
    addAndMakeVisible(zoomSlider.get());

    slopeLabel = std::make_unique<juce::Label>();
    slopeLabel->setText("Slope:", juce::dontSendNotification);
    addAndMakeVisible(slopeLabel.get());

    slopeSlider = std::make_unique<juce::Slider>();
    slopeSlider->setSliderStyle(juce::Slider::LinearHorizontal);
    slopeSlider->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    slopeSlider->setRange(0.0, 1.0, 0.01);
    slopeSlider->setValue(0.0);
    slopeSlider->setLookAndFeel(&boxSliderLookAndFeel);
    slopeSlider->onValueChange = [this]()
        {
            auto& tree = registry.getAudioProcessorValueTreeState();
            for (auto& slider : harmonic_volumes)
            {
                int i = slider->getProperties()["HarmonicIndex"];
                if (auto* param = tree.getParameter(ParameterConfigs::harmonicVolumeID(i)))
                {
                    double sloped = juce::jlimit(0.0f, 1.0f,
                        calculateSlopedSliderValue(param->getValue(), i, (double)slopeSlider->getValue()));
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

float HarmonicEditor::calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double relative = (paramValue < defaultValue)
        ? 0.5 * (paramValue / defaultValue)
        : 0.5 + 0.5 * ((paramValue - defaultValue) / (1.0 - defaultValue));

    double result = (1.0 - slopeAmount) * paramValue + slopeAmount * relative;
    if (result > (0.5f - snapAmount) && result < (0.5f + snapAmount) && slopeAmount == 1.0)
        result = 0.5;

    return (float)result;
}

float HarmonicEditor::calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount)
{
    const double defaultValue = 0.67 / (harmonicIndex + 1);
    const double pivot = (1.0 - slopeAmount) * defaultValue + slopeAmount * 0.5;
    double tmp = sliderValue;

    if (tmp > (0.5f - snapAmount) && tmp < (0.5f + snapAmount) && slopeAmount == 1.0)
        tmp = 0.5;

    const double result = (tmp < pivot)
        ? (defaultValue / pivot) * tmp
        : defaultValue + ((1.0 - defaultValue) / (1.0 - pivot)) * (tmp - pivot);

    return (float)result;
}
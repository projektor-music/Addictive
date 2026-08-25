/*
  ==============================================================================

    ParameterPopupComponent.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterPopupComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // How the popup divides itself, as ratios rather than pixel heights: a ratio says how a unit
    // DIVIDES, which is structure and stays local, where a distance is spacing and belongs to the
    // box model. Same split TuningComponent settled.
    //
    // The value row takes the largest share because it holds a bordered field rather than bare
    // text, and the range row the smallest because it is the one line nobody has to read.
    constexpr float nameRowRatio = 0.28f;
    constexpr float valueRowRatio = 0.44f;

    // Of the value row's width, how much the unit annotation takes. The field keeps the rest.
    constexpr float unitColumnRatio = 0.22f;
}

ParameterPopupComponent::ParameterPopupComponent(const ConfigKeys::ParameterPopupType key,
                                                 juce::RangedAudioParameter& parameterToEdit,
                                                 const TempoSource* tempoToUse)
    : config(ConfigFactory::getInstance().getParameterPopupConfig(key)),
      parameter(parameterToEdit),
      tempo(tempoToUse)
{
    // The name is mandatory rather than decorative. A thousand near-identical harmonic bars side by
    // side give positional context alone no way to say which one was clicked.
    nameLabel = std::make_unique<TextLabelStaticComponent>(config.getNameKey(), parameter.getName(256));
    valueField = std::make_unique<TextEntryComponent>(config.getValueKey());
    unitLabel = std::make_unique<TextLabelStaticComponent>(config.getUnitKey(), parameter.getLabel());

    // Both endpoints through the parameter's own formatter, which is nearly free once the parameter
    // owns its formatting and is exactly what someone about to type a number needs to know.
    const auto& range = parameter.getNormalisableRange();
    const auto minimum = parameter.getText(parameter.convertTo0to1(range.start), 0);
    const auto maximum = parameter.getText(parameter.convertTo0to1(range.end), 0);
    rangeLabel = std::make_unique<TextLabelStaticComponent>(config.getRangeKey(), minimum + " - " + maximum);

    addAndMakeVisible(nameLabel.get());
    addAndMakeVisible(valueField.get());
    addAndMakeVisible(unitLabel.get());
    addAndMakeVisible(rangeLabel.get());

    refreshFromParameter();

    // Enter commits, Escape cancels, clicking away commits -- how text fields behave everywhere
    // else, and matching an established convention needs no justification where deviating would.
    valueField->onReturnKey = [this]
    {
        if (commit() && onDismiss)
            onDismiss();
    };

    valueField->onEscapeKey = [this]
    {
        if (onDismiss)
            onDismiss();
    };

    // Click-away commits rather than cancelling. Cancelling is safer against accidents, but "I
    // typed it, clicked back on the knob, and nothing happened" is the more confusing failure.
    valueField->onFocusLost = [this]
    {
        if (commit() && onDismiss)
            onDismiss();
    };

    parameter.addListener(this);
}

ParameterPopupComponent::~ParameterPopupComponent()
{
    parameter.removeListener(this);
}

void ParameterPopupComponent::paint(juce::Graphics& g)
{
    // fillAll() would flood the margin band; the border box is what this popup owns.
    const auto border = getBorderBounds();

    g.setColour(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase()));
    g.fillRect(border);

    g.setColour(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase()));
    g.drawRect(border, (int) config.getOutlineWidth());
}

void ParameterPopupComponent::resized()
{
    auto content = getContentBounds();

    const int totalHeight = content.getHeight();
    const int nameHeight = (int) ((float) totalHeight * nameRowRatio);
    const int valueHeight = (int) ((float) totalHeight * valueRowRatio);

    nameLabel->setBounds(content.removeFromTop(nameHeight));

    auto valueRow = content.removeFromTop(valueHeight);
    const int unitWidth = (int) ((float) valueRow.getWidth() * unitColumnRatio);

    // The unit is taken off the right first, so the field keeps whatever is left rather than the
    // two competing for it. A row laid out the other way round would shrink the field by a rounding
    // error every time the popup's width changed.
    unitLabel->setBounds(valueRow.removeFromRight(unitWidth));
    valueField->setBounds(valueRow);

    // Whatever remains, rather than a third computed height: three rounded-down thirds strand a
    // pixel, and the row that should absorb it is the one nobody measures against.
    rangeLabel->setBounds(content);
}

bool ParameterPopupComponent::commit()
{
    // A null tempo answers the fallback rather than refusing: a parameter with no route to a tempo
    // source is one whose unit refuses note values anyway, so the number is never actually used.
    const double bpm = tempo != nullptr ? tempo->getBpmOrFallback() : TempoSource::fallbackBpm;

    const auto parsed = ParameterFormats::parse(resolveUnit(), valueField->getText(), bpm);

    // A refusal leaves the text exactly as typed and the popup open. Blanking or reverting it would
    // remove the only evidence the user has that the input did not land.
    if (! parsed.has_value())
        return false;

    // Clamping rather than refusing, because that is what dragging already does -- typing 20000 into
    // a 16-second time means the same as dragging to the top of its travel.
    const auto& range = parameter.getNormalisableRange();
    const auto clamped = juce::jlimit(range.start, range.end, (float) *parsed);

    // One complete host gesture, exactly as the double-click reset already is: a DAW writing
    // automation sees one event rather than one per keystroke.
    committing = true;
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.convertTo0to1(clamped));
    parameter.endChangeGesture();
    committing = false;

    return true;
}

void ParameterPopupComponent::refreshFromParameter()
{
    valueField->setText(parameter.getText(parameter.getValue(), 0), juce::dontSendNotification);
}

ParameterFormats::Unit ParameterPopupComponent::resolveUnit() const
{
    const auto label = parameter.getLabel();

    for (const auto unit : { ParameterFormats::Unit::Milliseconds, ParameterFormats::Unit::Decibels,
                             ParameterFormats::Unit::Semitones, ParameterFormats::Unit::Cents,
                             ParameterFormats::Unit::Octaves, ParameterFormats::Unit::Hertz })
    {
        if (ParameterFormats::label(unit) == label)
            return unit;
    }

    // An empty label is genuinely Normalised; an unrecognised one is a parameter whose unit string
    // came from somewhere other than ParameterFormats, and reading it as a plain number is the
    // behaviour least likely to surprise.
    return ParameterFormats::Unit::Normalised;
}

void ParameterPopupComponent::parameterValueChanged(int, float)
{
    // The popup's own commit is what triggered this, and the text it would reseed is the text the
    // user is still looking at while the popup dismisses.
    if (committing)
        return;

    juce::Component::SafePointer<ParameterPopupComponent> safeThis(this);
    juce::MessageManager::callAsync([safeThis]
    {
        if (safeThis != nullptr)
            safeThis->refreshFromParameter();
    });
}

void ParameterPopupComponent::parameterGestureChanged(int, bool)
{
}

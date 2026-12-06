/*
  ==============================================================================

    DomainStateEditableParameter.cpp
    Created: 28 Aug 2026

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DomainStateEditableParameter.h"

//==============================================================================

namespace
{
    // The same divisor the output module's toggles use: roughly 15 Hz rather than 60. What it costs
    // is latency between an outside write and a field reseeding, which nobody is watching for --
    // what it saves is three quarters of the version reads, per adapter, and there are 512 of them.
    constexpr int watchRateDivisor = 4;
}

DomainStateEditableParameter::DomainStateEditableParameter(DomainStateRegistry& registryToEdit,
                                                           DomainStateWatcher& watcherToUse,
                                                           const DomainStateRegistry::Handle handleToEdit,
                                                           const int elementToEdit,
                                                           juce::String nameToShow,
                                                           const ParameterFormats::Unit unitToShow,
                                                           const int decimalsToShow,
                                                           const int laneToEdit)
    : registry(registryToEdit), watcher(watcherToUse), handle(handleToEdit), element(elementToEdit),
      lane(laneToEdit), name(std::move(nameToShow)), unit(unitToShow), decimals(decimalsToShow)
{
}

void DomainStateEditableParameter::setDisplayRange(const juce::Range<float> range)
{
    // An inverted or empty range is ignored rather than stored: every mapping below would divide by
    // its length, and a style or wiring mistake should not be able to fault a control.
    if (range.getLength() > 0.0f)
        displayRange = range;
}

void DomainStateEditableParameter::setWholeNumbers(const bool wholeNumbers) noexcept
{
    stepsWhole = wholeNumbers;
}

void DomainStateEditableParameter::setSkewFactor(const float skew) noexcept
{
    skewFactor = skew;
}

DomainStateEditableParameter::~DomainStateEditableParameter()
{
    // Only ever registered while a listener was, so unwatching unconditionally would remove nothing
    // and say nothing -- but the watcher outlives this object, so a watch left behind would call
    // into freed memory on the next tick.
    if (! listeners.isEmpty())
        watcher.unwatchAll(this);
}

juce::String DomainStateEditableParameter::getName(const int maximumLength) const
{
    return maximumLength > 0 ? name.substring(0, maximumLength) : name;
}

juce::String DomainStateEditableParameter::getLabel() const
{
    return ParameterFormats::label(unit);
}

juce::NormalisableRange<float> DomainStateEditableParameter::getNormalisableRange() const
{
    const auto range = displayRange.value_or(registry.getRange(handle));

    if (stepsWhole || registry.getKind(handle) == DomainStateRegistry::Kind::Int)
        return { range.getStart(), range.getEnd(), 1.0f, skewFactor };

    return { range.getStart(), range.getEnd(), 0.0f, skewFactor };
}

void DomainStateEditableParameter::setTextFormatter(TextFormatter formatter)
{
    textFormatter = std::move(formatter);
}

juce::String DomainStateEditableParameter::getTextForValue(const float normalised, int) const
{
    const auto range = getNormalisableRange();
    const auto plain = range.convertFrom0to1(normalised);

    if (textFormatter)
        return textFormatter(plain);

    return ParameterFormats::format(unit, (double) plain, decimals);
}

float DomainStateEditableParameter::convertTo0to1(const float plain) const
{
    return getNormalisableRange().convertTo0to1(plain);
}

float DomainStateEditableParameter::getValue() const
{
    return convertTo0to1(registry.get(handle, element, lane));
}

float DomainStateEditableParameter::getDefaultValue() const
{
    return convertTo0to1(registry.getDefault(handle, element, lane));
}

juce::String DomainStateEditableParameter::getStorageId() const
{
    return registry.getId(handle);
}

void DomainStateEditableParameter::beginChangeGesture()
{
}

void DomainStateEditableParameter::setValueNotifyingHost(const float normalised)
{
    const auto range = getNormalisableRange();

    registry.set(handle, element, range.snapToLegalValue(range.convertFrom0to1(normalised)), lane);

    // Read after the write rather than predicted from before it: set() bumps the counter itself, and
    // this has to be the value a later tick will actually see.
    versionAfterOwnWrite = registry.getVersion(handle);
    hasUnreportedOwnWrite = true;
}

void DomainStateEditableParameter::endChangeGesture()
{
}

void DomainStateEditableParameter::addChangeListener(EditableParameter::Listener* listener)
{
    if (listener == nullptr)
        return;

    const bool wasUnwatched = listeners.isEmpty();

    listeners.add(listener);

    if (wasUnwatched)
        watcher.watch(this, handle, watchRateDivisor, [this] { handleEntryChanged(); });
}

void DomainStateEditableParameter::removeChangeListener(EditableParameter::Listener* listener)
{
    listeners.remove(listener);

    if (listeners.isEmpty())
        watcher.unwatchAll(this);
}

void DomainStateEditableParameter::handleEntryChanged()
{
    if (hasUnreportedOwnWrite)
    {
        hasUnreportedOwnWrite = false;

        // Still the version this adapter's own write produced, so nothing has happened since and
        // there is nothing to tell anyone. A version that has moved on means somebody else wrote
        // after us, which is news -- so that case falls through rather than being swallowed.
        if (registry.getVersion(handle) == versionAfterOwnWrite)
            return;
    }

    listeners.call([](EditableParameter::Listener& listener) { listener.editableValueChanged(); });
}

/*
  ==============================================================================

    ParameterPopupComponent.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterPopupComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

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

    /** The header line above the modulator list, and how tall it is. */
    constexpr int modulationHeaderHeight = 18;

    /**
        How often the popup polls the assignment entry, as a divisor of the watcher's tick.

        The same divisor every other settings watch uses. What it costs is latency between an
        assignment appearing elsewhere and this list growing, which is a case that barely exists --
        the popup is modal in practice.
    */
    constexpr int watchRateDivisor = 4;
}

//==============================================================================
// OutsideClickWatcher

ParameterPopupComponent::OutsideClickWatcher::OutsideClickWatcher(ParameterPopupComponent& owner)
    : owner(owner)
{
}

ParameterPopupComponent::OutsideClickWatcher::~OutsideClickWatcher()
{
    stop();
}

void ParameterPopupComponent::OutsideClickWatcher::start()
{
    if (listening) return;
    juce::Desktop::getInstance().addGlobalMouseListener(this);
    listening = true;
}

void ParameterPopupComponent::OutsideClickWatcher::stop()
{
    if (! listening) return;
    juce::Desktop::getInstance().removeGlobalMouseListener(this);
    listening = false;
}

void ParameterPopupComponent::OutsideClickWatcher::mouseDown(const juce::MouseEvent& event)
{
    if (isInsideAnyPopup(event.originalComponent))
        return;

    // Committed first, so a refused value keeps the popup open as clicking away always did.
    if (owner.commit() && owner.onDismiss)
        owner.onDismiss();
}

//==============================================================================
// ParameterPopupComponent

bool ParameterPopupComponent::isInsideAnyPopup(const juce::Component* pressed) noexcept
{
    return pressed != nullptr
        && (dynamic_cast<const ParameterPopupComponent*>(pressed) != nullptr
            || pressed->findParentComponentOfClass<ParameterPopupComponent>() != nullptr);
}

void ParameterPopupComponent::parentHierarchyChanged()
{
    BaseComponent::parentHierarchyChanged();

    if (getParentComponent() == nullptr)
    {
        outsideClickWatcher.stop();
        return;
    }

    // A turn later, so the press that raised the popup is not taken for an outside one.
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ParameterPopupComponent>(this)]
    {
        if (safe != nullptr && safe->getParentComponent() != nullptr)
            safe->outsideClickWatcher.start();
    });
}

ParameterPopupComponent::ParameterPopupComponent(const ConfigKeys::ParameterPopupType key,
                                                 EditableParameter& parameterToEdit,
                                                 const TempoSource* tempoToUse,
                                                 ModulationUiState* modulationToUse,
                                                 const ModTarget targetToList)
    : config(ConfigFactory::getInstance().getParameterPopupConfig(key)),
      parameter(parameterToEdit),
      tempo(tempoToUse),
      modulation(modulationToUse),
      target(targetToList)
{
    ManualAnchor::set(*this, ManualAnchors::parameterPopup);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);
    setTitle("Parameter");

    // The name is mandatory rather than decorative. A thousand near-identical harmonic bars side by
    // side give positional context alone no way to say which one was clicked.
    nameLabel = std::make_unique<TextLabelStaticComponent>(config.getNameKey(), parameter.getName(256));
    valueField = std::make_unique<TextEntryComponent>(config.getValueKey());
    ManualAnchor::set(*valueField, ManualAnchors::parameterPopupValue);
    unitLabel = std::make_unique<TextLabelStaticComponent>(config.getUnitKey(), parameter.getLabel());

    // Both endpoints through the parameter's own formatter, which is nearly free once the parameter
    // owns its formatting and is exactly what someone about to type a number needs to know.
    const auto range = parameter.getNormalisableRange();
    const auto minimum = parameter.getTextForValue(parameter.convertTo0to1(range.start), 0);
    const auto maximum = parameter.getTextForValue(parameter.convertTo0to1(range.end), 0);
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

    // Focus moving elsewhere commits without closing; only a press outside the popup closes it.
    valueField->onFocusLost = [this] { commit(); };

    parameter.addChangeListener(this);

    if (modulation != nullptr && target != ModTarget::None)
    {
        const auto assignmentEntry = modulation->getRouter().getDomainStateRegistry()
                                         .resolve(DomainStateConfigs::modAssignmentID);

        // Watched rather than pushed to, so removing the last row collapses the popup without the
        // row that removed it having to know what contains it.
        modulation->getWatcher().watch(this, assignmentEntry, watchRateDivisor,
                                       [this] { rebuildModulationRows(); });

        rebuildModulationRows();
    }
}

ParameterPopupComponent::~ParameterPopupComponent()
{
    if (modulation != nullptr)
        modulation->getWatcher().unwatchAll(this);

    parameter.removeChangeListener(this);
}

//==============================================================================

int ParameterPopupComponent::getModulationListHeight() const
{
    if (modulationRows.empty())
        return 0;

    const auto& rowConfig = ConfigFactory::getInstance().getModulationRowConfig(ConfigKeys::ModulationRow);

    return modulationHeaderHeight + (int) modulationRows.size() * rowConfig.getRowHeight();
}

std::optional<int> ParameterPopupComponent::getFixedHeight() const
{
    const auto base = config.getFixedHeight();

    if (! base.has_value())
        return base;

    return *base + getModulationListHeight();
}

juce::Rectangle<int> ParameterPopupComponent::getValueRowBounds() const
{
    return valueField->getBounds().getUnion(unitLabel->getBounds());
}

void ParameterPopupComponent::rebuildModulationRows()
{
    if (modulation == nullptr || target == ModTarget::None)
        return;

    auto& router = modulation->getRouter();

    // Collected first and compared, so a tick that changed some OTHER target's assignments does not
    // throw away rows a user may be part-way through dragging.
    std::vector<ModulationSourceId> wanted;

    for (int index = 0; index < router.getAssignmentCount(); ++index)
    {
        const auto assignment = router.getAssignment(index);

        if (assignment.target == target)
            wanted.push_back(assignment.source);
    }

    bool unchanged = wanted.size() == modulationRows.size();

    for (size_t index = 0; unchanged && index < wanted.size(); ++index)
        unchanged = modulationRows[index]->getSource() == wanted[index];

    if (unchanged)
        return;

    modulationRows.clear();

    for (const auto source : wanted)
    {
        auto row = std::make_unique<ModulationRowComponent>(ConfigKeys::ModulationRow, *modulation,
                                                            source, target);

        addAndMakeVisible(row.get());
        modulationRows.push_back(std::move(row));
    }

    if (modulationRows.empty())
    {
        modulationHeader.reset();
    }
    else
    {
        // Rebuilt rather than retitled, because the count is in its text and TextLabelStaticComponent
        // takes its text at construction -- a label is content, not state.
        modulationHeader = std::make_unique<TextLabelStaticComponent>(
            config.getRangeKey(),
            juce::String((int) modulationRows.size())
                + (modulationRows.size() == 1 ? " modulator" : " modulators"));

        addAndMakeVisible(modulationHeader.get());
    }

    // The popup owns its own height here, unlike every other component in the plugin: it is placed
    // by the raise rather than by a parent's layout pass, so there is nobody to ask for a resize.
    if (const auto height = getFixedHeight())
        setSize(getWidth(), *height);

    resized();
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

    // The list comes off the bottom BEFORE the three ratios are measured, which is the whole of how
    // the value row stays where it was: the ratios then divide the same box they always divided, and
    // the list is paid for by the popup being taller rather than by the rows above being shorter.
    auto list = content.removeFromBottom(getModulationListHeight());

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

    if (modulationRows.empty())
        return;

    modulationHeader->setBounds(list.removeFromTop(modulationHeaderHeight));

    const auto& rowConfig = ConfigFactory::getInstance().getModulationRowConfig(ConfigKeys::ModulationRow);

    for (auto& row : modulationRows)
        row->setBounds(list.removeFromTop(rowConfig.getRowHeight()));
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
    const auto range = parameter.getNormalisableRange();
    const auto clamped = juce::jlimit(range.start, range.end, (float) *parsed);

    // One complete host gesture, exactly as the double-click reset already is: a DAW writing
    // automation sees one event rather than one per keystroke. The editable is what stops this
    // write echoing back and reseeding the field mid-dismissal.
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.convertTo0to1(clamped));
    parameter.endChangeGesture();

    return true;
}

void ParameterPopupComponent::refreshFromParameter()
{
    valueField->setText(parameter.getTextForValue(parameter.getValue(), 0), juce::dontSendNotification);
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

void ParameterPopupComponent::editableValueChanged()
{
    // Straight through, with no hop and no SafePointer: the editable calls this on the message
    // thread and stops calling as soon as the destructor deregisters, so neither guard has anything
    // left to protect against.
    refreshFromParameter();
}

void ParameterPopupComponent::setKeyboardMode(const bool shouldUseKeyboard)
{
    keyboardMode = shouldUseKeyboard;
    valueField->setTakesFocusWhenShown(! shouldUseKeyboard);
}

bool ParameterPopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (keyboardMode && key == juce::KeyPress::escapeKey && onDismiss)
    {
        onDismiss();
        return true;
    }

    return false;
}

void ParameterPopupComponent::focusOfChildComponentChanged(FocusChangeType)
{
    dismissIfFocusLeft();
}

void ParameterPopupComponent::focusLost(FocusChangeType)
{
    dismissIfFocusLeft();
}

void ParameterPopupComponent::dismissIfFocusLeft()
{
    // The field holds no focus here, so its focus-lost commit never fires and leaving must close the popup instead.
    if (keyboardMode && ! hasKeyboardFocus(true) && onDismiss)
        onDismiss();
}

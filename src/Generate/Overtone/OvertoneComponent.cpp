/*
  ==============================================================================

    OvertoneComponent.cpp
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OvertoneComponent.h"

#include "Core/Managers/GlobalScaleManager.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <cmath>
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
OvertoneComponent::OvertoneComponent(const int generator, const ConfigKeys::OvertoneType key, ParameterRegistry& registry,
                                     DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                     const AudioTap& outputTap,
                                     FloatingLayerComponent* floatingLayer,
                                     ModulationUiState* modulation)
    : PanelComponent(ConfigFactory::getInstance().getOvertoneConfig(key).getPanelKey()),
      registry(registry),
      domainState(domainState),
      watcher(watcher),
      outputTap(outputTap),
      config(ConfigFactory::getInstance().getOvertoneConfig(key))
{
    ManualAnchor::set(*this, ManualAnchors::overtone);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Overtone " + juce::String(generator + 1));
    setHeaderTitle("Overtone " + juce::String(generator + 1));

    harmonicEditor = std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, domainState, watcher, generator);
    tuningPanel = std::make_unique<TuningPanelComponent>(ConfigKeys::TuningPanel, registry,
                                                         domainState, watcher, modulation, generator);
    waveformDisplay = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                 registry, domainState, watcher,
                                                                 outputTap, generator);
    outputSection = std::make_unique<OutputSectionComponent>(ConfigKeys::OutputSectionComponent,
                                                             registry, domainState, watcher, modulation, generator);
    effectsStrip = std::make_unique<EffectsStripComponent>(ConfigKeys::EffectsStripComponent, registry,
                                                          domainState, watcher,
                                                          HarmonicInsertTypeInfo::shipping(),
                                                          floatingLayer, modulation, generator);

    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningPanel.get());
    addAndMakeVisible(waveformDisplay.get());
    addAndMakeVisible(outputSection.get());
    addAndMakeVisible(effectsStrip.get());

    harmonicCountParameter = registry.getRawParameterPointer(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsCountID));

    // Seeded before the timer starts, because the first tick is a whole poll interval away and an
    // editor opened over a truncated patch would show an unwashed bank until then.
    timerCallback();

    startTimerHz(countPollHz);
}

OvertoneComponent::~OvertoneComponent()
{
    // Required rather than tidy: a running juce::Timer calling into a destroyed object is the
    // failure both measured views' destructors already guard against, and for the same reason.
    stopTimer();
}

void OvertoneComponent::timerCallback()
{
    if (harmonicCountParameter == nullptr || harmonicEditor == nullptr)
        return;

    // The raw pointer carries the parameter's own value, not a normalised one, so the count is
    // read as the integer it is. The editor ignores a value it already holds.
    harmonicEditor->setHarmonicCount(static_cast<int>(harmonicCountParameter->load()));
}

void OvertoneComponent::paint (juce::Graphics& g)
{
    // Overridden purely to delegate, so that "this component paints nothing of its own" is
    // stated rather than being indistinguishable from having forgotten to implement paint().
    PanelComponent::paint(g);
}

juce::Point<float> OvertoneComponent::getOutputNodeCentre(const int nodeSize) const
{
    return { (float) getWidth() - 0.5f * (float) nodeSize, (float) outputSection->getBounds().getCentreY() };
}

bool OvertoneComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress('l', juce::ModifierKeys::commandModifier, 0) && onArmCable)
    {
        onArmCable();
        return true;
    }

    return false;
}

float OvertoneComponent::scaleStep() const
{
    return GlobalScaleManager::getInstance().getScale();
}

juce::Rectangle<int> OvertoneComponent::getExitArrowBounds() const
{
    if (effectsStrip == nullptr || tuningPanel == nullptr || getWidth() <= 0)
        return {};

    // The locked slot is slot 0 by definition, and its rectangle is the strip's to decide -- asked
    // for rather than derived here, so this stays correct through any change to the division.
    const auto lockedInStrip = effectsStrip->getSlotBounds(EffectsStripComponent::lockedSlotIndex);

    if (lockedInStrip.isEmpty())
        return {};

    const auto locked = getLocalArea(effectsStrip.get(), lockedInStrip);

    // Every authored number below is multiplied by the editor-wide step. Nothing else would do it:
    // this component flexes on both axes, so layoutRow() gives it no transform, and these marks are
    // painted straight into its own untransformed coordinates.
    const float step = scaleStep();
    const int gap = (int) std::round((float) config.getArrowGap() * step);

    // The divider is the row the top row's panels draw their bottom outline on, which is the row
    // directly above the strip. The arrow stops short of it and never crosses it: a line entering a
    // box reads as something going INTO the chain, which is the opposite of what this says.
    const int dividerY = effectsStrip->getY() - 1;
    const int bottom = dividerY - gap;

    // And it starts a gap below the point the tuning column stops laying anything out, so the whole
    // mark lives in that column's own slack. The same gap at both ends: an asymmetric pair reads as
    // the arrow belonging to whichever end it sits nearer.
    //
    // Converted through getLocalArea() rather than added to the panel's getY(). Those two numbers
    // are in DIFFERENT spaces the moment that panel carries a transform, which it does at every step
    // below 1.0: getContentBottom() is in the panel's own logical coordinates, and getY() is its
    // pre-transform position here. Adding them put the arrow's top below the divider at half scale,
    // so the band came out negative and the arrow silently disappeared where it had the most room.
    const int columnBottom = getLocalArea(tuningPanel.get(),
                                          juce::Rectangle<int>(0, tuningPanel->getContentBottom(), 1, 1)).getY();
    const int top = columnBottom + gap;

    // Below a head plus an equal stem this stops being an arrow and becomes a chevron pointing at
    // nothing, so it is not drawn at all. Losing it is accepted rather than worked around: it is the
    // first thing to go as the window shortens, which is what letting it live only in the tuning
    // column's slack costs. Derived from arrowLength rather than authored as a second number, so the
    // two cannot drift.
    const int headLength = (int) std::round((float) config.getArrowLength() * step);

    if (bottom - top < headLength * 2)
        return {};

    const int spread = juce::jmax(1, (int) std::round((float) config.getArrowWidth() * step));

    // Still centred on the locked slot, although it no longer touches it: what the arrow points away
    // from is that slot, and the tuning column it points into is the same width.
    return { locked.getCentreX() - spread, top, spread * 2, bottom - top };
}

juce::Rectangle<int> OvertoneComponent::getRowDividerBounds() const
{
    if (effectsStrip == nullptr || getWidth() <= 0)
        return {};

    const auto content = getContentBounds();

    // One row, unscaled: the panel outlines this continues are drawn at their authored width with no
    // step applied, so a scaled divider would thicken relative to the boxes it joins.
    return { content.getX(), effectsStrip->getY() - 1, content.getWidth(), 1 };
}

void OvertoneComponent::paintOverChildren (juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colors = ColorManager::getInstance();

    const auto divider = getRowDividerBounds();

    if (! divider.isEmpty())
    {
        g.setColour(colors.get(factory.getStateColorConfig(config.getDividerKey()).getBase()));
        g.fillRect(divider);
    }

    const auto arrow = getExitArrowBounds();

    if (arrow.isEmpty())
        return;

    g.setColour(colors.get(factory.getStateColorConfig(config.getArrowKey()).getBase()));

    const float step = scaleStep();

    const float centreX = (float) arrow.getCentreX();
    const float top = (float) arrow.getY();
    const float length = std::round((float) config.getArrowLength() * step);

    // Read back off the rectangle rather than scaled a second time from the config. The two would
    // agree at every step the ladder can reach, and would stop agreeing the moment the rectangle
    // grew a floor or a clamp the painting did not copy -- which it already has one of.
    const float spread = (float) arrow.getWidth() * 0.5f;

    // One stem and two head strokes rather than a filled triangle, so the arrow is the same kind of
    // mark as the chain strip's flow: the strip strokes its arrowheads too, and a filled head here
    // would read as a different vocabulary at the one place the two meet.
    juce::Path path;

    path.startNewSubPath(centreX, (float) arrow.getBottom());
    path.lineTo(centreX, top);

    path.startNewSubPath(centreX, top);
    path.lineTo(centreX - spread, top + length);
    path.startNewSubPath(centreX, top);
    path.lineTo(centreX + spread, top + length);

    g.strokePath(path, juce::PathStrokeType(config.getArrowThickness() * step,
                                            juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();

    // Keep our content clear of the header strip the base class draws into.
    bounds.removeFromTop(getContentTop());

    // Divide-then-multiply, not (height * numerator) / denominator: the two differ by up to a pixel
    // under integer truncation, and this is the form the layout was authored and eyeballed against.
    auto top = bounds.removeFromTop((bounds.getHeight() / config.getTopRowDenominator()) * config.getTopRowNumerator());

    // No widths are computed here on purpose. The tuning panel and the output section each
    // declare a fixed width and a flexible height, so they keep their width and stretch to fill
    // the row's cross axis; HarmonicEditor and waveformDisplay declare no fixed axis and split
    // whatever remains evenly, which is layoutRow()'s only distribution -- no per-child weighting
    // mechanism exists yet.
    layoutRow({ tuningPanel.get(), harmonicEditor.get(), waveformDisplay.get(), outputSection.get() }, top);

    // Whatever the top row did not take, handed over whole rather than measured. The strip flexes
    // on both axes and derives its six slots from the width it is given, so stating a height here
    // would put two owners on the same space -- and the leftover is what the 3/5 split above
    // already decided.
    effectsStrip->setBounds(bounds);

    // Base layout (header bounds + child-visibility pass) must run AFTER our children
    // are positioned, otherwise updateChildVisibility() hides them (they'd be at y=0).
    PanelComponent::resized();
}

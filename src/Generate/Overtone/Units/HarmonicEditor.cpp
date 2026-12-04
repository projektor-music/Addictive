/*
  ==============================================================================

    HarmonicEditor.cpp
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicEditor.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/PluginClipboard.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h"
#include "Graphics/Navigation/Navigable.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================
namespace
{
    using Operation = HarmonicBankOperations::Operation;

    const juce::String typeValueId { "type" };
    const juce::String drawModeId  { "draw" };
    const juce::String copyId      { "copy" };
    const juce::String pasteId     { "paste" };

    /** One operation's row: the folder it sits in, its label in each bank, and whether choosing it keeps the menu open. */
    struct OperationRow
    {
        Operation operation;
        const char* id;
        const char* folder;
        const char* volumeLabel;
        const char* phaseLabel;
        bool keepOpen;
    };

    // Randomizing keeps the menu open, so a roll that did not land can be rolled again at once.
    const OperationRow operationRows[] = {
        { Operation::ClearAll,            "clear.all",       "Clear",     "All",                  "All",           false },
        { Operation::ClearLower,          "clear.lower",     "Clear",     "Lower",                "Lower",         false },
        { Operation::ClearHigher,         "clear.higher",    "Clear",     "Higher",               "Higher",        false },
        { Operation::Saw,                 "shape.saw",       "Shape",     "Saw",                  "Saw series",    false },
        { Operation::Square,              "shape.square",    "Shape",     "Square",               "Square series", false },
        { Operation::RandomGaps,          "shape.gaps",      "Shape",     "Random gaps",          "Random gaps",   true  },
        { Operation::ProgressiveFade,     "shape.fade",      "Shape",     "Progressive fade",     "",              false },
        { Operation::RandomizeAll,        "random.all",      "Randomize", "All",                  "All",           true  },
        { Operation::RandomizeLower,      "random.lower",    "Randomize", "Lower",                "Lower",         true  },
        { Operation::RandomizeHigher,     "random.higher",   "Randomize", "Higher",               "Higher",        true  },
        { Operation::RandomizeSawAll,     "random.sawall",   "Randomize", "All (saw skewed)",     "",              true  },
        { Operation::RandomizeSawLower,   "random.sawlower", "Randomize", "Lower (saw skewed)",   "",              true  },
        { Operation::RandomizeSawHigher,  "random.sawhigher","Randomize", "Higher (saw skewed)",  "",              true  },
        { Operation::RandomizeRandomBins, "random.bins",     "Randomize", "",                     "Random bins",   true  },
        { Operation::OctaveUp,            "move.up",         "Transform", "Shift octave up",      "Shift octave up",   false },
        { Operation::OctaveDown,          "move.down",       "Transform", "Shift octave down",    "Shift octave down", false },
        { Operation::Repeat,              "move.repeat",     "Transform", "Repeat bins",          "Repeat bins",       false },
        { Operation::ExcludeEven,         "move.even",       "Transform", "Exclude even",         "Exclude even",      false },
        { Operation::ExcludeOdd,          "move.odd",        "Transform", "Exclude odd",          "Exclude odd",       false },
    };

    const char* const operationFolders[] = { "Clear", "Shape", "Randomize", "Transform" };
}

//==============================================================================

HarmonicEditor::HarmonicEditor(const ConfigKeys::HarmonicEditorType key,
                               DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                               const int generator)
    : config(ConfigFactory::getInstance().getHarmonicEditorConfig(key)),
      domainState(domainState), watcher(watcher),
      harmonicSliderWidth(config.getZoomDefault())
{
    ManualAnchor::set(*this, ManualAnchors::harmonicEditor);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);
    setTitle("Harmonics");

    volumeHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicVolumeID));
    phaseHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicPhaseID));
    jassert(volumeHandle.isValid() && phaseHandle.isValid());

    harmonic_border_panel  = std::make_unique<PanelComponent>(ConfigKeys::HarmonicBorderPanel);
    harmonic_viewport      = std::make_unique<ViewportHorizontalComponent>(ConfigKeys::HarmonicViewportHorizontal);
    harmonic_content_panel = std::make_unique<PanelComponent>(ConfigKeys::HarmonicContentPanel);

    createControls();

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, an editor
    // reopened over an edited patch would come up showing the saw it opened on.
    refreshBarsFromState();

    // One watch per array rather than one per bar: an entry's version counter moves for any element,
    // so 512 watches would be 512 reads of the same number and 512 identical callbacks. Two watches
    // rather than one, because the two entries carry separate counters -- which is what keeps a
    // phase edit from walking the volume bank.
    //
    // Divisor 4, the same rate the output module's toggles use -- what it costs is latency between
    // an outside write and the bank redrawing, and a full-bank refresh already runs at drag rate.
    watcher.watch(this, volumeHandle, 4, [this] { refreshVolumeBarsFromState(); });
    watcher.watch(this, phaseHandle, 4, [this] { refreshPhaseBarsFromState(); });

    binMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(ConfigKeys::HarmonicEditorMenuDropdown));
    binMenu->onDismiss = [this] { binMenu->hide(); };

    // Nested events too, so a stroke that starts on a harmonic number still reaches the gesture.
    harmonic_content_panel->addMouseListener(&drawGesture, true);
}

HarmonicEditor::~HarmonicEditor()
{
    harmonic_content_panel->removeMouseListener(&drawGesture);

    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so a
    // watch left registered would call into a destroyed object on the next tick. Both watches go in
    // one call, which is what keying them by owner is for.
    watcher.unwatchAll(this);
}

void HarmonicEditor::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(ColorManager::Background_2));
}

void HarmonicEditor::paintOverChildren(juce::Graphics& g)
{
    const auto scrim = getScrimBounds();

    if (scrim.isEmpty())
        return;

    const auto& colour = ConfigFactory::getInstance().getStateColorConfig(config.getScrimKey());

    g.setColour(ColorManager::getInstance().get(colour.getBase()).withAlpha(config.getScrimOpacity()));
    g.fillRect(scrim);
}

void HarmonicEditor::setHarmonicCount(const int count)
{
    const int clamped = juce::jlimit(1, Constants::harmonicAmount, count);

    // The early return is the contract, not an optimisation: the owner polls this and calls it on
    // every tick whether the parameter moved or not.
    if (clamped == harmonicCount)
        return;

    harmonicCount = clamped;
    applyHarmonicCountToBars();
    repaint();
}

void HarmonicEditor::applyHarmonicCountToBars()
{
    for (int i = 0; i < Constants::harmonicAmount; ++i)
    {
        const bool sounding = i < harmonicCount;

        for (auto* bar : { harmonic_volumes[i].get(), harmonic_phases[i].get() })
        {
            bar->setEnabled(sounding);

            // setEnabled() alone would not do it: JUCE delivers mouse events to a disabled
            // component and only juce::Slider's OWN handlers check isEnabled(), while these bars
            // override mouseDown() and mouseDrag() without that guard -- so both the drag and the
            // typed-entry popup would still fire under the scrim. Draw mode takes every bar out as
            // well, so its strokes land on the content panel the draw gesture listens to.
            const bool takesInput = sounding && ! drawMode;
            bar->setInterceptsMouseClicks(takesInput, takesInput);
        }
    }
}

juce::Rectangle<int> HarmonicEditor::getScrimBounds() const
{
    if (harmonicCount >= Constants::harmonicAmount || harmonic_viewport == nullptr)
        return {};

    // The viewport's visible band, in this component's coordinates rather than the panel's. It is
    // the scrim's ceiling in both axes: the control bar below it, the border panel's outline around
    // it and the viewport's own scrollbar are all chrome, and the count truncates none of them.
    //
    // getMaximumVisible*() rather than the viewport's bounds is what leaves the scrollbar alone --
    // it sits inside those bounds, so a band taken from them washes it too.
    const auto visible = harmonic_viewport->getLocalBounds()
                             .withWidth(harmonic_viewport->getMaximumVisibleWidth())
                             .withHeight(harmonic_viewport->getMaximumVisibleHeight());

    const auto band = getLocalArea(harmonic_viewport.get(), visible);

    // The boundary is a bar edge by construction -- every bar starts at a whole multiple of the
    // column width -- and stays one after the scroll offset, which shifts every bar alike.
    const int boundary = band.getX()
                       + harmonicCount * harmonicSliderWidth
                       - harmonic_viewport->getViewPositionX();

    // withLeft() clamps the width at zero, so a boundary past the right edge yields an empty
    // rectangle rather than a negative one.
    return band.withLeft(juce::jmax(band.getX(), boundary));
}

float HarmonicEditor::harmonicLabelFontHeight(juce::Label& label) const
{
    // Derived from the strip the text is drawn into, never from the column width. The old
    // mechanism multiplied the column width by a constant while the strip's height stayed fixed, so
    // the two scaled independently and the text inevitably grew out of its box near maximum zoom.
    // Sizing from the box makes overflow impossible rather than merely unlikely, which is why the
    // zoom range did not have to be narrowed to fix this.
    //
    // The trade is that labels no longer grow as you zoom in: the box does not grow vertically, so
    // neither does the text. Below `textWidthThreshold` they are hidden outright, not shrunk.
    const int boxHeight = layout.labelHeight + layout.harmonicLabelInflation * 2;
    const int textAreaHeight = boxHeight - getLookAndFeel().getLabelBorderSize(label).getTopAndBottom();

    // Height only, never measured width -- the same rule BaseComponent::resolveTextHeight() states:
    // fitting to width would resize a label as its own number gained a digit.
    return static_cast<float>(juce::jmin(layout.labelHeight, textAreaHeight));
}

int HarmonicEditor::controlLabelWidth(const juce::String& text) const
{
    return (int) std::ceil(juce::GlyphArrangement::getStringWidth(controlLabelFont(), text));
}

int HarmonicEditor::colonCentreOffset() const
{
    const auto font = controlLabelFont();

    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(font, ":", 0.0f, 0.0f);

    // A vertically centred line puts its baseline (ascent - descent) / 2 below the box centre, and the
    // colon's own centre sits that far plus its bounding-box centre from it, so this undoes both.
    return juce::roundToInt((font.getDescent() - font.getAscent()) * 0.5f
                            - glyphs.getBoundingBox(0, -1, true).getCentreY());
}

juce::Font HarmonicEditor::controlLabelFont() const
{
    const auto& labelConfig = ConfigFactory::getInstance().getTextLabelStaticConfig(ConfigKeys::HarmonicControlTextLabelStatic);
    return FontManager::getInstance().get(labelConfig.getFont()).withHeight((float) labelConfig.getTextHeight());
}

void HarmonicEditor::resized()
{
    auto bounds = getLocalBounds();

    // 1. The border panel frames the whole widget, control bar included, so it takes the full
    //    bounds before anything is sliced off them. The control widgets are siblings added after
    //    it in createControls(), so they paint over its background rather than being hidden by it.
    harmonic_border_panel->setBounds(bounds);

    // 2. Slice control bar and gap off the bottom. The inset comes off first so the bar sits clear
    //    of the border panel's bottom outline rather than running into it; controlGap then keeps it
    //    clear of the viewport above.
    bounds.removeFromBottom(layout.controlBarInset);
    // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
    auto controlBar = bounds.removeFromBottom(layout.controlBarHeight);
    bounds.removeFromBottom(layout.controlGap);

    // Same inset on the left and right, so the row is framed evenly on three sides.
    controlBar.reduce(layout.controlBarInset, 0);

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
            // Clipped to the panel, so the first and last labels' inflation never reaches past its edges.
            harmonic_labels[i]->setBounds(juce::Rectangle<int>(x - layout.harmonicLabelInflation,
                                                               layout.contentPadding + heightSlider - layout.harmonicLabelInflation,
                                                               harmonicSliderWidth + layout.harmonicLabelInflation * 2,
                                                               layout.labelHeight + layout.harmonicLabelInflation * 2)
                                              .getIntersection(harmonic_content_panel->getLocalBounds()));
            harmonic_labels[i]->setVisible(true);
        }
        else
        {
            harmonic_labels[i]->setBounds(x, layout.contentPadding + heightSlider, 0, 0);
            harmonic_labels[i]->setVisible(false);
        }
        harmonic_labels[i]->setFont(juce::Font(juce::FontOptions(harmonicLabelFontHeight(*harmonic_labels[i]))));
    }

    // Half the bar each, because there are exactly two zones -- less the one gap that separates
    // them. This used to divide by 4 while only ever slicing two zones off, silently abandoning the
    // right-hand half of the bar.
    const int controlWidth = (controlBar.getWidth() - layout.controlElementGap) / 2;

    // Each zone is [label][gap][slider], and a gap sits between the two zones, so all four elements
    // are separated by the same amount as they are from the bar's own edges.
    // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
    auto zoomZone = controlBar.removeFromLeft(controlWidth);
    controlBar.removeFromLeft(layout.controlElementGap);
    zoomLabel->setBounds(zoomZone.removeFromLeft(controlLabelWidth(zoomLabel->getText())).translated(0, colonCentreOffset()));
    zoomZone.removeFromLeft(layout.controlElementGap);
    zoomSlider->setBounds(zoomZone);

    // The remainder rather than another removeFromLeft, so integer division above can't leave a
    // stray column unused at the right edge.
    auto slopeZone = controlBar;
    slopeLabel->setBounds(slopeZone.removeFromLeft(controlLabelWidth(slopeLabel->getText())).translated(0, colonCentreOffset()));
    slopeZone.removeFromLeft(layout.controlElementGap);
    slopeSlider->setBounds(slopeZone);
}

void HarmonicEditor::createControls()
{
    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        harmonic_volumes[i] = std::make_unique<BoxSliderVerticalComponent>(ConfigKeys::HarmonicBoxSliderVertical);
        // Neither the value nor the reset target is seeded here: refreshVolumeBarsFromState() sets
        // both from storage once the bank exists, which is the only place that can also apply the
        // slope. Seeding a raw default here would be a second, sloped-wrong answer for one frame.
        harmonic_volumes[i]->setScrollWheelEnabled(false);
        harmonic_volumes[i]->setVisible(true);
        harmonic_volumes[i]->getProperties().set("HarmonicIndex", i);

        // Published for typed entry only -- the popup reads and writes this value directly, while
        // the drag path below keeps going through the slope conversion. That asymmetry is
        // deliberate: the popup always works in STORAGE space, so a typed number means one thing no
        // matter where the slope control sits. At slope 1 the bar's height and the popup's number
        // therefore disagree, which is exactly when the popup is most useful.
        //
        // The display name is built by DomainStateConfigs rather than here, so the "partials count
        // from one, elements count from zero" rule the retired parameters carried lives in one place
        // and can be asserted without a UI.
        harmonic_volume_editables[i] = std::make_unique<DomainStateEditableParameter>(
            domainState, watcher, volumeHandle, i, DomainStateConfigs::harmonicVolumeDisplayName(i),
            ParameterFormats::Unit::Normalised, DomainStateConfigs::harmonicVolumeDecimals);
        harmonic_volumes[i]->setEditableParameter(harmonic_volume_editables[i].get());
        harmonic_volumes[i]->onContextMenu = [this, i]
            {
                const auto& bar = *harmonic_volumes[i];
                const auto point = Navigable::isKeyboardActivationInProgress() ? bar.getLocalBounds().getCentre()
                                                                               : bar.getMouseXYRelative();
                openBinMenu(Bank::Volume, i, getLocalPoint(&bar, point));
            };

        harmonic_volumes[i]->onDragStart = [this]
            {
                harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
                refreshSuspended = true;
            };
        harmonic_volumes[i]->onDragEnd   = [this]
            {
                harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);
                refreshSuspended = false;

                // Both banks, and in one go: every refresh the drag suppressed said the same thing.
                refreshBarsFromState();
            };

        harmonic_volumes[i]->onValueChange = [this, i]()
            {
                // Holding Ctrl disables the 0.5 (standard-series) snap so the user can edit
                // finely right around it. Polled live so it tracks the key mid-drag.
                const bool snapToHalf = ! juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();

                const auto raw = static_cast<float>(harmonic_volumes[i]->getValue());
                const float deSloped = HarmonicEditor::calculateInverseSlopedSliderValue(raw, i, static_cast<float>(slopeSlider->getValue()),
                                                                                          config.getSnapAmount(), snapToHalf);

                // set() is the only write path, here and everywhere. No gesture brackets it: domain
                // state has no host to record one, which is exactly why these values live here.
                domainState.set(volumeHandle, i, deSloped);

                // 0.5f is the snap target rather than a configured value: at slope 1.0 the display
                // is relative to the standard series, so the midpoint is "no deviation from it".
                const float snap = config.getSnapAmount();
                if (snapToHalf && raw > (0.5f - snap) && raw < (0.5f + snap) && slopeSlider->getValue() == 1.0)
                    harmonic_volumes[i]->setValue(0.5f, juce::dontSendNotification);
            };

        harmonic_phases[i] = std::make_unique<BoxSliderVerticalComponent>(ConfigKeys::HarmonicBoxSliderVertical);
        // The reset target is authored here rather than left to the refresh, unlike volume's: phase
        // is untransformed, so its target does not move with the slope and there is nothing for a
        // later pass to recompute. The displayed value still comes from storage.
        harmonic_phases[i]->setDoubleClickReturnValue(true, DomainStateConfigs::harmonicPhaseDefault(i));
        harmonic_phases[i]->setScrollWheelEnabled(false);
        harmonic_phases[i]->setVisible(true);

        // Phase needs no special handling: it is untransformed, so display space and storage space
        // already coincide. Wired through the same call as volume so the two bars stay one kind of
        // thing rather than two.
        harmonic_phase_editables[i] = std::make_unique<DomainStateEditableParameter>(
            domainState, watcher, phaseHandle, i, DomainStateConfigs::harmonicPhaseDisplayName(i),
            ParameterFormats::Unit::Normalised, DomainStateConfigs::harmonicPhaseDecimals);
        harmonic_phases[i]->setEditableParameter(harmonic_phase_editables[i].get());
        harmonic_phases[i]->onContextMenu = [this, i]
            {
                const auto& bar = *harmonic_phases[i];
                const auto point = Navigable::isKeyboardActivationInProgress() ? bar.getLocalBounds().getCentre()
                                                                               : bar.getMouseXYRelative();
                openBinMenu(Bank::Phase, i, getLocalPoint(&bar, point));
            };

        harmonic_phases[i]->onDragStart = [this]
            {
                harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
                refreshSuspended = true;
            };
        harmonic_phases[i]->onDragEnd   = [this]
            {
                harmonic_viewport->setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::all);
                refreshSuspended = false;

                // Both banks, since the guard suspended both.
                refreshBarsFromState();
            };

        harmonic_phases[i]->onValueChange = [this, i]()
            {
                // set() is the only write path, and no gesture brackets it: domain state has no host
                // to record one. No conversion either -- the number on screen is the number stored.
                domainState.set(phaseHandle, i, static_cast<float>(harmonic_phases[i]->getValue()));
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

    zoomLabel = std::make_unique<TextLabelStaticComponent>(ConfigKeys::HarmonicControlTextLabelStatic, "Zoom:");
    zoomLabel->setInterceptsMouseClicks(false, false);
    addAndMakeVisible(zoomLabel.get());

    zoomSlider = std::make_unique<BoxSliderHorizontalComponent>(ConfigKeys::ControlBoxSliderHorizontal);
    ManualAnchor::set(*zoomSlider, ManualAnchors::harmonicEditorZoom);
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

    slopeLabel = std::make_unique<TextLabelStaticComponent>(ConfigKeys::HarmonicControlTextLabelStatic, "Slope:");
    slopeLabel->setInterceptsMouseClicks(false, false);
    addAndMakeVisible(slopeLabel.get());

    slopeSlider = std::make_unique<BoxSliderHorizontalComponent>(ConfigKeys::ControlBoxSliderHorizontal);
    ManualAnchor::set(*slopeSlider, ManualAnchors::harmonicEditorSlope);
    // The 0.0..1.0 domain is not configured: calculateSlopedSliderValue() is defined on a 0..1
    // slopeAmount and its midpoint snap fires only at exactly 1.0, so any other bound would put
    // the transform outside its own domain and silently disable the snap.
    slopeSlider->setRange(0.0, 1.0, config.getSlopeStep());
    slopeSlider->setValue(config.getSlopeDefault());
    // Resetting here is not the cheap operation it looks like: onValueChange below rewrites every
    // harmonic slider's display value and its own double-click target, exactly as a drag would.
    slopeSlider->setDoubleClickReturnValue(true, config.getSlopeDefault());
    // The same operation the watch performs, and deliberately the same function: moving the slope
    // and hearing that a value changed both mean "every bar's displayed value is now wrong", and two
    // copies of that loop would be the pair that drifts.
    slopeSlider->onValueChange = [this]() { refreshVolumeBarsFromState(); };
    addAndMakeVisible(slopeSlider.get());
}

void HarmonicEditor::refreshVolumeBarsFromState()
{
    // A drag owns the bar it is on. Refreshing mid-gesture would fight it: the value the drag just
    // wrote arrives back through the watch a tick later, de-sloped and re-snapped, and would be
    // written over the position the mouse is currently holding.
    if (refreshSuspended)
        return;

    const double slope = slopeSlider->getValue();
    const float snapAmount = config.getSnapAmount();

    // Read once for the whole bank rather than per bar: 512 identical modifier queries would answer
    // the same, and a key released partway through the loop would split the bank between two rules.
    const bool snapToHalf = ! juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();

    for (int i = 0; i < Constants::harmonicAmount; ++i)
    {
        // The double-click reset value is in slider (display) space, so it must track the slope --
        // otherwise resetting under a non-zero slope jumps to the slope=0 position instead of the
        // standard series at the current slope.
        harmonic_volumes[i]->setDoubleClickReturnValue(true, juce::jlimit(0.0f, 1.0f,
            calculateSlopedSliderValue(DomainStateConfigs::harmonicVolumeDefault(i), i, slope, snapAmount)));

        const double sloped = juce::jlimit(0.0f, 1.0f,
            calculateSlopedSliderValue(domainState.get(volumeHandle, i), i, slope, snapAmount, snapToHalf));

        harmonic_volumes[i]->setValue(sloped, juce::dontSendNotification);
        harmonic_volumes[i]->repaint();
    }
}

void HarmonicEditor::refreshPhaseBarsFromState()
{
    if (refreshSuspended)
        return;

    // No slope, no snap, no reset target to recompute: phase is stored exactly as it is displayed,
    // which is why this is four lines where its volume counterpart is twenty.
    for (int i = 0; i < Constants::harmonicAmount; ++i)
    {
        harmonic_phases[i]->setValue(domainState.get(phaseHandle, i), juce::dontSendNotification);
        harmonic_phases[i]->repaint();
    }
}

void HarmonicEditor::refreshBarsFromState()
{
    refreshVolumeBarsFromState();
    refreshPhaseBarsFromState();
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
    // Inset by the border panel's own outline, read from the panel rather than restated as a literal:
    // this is a stroke-derived measurement, so it must track whatever the outline is rather than be
    // authored beside it. Restyling the panel's outline now moves the viewport with it.
    harmonic_viewport->setBounds(viewportArea.reduced(harmonic_border_panel->getOutlineWidth()));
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
    const double defaultValue = (double) DomainStateConfigs::standardSeriesGain / (harmonicIndex + 1);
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
    const double defaultValue = (double) DomainStateConfigs::standardSeriesGain / (harmonicIndex + 1);
    const double pivot = (1.0 - slopeAmount) * defaultValue + slopeAmount * 0.5;
    double tmp = sliderValue;

    if (snapToHalf && tmp > (0.5f - snapAmount) && tmp < (0.5f + snapAmount) && slopeAmount == 1.0)
        tmp = 0.5;

    const double result = (tmp < pivot)
        ? (defaultValue / pivot) * tmp
        : defaultValue + ((1.0 - defaultValue) / (1.0 - pivot)) * (tmp - pivot);

    return static_cast<float>(result);
}

//==============================================================================
void HarmonicEditor::setDrawMode(const bool shouldDraw)
{
    if (drawMode == shouldDraw)
        return;

    drawMode = shouldDraw;
    drawBank.reset();
    applyHarmonicCountToBars();

    // A stroke must paint rather than scroll the bank, so the viewport stops panning on a drag while
    // draw mode is on.
    harmonic_viewport->setScrollOnDragMode(drawMode ? juce::Viewport::ScrollOnDragMode::never
                                                    : juce::Viewport::ScrollOnDragMode::all);
    harmonic_content_panel->setMouseCursor(drawMode ? juce::MouseCursor::CrosshairCursor
                                                    : juce::MouseCursor::NormalCursor);
}

void HarmonicEditor::openBinMenu(const Bank bank, const int index, const juce::Point<int> point)
{
    if (binMenu->isShowing())
        binMenu->hide();

    std::vector<MenuNode> nodes;
    nodes.push_back({ "Type value...", typeValueId, {} });

    MenuNode draw { "Draw mode", drawModeId, {} };
    draw.checked = drawMode;
    nodes.push_back(draw);

    nodes.push_back({ "Copy", copyId, {} });

    MenuNode paste { "Paste", pasteId, {} };
    paste.enabled = PluginClipboard::getInstance().holds(clipboardKind(bank));
    nodes.push_back(paste);

    for (const auto* folder : operationFolders)
    {
        MenuNode folderNode { folder, {}, {} };

        for (const auto& row : operationRows)
        {
            if (juce::String(row.folder) != folder || ! HarmonicBankOperations::isOffered(row.operation, bank))
                continue;

            MenuNode leaf { bank == Bank::Volume ? row.volumeLabel : row.phaseLabel, row.id, {} };
            leaf.keepOpenOnSelect = row.keepOpen;
            folderNode.children.push_back(leaf);
        }

        nodes.push_back(folderNode);
    }

    binMenu->setNodes(nodes, [this, bank, index](const juce::String& id, const bool keepOpen)
    {
        if (! keepOpen)
            binMenu->hide();

        handleBinMenuChoice(id, bank, index);
    });

    if (binMenu->showAt(*this, point) && Navigable::isKeyboardActivationInProgress())
        binMenu->beginKeyboardNavigation();
}

void HarmonicEditor::handleBinMenuChoice(const juce::String& id, const Bank bank, const int index)
{
    if (id == typeValueId)
    {
        barAt(bank, index).raiseParameterPopup();
        return;
    }

    if (id == drawModeId)
    {
        setDrawMode(! drawMode);
        return;
    }

    if (id == copyId)
    {
        copyBank(bank);
        return;
    }

    if (id == pasteId)
    {
        pasteBank(bank);
        return;
    }

    for (const auto& row : operationRows)
    {
        if (id == row.id)
        {
            applyBankOperation(row.operation, bank, index);
            return;
        }
    }
}

void HarmonicEditor::applyBankOperation(const HarmonicBankOperations::Operation operation, const Bank bank,
                                        const int index)
{
    auto values = readBank(bank);

    // Repeat copies what the user sees, so at a non-zero slope the pattern is repeated relative to
    // the saw series rather than as raw gains; every other operation works on stored values.
    const bool inDisplaySpace = operation == Operation::Repeat && bank == Bank::Volume;
    const double slope = slopeSlider->getValue();
    const float snapAmount = config.getSnapAmount();

    if (inDisplaySpace)
        for (int i = 0; i < Constants::harmonicAmount; ++i)
            values[(size_t) i] = calculateSlopedSliderValue(values[(size_t) i], i, slope, snapAmount, false);

    HarmonicBankOperations::apply(operation, bank, values, index, harmonicCount, random);

    if (inDisplaySpace)
        for (int i = 0; i < Constants::harmonicAmount; ++i)
            values[(size_t) i] = juce::jlimit(0.0f, 1.0f,
                calculateInverseSlopedSliderValue(values[(size_t) i], i, slope, snapAmount, false));

    writeBank(bank, values);
}

void HarmonicEditor::copyBank(const Bank bank)
{
    const auto values = readBank(bank);

    juce::Array<juce::var> list;
    for (const float value : values)
        list.add(value);

    juce::ValueTree tree(clipboardKind(bank));
    tree.setProperty("values", list, nullptr);
    PluginClipboard::getInstance().set(tree);
}

void HarmonicEditor::pasteBank(const Bank bank)
{
    const auto tree = PluginClipboard::getInstance().get(clipboardKind(bank));
    const auto* list = tree.getProperty("values").getArray();

    if (list == nullptr)
        return;

    auto values = readBank(bank);

    for (int i = 0; i < juce::jmin(list->size(), Constants::harmonicAmount); ++i)
        values[(size_t) i] = juce::jlimit(0.0f, 1.0f, (float) (*list)[i]);

    writeBank(bank, values);
}

HarmonicBankOperations::Values HarmonicEditor::readBank(const Bank bank) const
{
    const auto handle = bank == Bank::Volume ? volumeHandle : phaseHandle;

    HarmonicBankOperations::Values values {};
    for (int i = 0; i < Constants::harmonicAmount; ++i)
        values[(size_t) i] = domainState.get(handle, i);

    return values;
}

void HarmonicEditor::writeBank(const Bank bank, const HarmonicBankOperations::Values& values)
{
    const auto handle = bank == Bank::Volume ? volumeHandle : phaseHandle;

    for (int i = 0; i < Constants::harmonicAmount; ++i)
        domainState.set(handle, i, values[(size_t) i]);
}

juce::Identifier HarmonicEditor::clipboardKind(const Bank bank)
{
    static const juce::Identifier volumeKind { "HarmonicVolumeBank" };
    static const juce::Identifier phaseKind { "HarmonicPhaseBank" };
    return bank == Bank::Volume ? volumeKind : phaseKind;
}

BoxSliderVerticalComponent& HarmonicEditor::barAt(const Bank bank, const int index) const
{
    const int clamped = juce::jlimit(0, Constants::harmonicAmount - 1, index);
    return bank == Bank::Volume ? *harmonic_volumes[clamped] : *harmonic_phases[clamped];
}

std::optional<HarmonicEditor::Bank> HarmonicEditor::bankAt(const int y) const
{
    if (y < harmonic_volumes[0]->getBottom())
        return Bank::Volume;

    if (y >= harmonic_phases[0]->getY())
        return Bank::Phase;

    return std::nullopt;
}

int HarmonicEditor::indexAt(const int x) const
{
    return juce::jlimit(0, Constants::harmonicAmount - 1, x / juce::jmax(1, harmonicSliderWidth));
}

float HarmonicEditor::displayValueAt(const Bank bank, const int y) const
{
    const auto& bar = barAt(bank, 0);
    const float proportion = 1.0f - (float) (y - bar.getY()) / (float) juce::jmax(1, bar.getHeight());
    return juce::jlimit(0.0f, 1.0f, proportion);
}

void HarmonicEditor::drawBar(const Bank bank, const int index, const float displayValue)
{
    if (index >= harmonicCount)
        return;

    auto& bar = barAt(bank, index);
    bar.setValue(displayValue, juce::dontSendNotification);
    bar.repaint();

    if (bank == Bank::Volume)
    {
        const bool snapToHalf = ! juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
        domainState.set(volumeHandle, index,
                        calculateInverseSlopedSliderValue(displayValue, index, slopeSlider->getValue(),
                                                          config.getSnapAmount(), snapToHalf));
    }
    else
    {
        domainState.set(phaseHandle, index, displayValue);
    }
}

void HarmonicEditor::drawTo(const juce::Point<int> contentPoint)
{
    if (! drawBank.has_value())
        return;

    const int index = indexAt(contentPoint.x);
    const float value = displayValueAt(*drawBank, contentPoint.y);

    // Every bar between the last painted one and this one gets the straight line between the two
    // values, so a fast stroke leaves no unpainted bars behind it.
    const int steps = std::abs(index - lastDrawIndex);
    const int direction = index >= lastDrawIndex ? 1 : -1;

    for (int step = 1; step <= steps; ++step)
    {
        const float t = (float) step / (float) steps;
        drawBar(*drawBank, lastDrawIndex + step * direction, lastDrawValue + (value - lastDrawValue) * t);
    }

    if (steps == 0)
        drawBar(*drawBank, index, value);

    lastDrawIndex = index;
    lastDrawValue = value;
}

void HarmonicEditor::DrawGesture::mouseDown(const juce::MouseEvent& event)
{
    if (! owner.drawMode)
        return;

    const auto point = event.getEventRelativeTo(owner.harmonic_content_panel.get()).getPosition();
    const auto bank = owner.bankAt(point.y);

    if (! bank.has_value())
        return;

    if (event.mods.isPopupMenu())
    {
        owner.openBinMenu(*bank, owner.indexAt(point.x),
                          owner.getLocalPoint(owner.harmonic_content_panel.get(), point));
        return;
    }

    // Suspended for the stroke, for the reason a bar drag suspends it: each painted value would come
    // back through the watch a tick later and fight the bars still being painted.
    owner.refreshSuspended = true;
    owner.drawBank = bank;
    owner.lastDrawIndex = owner.indexAt(point.x);
    owner.lastDrawValue = owner.displayValueAt(*bank, point.y);
    owner.drawBar(*bank, owner.lastDrawIndex, owner.lastDrawValue);
}

void HarmonicEditor::DrawGesture::mouseDrag(const juce::MouseEvent& event)
{
    if (! owner.drawMode || event.mods.isPopupMenu())
        return;

    owner.drawTo(event.getEventRelativeTo(owner.harmonic_content_panel.get()).getPosition());
}

void HarmonicEditor::DrawGesture::mouseUp(const juce::MouseEvent&)
{
    if (! owner.drawBank.has_value())
        return;

    owner.drawBank.reset();
    owner.refreshSuspended = false;
    owner.refreshBarsFromState();
}

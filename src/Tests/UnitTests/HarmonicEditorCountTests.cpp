/*
  ==============================================================================

    HarmonicEditorCountTests.cpp
    Created: 11 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>
#include <vector>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the truncation scrim: the wash the editor draws over the harmonics the count silences.

    **A washed bar takes no input**, which is the half a baseline cannot see: the wash and the
    input path have to agree, and a bar that still accepted a drag under a "not sounding" wash was
    the first thing the manual pass found. Hiding the bars was rejected for a different reason --
    it changes the scroll range, so lowering the count yanks the view to an unrelated part of the
    series.

    **The scrim covers the viewport's visible band and not its scrollbar**, which is the other
    thing that pass found. The scrollbar is chrome; the count truncates the spectrum, not the way
    it is scrolled through. It is asserted against the scrollbar's own bounds rather than against a
    recomputed inset.

    Geometry is asserted through getScrimBounds() rather than by rendering, and every edge is
    compared against a BAR's own bounds rather than against a recomputed formula -- a wash cutting
    a bar in half is the visible symptom of a half-right derivation, and a test that re-derived the
    editor's own arithmetic would reproduce the error rather than catch it.

    Bars are found by the "HarmonicIndex" property the editor stamps on each volume bar, which is
    the only identity they carry: the editor vends no accessor for them, and they sit three levels
    down inside the viewport's scrolled content.
*/
class HarmonicEditorCountTests : public juce::UnitTest
{
public:
    HarmonicEditorCountTests() : juce::UnitTest("HarmonicEditorCount", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        // One watcher for every case. Its timer never fires here -- a unit-test host runs no
        // message loop -- and nothing below asserts a poll; the editor needs somewhere to register.
        DomainStateWatcher watcher { processor.getDomainStateRegistry() };

        beginTest("the scrim is empty at the full count");
        {
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            expectEquals(editor.getHarmonicCount(), Constants::harmonicAmount,
                         "an editor that has not been told a count must assume every harmonic sounds");
            expect(editor.getScrimBounds().isEmpty(), "the default state must draw nothing");

            editor.setHarmonicCount(Constants::harmonicAmount);
            expect(editor.getScrimBounds().isEmpty(), "the full count must still draw nothing");
        }

        beginTest("the scrim covers exactly the bars above the count");
        {
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            editor.setHarmonicCount(12);

            const auto scrim = editor.getScrimBounds();
            const auto band = bandOf(editor);

            expect(! scrim.isEmpty(), "a truncated count must draw something");

            auto* firstTruncated = barFor(editor, 12);
            expect(firstTruncated != nullptr, "harmonic 12's bar was not found");

            if (firstTruncated == nullptr)
                return;

            expectEquals(scrim.getX(), editor.getLocalPoint(firstTruncated, juce::Point<int>()).x,
                         "the scrim does not start at the first truncated bar's own left edge");
            expectEquals(scrim.getRight(), band.getRight(), "the scrim stops short of the content's right edge");
            expectEquals(scrim.getY(), band.getY(), "the scrim does not cover the volume row");

            // Against the scrollbar's own bounds, not against a recomputed inset: the point is that
            // the two do not overlap, whatever thickness the scrollbar is styled at.
            const auto scrollBar = scrollBarOf(editor);

            expect(! scrollBar.isEmpty(), "the viewport's scrollbar was not found");
            expect(! scrim.intersects(scrollBar), "the scrim washed the scrollbar");
            expectEquals(scrim.getBottom(), scrollBar.getY(), "the scrim stops short of the phase row");
        }

        beginTest("the boundary lands on a bar edge, swept across counts and zoom levels");
        {
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            const auto& config = ConfigFactory::getInstance().getHarmonicEditorConfig(ConfigKeys::HarmonicEditor);

            for (const int zoom : { config.getZoomMin(), config.getZoomDefault(), config.getZoomMax() })
            {
                setZoom(editor, zoom);

                const auto band = bandOf(editor);

                for (int count = 1; count <= Constants::harmonicAmount; ++count)
                {
                    editor.setHarmonicCount(count);

                    const auto scrim = editor.getScrimBounds();

                    if (count == Constants::harmonicAmount)
                    {
                        expect(scrim.isEmpty(), "the full count drew a scrim at zoom " + juce::String(zoom));
                        continue;
                    }

                    auto* bar = barFor(editor, count);

                    if (bar == nullptr)
                    {
                        expect(false, "harmonic " + juce::String(count) + "'s bar was not found");
                        return;
                    }

                    // Clamped to the band's own left edge when the boundary has scrolled off it:
                    // everything visible is then truncated, and there is no boundary to draw.
                    const int expected = juce::jmax(band.getX(),
                                                    editor.getLocalPoint(bar, juce::Point<int>()).x);

                    if (expected >= band.getRight())
                    {
                        expect(scrim.isEmpty(),
                               "a boundary past the band drew a scrim at count " + juce::String(count));
                        continue;
                    }

                    expectEquals(scrim.getX(), expected,
                                 "the scrim cut into a bar at count " + juce::String(count)
                                     + ", zoom " + juce::String(zoom));
                }
            }
        }

        beginTest("a truncated bar takes no input, and a sounding one still does");
        {
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            editor.setHarmonicCount(4);

            auto* truncated = barFor(editor, 200);
            auto* sounding = barFor(editor, 0);

            expect(truncated != nullptr && sounding != nullptr, "a bar was not found");

            if (truncated == nullptr || sounding == nullptr)
                return;

            expect(! truncated->isEnabled(), "a truncated bar was still enabled");

            // The assertion that actually holds the behaviour: JUCE delivers mouse events to a
            // disabled component, and this bar overrides mouseDown()/mouseDrag() without
            // juce::Slider's own isEnabled() guard, so setEnabled(false) alone leaves it draggable.
            expect(! takesMouse(*truncated), "a truncated bar still took the mouse");

            // Still drawn, not hidden: hiding the bank would change the scroll range, and the wash
            // is the whole point of keeping the bars where they were.
            expect(truncated->isVisible(), "a truncated bar was hidden");

            expect(sounding->isEnabled(), "a sounding bar was disabled");
            expect(takesMouse(*sounding), "a sounding bar stopped taking the mouse");

            // Raising the count puts a bar back, so the state is not one-way.
            editor.setHarmonicCount(Constants::harmonicAmount);
            expect(truncated->isEnabled(), "raising the count did not re-enable a bar");
            expect(takesMouse(*truncated), "raising the count did not restore input");
        }

        beginTest("an out-of-range count is clamped");
        {
            // The count arrives from a host parameter, and a preset from another build is not
            // obliged to respect this build's range.
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            editor.setHarmonicCount(0);
            expectEquals(editor.getHarmonicCount(), 1, "zero did not clamp to the first harmonic");

            editor.setHarmonicCount(-100);
            expectEquals(editor.getHarmonicCount(), 1, "a negative count did not clamp");

            editor.setHarmonicCount(100000);
            expectEquals(editor.getHarmonicCount(), Constants::harmonicAmount,
                         "an oversized count did not clamp to the bank's size");
        }

        beginTest("setting the same count does not repaint");
        {
            // The poller calls this at its own rate whether the value moved or not, so a repaint
            // per tick would be a full-editor redraw 15 times a second for nothing.
            HarmonicEditor editor(ConfigKeys::HarmonicEditor, processor.getDomainStateRegistry(), watcher);
            pose(editor);

            // A cached-image stand-in is the only hook there is: Component::repaint() is not
            // virtual, and invalidate() is what it calls on the way through.
            auto* counter = new RepaintCounter();
            editor.setCachedComponentImage(counter);

            editor.setHarmonicCount(64);
            expect(counter->invalidations > 0, "a changed count did not repaint");

            const int afterChange = counter->invalidations;

            for (int tick = 0; tick < 20; ++tick)
                editor.setHarmonicCount(64);

            expectEquals(counter->invalidations, afterChange, "an unchanged count repainted anyway");
        }
    }

private:
    /** Whether `component` accepts mouse clicks at all -- JUCE reports it through out params. */
    static bool takesMouse(const juce::Component& component)
    {
        bool onSelf = false;
        bool onChildren = false;

        component.getInterceptsMouseClicks(onSelf, onChildren);

        return onSelf;
    }

    /** Counts the repaint requests reaching one component. */
    struct RepaintCounter : juce::CachedComponentImage
    {
        void paint(juce::Graphics&) override {}
        bool invalidateAll() override { ++invalidations; return false; }
        bool invalidate(const juce::Rectangle<int>&) override { ++invalidations; return false; }
        void releaseResources() override {}

        int invalidations = 0;
    };

    /**
        Sizes `editor` and makes it visible, which the repaint case needs and the rest are
        indifferent to.

        Visible because Component::repaint() short-circuits on an invisible component before it
        reaches the cached image, so an invisible editor would report zero repaints for every case
        including the ones that should repaint.
    */
    static void pose(HarmonicEditor& editor)
    {
        editor.setBounds(0, 0, 600, 300);
        editor.setVisible(true);
    }

    /**
        The viewport's whole area in `editor`'s own coordinates, scrollbar included.

        Deliberately NOT the visible band the scrim is measured against: a helper that re-applied
        getMaximumVisible*() would reproduce the implementation rather than check it, which is why
        the scrollbar case below asserts against the scrollbar's own bounds instead.
    */
    static juce::Rectangle<int> bandOf(const HarmonicEditor& editor)
    {
        auto* viewport = descendantOfType<ViewportHorizontalComponent>(editor);

        if (viewport == nullptr)
            return {};

        return editor.getLocalArea(viewport, viewport->getLocalBounds());
    }

    /** The viewport's horizontal scrollbar in `editor`'s own coordinates, or empty if it is hidden. */
    static juce::Rectangle<int> scrollBarOf(const HarmonicEditor& editor)
    {
        auto* viewport = descendantOfType<ViewportHorizontalComponent>(editor);

        if (viewport == nullptr)
            return {};

        auto& bar = viewport->getHorizontalScrollBar();

        if (! bar.isVisible())
            return {};

        return editor.getLocalArea(&bar, bar.getLocalBounds());
    }

    /** Harmonic `index`'s volume bar, found by the property the editor stamps on it. */
    static BoxSliderVerticalComponent* barFor(const juce::Component& editor, const int index)
    {
        std::vector<BoxSliderVerticalComponent*> found;
        collect(editor, found);

        for (auto* bar : found)
            if (static_cast<int>(bar->getProperties().getWithDefault("HarmonicIndex", -1)) == index)
                return bar;

        return nullptr;
    }

    /** Drives the zoom slider the way a user would, so the editor relays out through its own path. */
    static void setZoom(const juce::Component& editor, const int columnWidth)
    {
        std::vector<BoxSliderHorizontalComponent*> sliders;
        collect(editor, sliders);

        // Construction order is the only handle: zoom is built and added before slope, and neither
        // carries an identity of its own.
        if (! sliders.empty())
            sliders.front()->setValue(columnWidth, juce::sendNotificationSync);
    }

    /** The first descendant of type T, depth first, or nullptr. */
    template <typename T>
    static T* descendantOfType(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* typed = dynamic_cast<T*>(child))
                return typed;

            if (auto* deeper = descendantOfType<T>(*child))
                return deeper;
        }

        return nullptr;
    }

    /** Every descendant of type T, depth first. */
    template <typename T>
    static void collect(const juce::Component& parent, std::vector<T*>& found)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* typed = dynamic_cast<T*>(child))
                found.push_back(typed);

            collect(*child, found);
        }
    }
};

static HarmonicEditorCountTests harmonicEditorCountTests;

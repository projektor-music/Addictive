/*
  ==============================================================================

    MeasuredViewTimerTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Analysis/AudioTap.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"
#include "Core/Managers/FontManager.h"
#include "Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h"
#include "Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    One property, over both views that own a timer: **a view that is on screen is sampling the tap.**

    It is a per-property class rather than a per-system one because the failure it hunts belongs to
    neither view in particular -- both had it, identically, for the same reason -- and splitting it
    would mean writing the same reasoning twice and silently not covering the third timed view
    somebody adds.

    **This is the case that was missing while both measured views shipped permanently blank.** Their
    screenshot baselines passed the whole time, because the harness poses the tap and calls
    refreshNow() directly -- `refreshNow()`'s own doc says it exists for exactly that. So the suite
    proved the views could DRAW a frame and never once proved they would ever ASK for one. A test of
    a component's picture is not a test of what drives it.

    The defect was in juce::Component's ordering rather than in either view's logic:
    addAndMakeVisible() calls setVisible() **before** it attaches the child, so visibilityChanged()
    always fired while the view had no parent, isShowing() walked to a null parent and found no peer,
    and the timer was never started. Nothing about that is visible from reading either view alone,
    which is why the assertion below is written against the real call rather than against
    visibilityChanged().

    **A real desktop peer is what makes this testable at all.** isShowing() is false for any
    component whose top-level has no peer, so a test that merely nests components can only ever
    observe "not showing, not capturing" -- which passes with the bug present. Putting the parent on
    the desktop is what makes the two states distinguishable.

    Deliberately not covered: whether a tick actually redraws. juce's timers need a running message
    loop, and runDispatchLoopUntil() is compiled out when JUCE_MODAL_LOOPS_PERMITTED is off, which is
    the plugin build. What is reachable is whether the view is armed, and being unarmed was the bug.
*/
class MeasuredViewTimerTests : public juce::UnitTest
{
public:
    MeasuredViewTimerTests() : juce::UnitTest("Measured view timers", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AudioTap tap;
        tap.prepare(1, Constants::analysisTapCapacitySamples, 44100.0);

        beginTest("a view added to a showing parent is sampling the tap");
        {
            // Both views, one after the other, through the exact call every real caller makes.
            withDesktopParent([this](juce::Component& parent)
            {
                WaveformMeasuredViewComponent waveform(ConfigKeys::WaveformMeasuredViewComponent, sharedTap());
                parent.addAndMakeVisible(waveform);
                waveform.setBounds(0, 0, 200, 100);

                expect(waveform.isShowing(), "the harness did not manage to put the view on screen");
                expect(waveform.isCapturing(),
                       "the waveform view is on screen and not sampling -- its picture is frozen");
            });

            withDesktopParent([this](juce::Component& parent)
            {
                SpectrumMeasuredViewComponent spectrum(ConfigKeys::SpectrumMeasuredViewComponent, sharedTap());
                parent.addAndMakeVisible(spectrum);
                spectrum.setBounds(0, 0, 200, 100);

                expect(spectrum.isShowing(), "the harness did not manage to put the view on screen");
                expect(spectrum.isCapturing(),
                       "the spectrum view is on screen and not sampling -- its picture is frozen");
            });
        }

        beginTest("a view with no showing parent is not sampling");
        {
            // The other half, and the reason the timer follows visibility at all: a view nobody is
            // looking at must cost nothing. Without this, "always start the timer" would pass the
            // case above and quietly run an FFT for a block on a hidden tab.
            WaveformMeasuredViewComponent waveform(ConfigKeys::WaveformMeasuredViewComponent, tap);
            SpectrumMeasuredViewComponent spectrum(ConfigKeys::SpectrumMeasuredViewComponent, tap);

            expect(! waveform.isCapturing(), "an unparented waveform view is sampling");
            expect(! spectrum.isCapturing(), "an unparented spectrum view is sampling");

            juce::Component offScreenParent;
            offScreenParent.setSize(400, 300);
            offScreenParent.addAndMakeVisible(waveform);

            expect(! waveform.isShowing());
            expect(! waveform.isCapturing(),
                   "a view whose parent is not on screen is sampling for nobody");
        }
    }

private:
    /** The tap every view in this file reads. Prepared once; nothing here pushes to it. */
    static AudioTap& sharedTap()
    {
        static AudioTap tap;
        static bool prepared = false;

        if (! prepared)
        {
            tap.prepare(1, Constants::analysisTapCapacitySamples, 44100.0);
            prepared = true;
        }

        return tap;
    }

    /**
        Runs `body` against a parent that is genuinely on screen, and takes it down afterwards.

        A real peer rather than a nested component: isShowing() answers false for everything whose
        top-level has none, so without one this whole file could only assert the negative case.
        windowIsTemporary keeps it out of the taskbar; it is never painted or interacted with.
    */
    template <typename Body>
    static void withDesktopParent(Body&& body)
    {
        juce::Component parent;
        parent.setSize(400, 300);
        parent.addToDesktop(juce::ComponentPeer::windowIsTemporary);
        parent.setVisible(true);

        body(parent);

        parent.removeFromDesktop();
    }
};

static MeasuredViewTimerTests measuredViewTimerTests;

/*
  ==============================================================================

    SpectrumMeasuredViewComponent.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "SpectrumMeasuredViewComponent.h"

#include <algorithm>
#include <cmath>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Decade boundaries with the conventional 1/2/5 intermediate marks, which is what every
    // analyser draws and therefore what a reader already knows how to scan. Only the decades are
    // labelled -- labelling all of them in a block this size would be more text than curve.
    constexpr double gridFrequencies[] = {
        20.0, 30.0, 50.0, 100.0, 200.0, 300.0, 500.0,
        1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 20000.0
    };

    /** Whether `frequency` is a decade boundary, and so gets a printed label. */
    bool isDecade(const double frequency)
    {
        return juce::approximatelyEqual(frequency, 100.0)
               || juce::approximatelyEqual(frequency, 1000.0)
               || juce::approximatelyEqual(frequency, 10000.0);
    }

    /** "100", "1k", "10k" -- the shortest form that stays unambiguous on a narrow block. */
    juce::String labelFor(const double frequency)
    {
        if (frequency >= 1000.0)
            return juce::String(frequency / 1000.0, 0) + "k";

        return juce::String(frequency, 0);
    }
}

//==============================================================================

SpectrumMeasuredViewComponent::SpectrumMeasuredViewComponent(const ConfigKeys::SpectrumMeasuredViewType key,
                                                             const AudioTap& tapReference)
    : config(ConfigFactory::getInstance().getSpectrumMeasuredViewConfig(key)),
      tap(tapReference)
{
    history.assign((size_t) SpectrumAnalyser::fftSize, 0.0f);
}

SpectrumMeasuredViewComponent::~SpectrumMeasuredViewComponent()
{
    // Required rather than tidy: a running juce::Timer calls back into this object, so one left
    // running past the destructor calls into freed memory on its next tick.
    stopTimer();
}

void SpectrumMeasuredViewComponent::visibilityChanged()
{
    updateTimerState();
}

void SpectrumMeasuredViewComponent::parentHierarchyChanged()
{
    updateTimerState();
}

void SpectrumMeasuredViewComponent::updateTimerState()
{
    // The timer follows visibility, so a block showing a different view runs no FFT at all. That is
    // worth more here than in the waveform view: this one transforms 4096 points per tick.
    //
    // Reached from BOTH callbacks, and that is not belt and braces -- it is the fix for a view that
    // never ticked at all. juce::Component::addAndMakeVisible() calls setVisible() before attaching
    // the child, so the visibility callback always arrives while this view still has no parent, and
    // isShowing() answers false every time. The hierarchy callback is the one that arrives after the
    // parent is set, and it is what actually starts the timer in practice.
    if (isShowing())
    {
        if (! isTimerRunning())
            startTimerHz(config.getRefreshHz());
    }
    else
    {
        stopTimer();
    }
}

void SpectrumMeasuredViewComponent::timerCallback()
{
    captureFrame();
}

void SpectrumMeasuredViewComponent::refreshNow()
{
    captureFrame();
}

void SpectrumMeasuredViewComponent::captureFrame()
{
    const int capacity = tap.getCapacityPerChannel();
    const double sampleRate = tap.getSampleRate();

    // An unprepared tap is not an error to report: the plugin genuinely has no audio yet, and the
    // floor-valued spectrum the analyser starts at is the right picture of that.
    if (capacity < SpectrumAnalyser::fftSize || sampleRate <= 0.0)
        return;

    // Compared rather than prepared once, because a host may change rate under a running editor and
    // every bin frequency depends on it. Re-preparing also resets the smoothed state, which is
    // correct: the held dB values describe a measurement that no longer applies.
    if (! juce::approximatelyEqual(sampleRate, preparedSampleRate))
    {
        analyser.prepare(sampleRate, 1000.0 / (double) config.getRefreshHz(),
                         config.getAttackMilliseconds(), config.getDecayMilliseconds(),
                         config.getFloorDb());
        preparedSampleRate = sampleRate;
    }

    // The same false-return contract the measured waveform follows: the writer lapped this read
    // mid-copy, which is ordinary, so the previous frame stands. Folding a torn buffer into the
    // smoothed state would be worse here than there -- a bad frame does not just flicker, it decays
    // out slowly.
    if (! tap.readLatestMono(history.data(), SpectrumAnalyser::fftSize))
        return;

    analyser.process(history.data(), SpectrumAnalyser::fftSize);

    repaint();
}

float SpectrumMeasuredViewComponent::frequencyToX(const double frequency,
                                                  const juce::Rectangle<float> plot) const
{
    const double minimum = config.getMinFrequencyHz();
    const double maximum = config.getMaxFrequencyHz();

    // Guarded because a log of a non-positive ratio is not a number, and a config could in principle
    // author one. Falling back to the left edge keeps a broken config visible rather than crashing.
    if (minimum <= 0.0 || maximum <= minimum)
        return plot.getX();

    const double position = std::log(std::max(frequency, minimum) / minimum) / std::log(maximum / minimum);

    return plot.getX() + plot.getWidth() * (float) position;
}

float SpectrumMeasuredViewComponent::decibelsToY(const float decibels,
                                                 const juce::Rectangle<float> plot) const
{
    const float floorDb = config.getFloorDb();

    if (floorDb >= 0.0f)
        return plot.getBottom();

    // 0 dB at the top edge, the floor at the bottom. Clamped so a value above full scale is drawn
    // pinned to the top rather than above the box -- unlike the waveform view's absolute mode,
    // overflow here carries no information a clipped curve does not.
    const float position = juce::jlimit(0.0f, 1.0f, (decibels - floorDb) / (0.0f - floorDb));

    return plot.getBottom() - plot.getHeight() * position;
}

void SpectrumMeasuredViewComponent::paintGrid(juce::Graphics& g, const juce::Rectangle<float> plot) const
{
    const auto& gridRole = ConfigFactory::getInstance().getStateColorConfig(config.getGridKey());
    g.setColour(ColorManager::getInstance().get(gridRole.getBase()));

    for (const double frequency : gridFrequencies)
    {
        if (frequency < config.getMinFrequencyHz() || frequency > config.getMaxFrequencyHz())
            continue;

        const float x = frequencyToX(frequency, plot);
        g.drawLine(x, plot.getY(), x, plot.getBottom(), config.getGridThickness());
    }

    // Horizontal lines from 0 dB downwards. Starting at the interval rather than at 0 skips a line
    // that would sit exactly on the top edge and read as a border.
    for (float decibels = -config.getDecibelGridInterval();
         decibels > config.getFloorDb();
         decibels -= config.getDecibelGridInterval())
    {
        const float y = decibelsToY(decibels, plot);
        g.drawLine(plot.getX(), y, plot.getRight(), y, config.getGridThickness());
    }

    const auto& textRole = ConfigFactory::getInstance().getStateColorConfig(config.getAxisTextKey());
    g.setColour(ColorManager::getInstance().get(textRole.getBase()));
    g.setFont(FontManager::getInstance().get(config.getAxisFont())
                  .withHeight(resolveTextHeight((float) config.getAxisTextHeight())));

    // Decades only, and drawn along the bottom where a spectrum's curve is least likely to be. The
    // 1/2/5 marks are left unlabelled: they are conventional enough to read from the decades either
    // side, and labelling all thirteen would be more text than curve on a block this narrow.
    for (const double frequency : gridFrequencies)
    {
        if (! isDecade(frequency) || frequency < config.getMinFrequencyHz()
            || frequency > config.getMaxFrequencyHz())
            continue;

        const float x = frequencyToX(frequency, plot);
        const auto textArea = juce::Rectangle<float>(x + 2.0f,
                                                     plot.getBottom() - (float) config.getAxisTextHeight(),
                                                     40.0f, (float) config.getAxisTextHeight());

        g.drawText(labelFor(frequency), textArea, juce::Justification::centredLeft, false);
    }
}

void SpectrumMeasuredViewComponent::paint(juce::Graphics& g)
{
    // getLocalBounds() and no inset of its own: the host hands this view the content box its padding
    // already carved out, the same contract both waveform views follow.
    const auto content = getLocalBounds();

    if (content.getWidth() <= 0 || content.getHeight() <= 0)
        return;

    const auto plot = content.toFloat();

    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    paintGrid(g, plot);

    const auto& magnitudes = analyser.getMagnitudesDb();

    juce::Path curve;
    bool started = false;

    // Walked bin by bin rather than pixel by pixel. On a log axis the high bins crowd into few
    // columns, which draws as the dense band a real analyser shows there rather than as an artefact
    // -- and a per-column maximum would be the first thing to add if that ever reads as noise.
    for (int bin = 0; bin < SpectrumAnalyser::binCount; ++bin)
    {
        const double frequency = analyser.getBinFrequency(bin);

        // Below the axis, or past its right edge. The top of the axis is deliberately allowed to run
        // past Nyquist, so the loop simply ends early at a low sample rate and the sliver above it
        // stays empty.
        if (frequency < config.getMinFrequencyHz())
            continue;

        if (frequency > config.getMaxFrequencyHz())
            break;

        const float x = frequencyToX(frequency, plot);
        const float y = decibelsToY(magnitudes[(size_t) bin], plot);

        if (! started)
        {
            curve.startNewSubPath(x, y);
            started = true;
        }
        else
        {
            curve.lineTo(x, y);
        }
    }

    if (! started)
        return;

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    g.setColour(ColorManager::getInstance().get(traceRole.getBase()));
    g.strokePath(curve, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}

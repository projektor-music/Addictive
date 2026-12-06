/*
  ==============================================================================

    ScreenshotTestRunner.cpp
    Created: 5 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include "ScreenshotTestRunner.h"

#include <cmath>
#include <iostream>
#include <map>
#include <vector>

#include "Core/Analysis/AudioTap.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Keyboard/KeyboardStripComponent.h"
#include "Mix/UI/UnisonPopupComponent.h"
#include "Modulation/Ahdsr/AhdsrComponent.h"
#include "Modulation/Lfo/LfoComponent.h"
#include "Modulation/ModWheel/ModWheelComponent.h"
#include "PluginEditor.h"
#include "Effects/Canvas/EffectsCanvasComponent.h"

#include "Generate/Overtone/OvertoneComponent.h"
#include "Mix/UI/MixTabComponent.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"

namespace
{
    // The bar's own size: the generator's content width, and the height its lower region gets once
    // the top row has taken its 3/5. Both are what the generator hands the strip, restated here
    // because a screenshot entry has no generator to ask.
    constexpr int stripWidth = 1190;
    constexpr int stripHeight = 76;

    /** A fresh processor and its editor, so the interface picture shows an untouched patch rather than one the other entries posed. */
    class EditorHost final : public juce::Component
    {
    public:
        EditorHost() { addAndMakeVisible(*editor); }

        void resized() override { editor->setBounds(getLocalBounds()); }

    private:
        // The processor first, so the editor built from it is destroyed before it.
        std::unique_ptr<AddictiveAudioProcessor> processor = std::make_unique<AddictiveAudioProcessor>();
        std::unique_ptr<AddictiveAudioProcessorEditor> editor = std::make_unique<AddictiveAudioProcessorEditor>(*processor);
    };

    /**
        Sets a parameter to a value in its own units, so an entry can pose the state it wants to
        capture.

        Every entry shares one processor, so parameter state left behind by an earlier entry is
        inherited by a later one. An entry whose render depends on a parameter therefore has to
        state that value rather than assume the default is still in place -- including when the
        value it wants IS the default.
    */
    void poseParameter(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
    {
        if (auto* parameter = apvts.getParameter(id))
        {
            const auto& range = parameter->getNormalisableRange();
            parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
        }
    }

    /**
        Resets every domain-state entry to its default.

        Called rather than assumed, for the reason poseParameter() states: every entry shares one
        registry, so an entry relying on the defaults would otherwise capture whatever an earlier one
        left behind.
    */
    void poseDomainStateDefaults(DomainStateRegistry& domainState)
    {
        domainState.resetAllToDefault();
    }

    // Any single channel differing by more than this (out of 255) counts the pixel as
    // differing -- tolerates anti-aliasing/font-hinting noise at edges. Placeholder threshold,
    // never calibrated against real baselines -- same caveat as NullTestRunner's own RMS
    // threshold; both were picked before either harness had caught a genuine regression.
    constexpr int perChannelTolerance = 6;
    constexpr double failThresholdPercent = 0.1;
}

//==============================================================================

ScreenshotTestRunner::ScreenshotTestRunner()
{
    // Same bootstrap order PluginEditor's constructor uses -- FontManager/ColorManager must
    // exist and ColorManager must have loaded the default skin before any component that reads
    // colours/fonts is constructed.
    FontManager::getInstance();
    ColorManager::getInstance();
    ColorManager::getInstance().loadFromString(
        juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

    processor = std::make_unique<AddictiveAudioProcessor>();
    domainStateWatcher = std::make_unique<DomainStateWatcher>(processor->getDomainStateRegistry());
    floatingLayer = std::make_unique<FloatingLayerComponent>();

    registerEntries();
}

ScreenshotTestRunner::~ScreenshotTestRunner() = default;

//==============================================================================

void ScreenshotTestRunner::registerEntries()
{
    auto& registry = processor->getParameterRegistry();
    auto& apvts = registry.getAudioProcessorValueTreeState();
    auto& domainState = processor->getDomainStateRegistry();
    auto& watcher = *domainStateWatcher;

    // One tap for the generator entry, whose waveform display reads it -- an unprepared tap would
    // render that block differently here than it does in the plugin.
    static AudioTap screenshotTap;

    // 48 kHz so the window length in samples is a round number, and one channel because the engine
    // that fills this tap in the real plugin is mono by construction.
    constexpr double posedTapRate = 48000.0;
    constexpr int posedTapBlock = 8192;

    // Enough to fill the whole history the trigger searches, so no frame contains the leading
    // silence a short history produces -- that is a different case, and it has a unit test.
    const auto poseSilentTap = [&]
    {
        screenshotTap.prepare(1, Constants::analysisTapCapacitySamples, posedTapRate);

        std::vector<float> block((size_t) posedTapBlock, 0.0f);
        const float* channels[] = { block.data() };

        for (int push = 0; push < 8; ++push)
            screenshotTap.push(channels, 1, posedTapBlock);
    };

    // The harmonic editor as a composite, which is where the 6.7 border bugs lived: the border
    // framing the control bar, and the content panel no longer drawing an outline of its own.
    entries.push_back({ "HarmonicEditor", "HarmonicEditor", 400, 200,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        { return std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, domainState, watcher); } });

    // The whole bar: the locked slot on the left and five real insert slots, with the flow running
    // right to left between them and turning up at the left end. Every insert slot is empty here,
    // so this is also the only picture of five dummies sitting side by side at their real width.
    entries.push_back({ "EffectsStripComponent", "EffectsStripComponent",
        stripWidth, stripHeight,
        [&registry, &domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            return std::make_unique<EffectsStripComponent>(ConfigKeys::EffectsStripComponent, registry,
                                                           domainState, watcher,
                                                           HarmonicInsertTypeInfo::shipping());
        } });

    // The whole generator, and the reason a lane made of correct blocks is not a correct lane -- the
    // editor's own arithmetic went untested long enough to leave two panels overlapping by 26px.
    //
    // 1200 x 221 is the size the geometry below was frozen against, restated rather than computed
    // because there is no editor here to ask. It is no longer what the editor hands the generator at
    // the reference window size -- generatorMargin replaced the offset-and-reduction pair on
    // 2026-09-06, and the generator now fills its panel bar one margin on each edge.
    //
    // What it guards is the vertical split. The upper row takes 3/5 of the content and the chain
    // strip takes the remainder, so a change to either the row proportion or the panel's own header
    // and padding moves the bar -- and the bar is the one member whose height nothing else states.
    entries.push_back({ "OvertoneComponent", "OvertoneComponent", 1200, 221,
        [&registry, &domainState, &watcher, &apvts, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, ParameterConfigs::basicsPhaseDefault);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, ParameterConfigs::basicsRandomizeDefault);
            poseParameter(apvts, ParameterConfigs::basicsCountID, (float) ParameterConfigs::basicsCountDefault);

            poseSilentTap();

            return std::make_unique<OvertoneComponent>(0, ConfigKeys::OvertoneComponent, registry,
                                                       domainState, watcher, screenshotTap);
        } });

    // The Mix tab at the reference width, where both the matrix's halves and its labels show.
    entries.push_back({ "MixTabComponent", "MixTab", 1300, MixTabComponent::authoredHeight,
        [&registry, &domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            return std::make_unique<MixTabComponent>(ConfigKeys::MixMatrix, ConfigKeys::ChannelStrip, registry, domainState,
                                                     watcher, nullptr, nullptr);
        } });

    // The Effects tab's canvas: a filter feeding a reverb and a compressor in parallel, the compressor's output muted, so
    // faces, both node kinds, a sounding and a silenced cable and the fan-out all show in one picture.
    entries.push_back({ "EffectsCanvasComponent", "EffectsCanvas", 1200, 400,
        [this, &registry, &domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            auto& patch = processor->getEffectsPatch();
            patch.removeAll(patch.getOccupiedSlots());

            while (patch.getCableCount() > 0)
                patch.disconnect(0);

            const int audioIn = EffectConfigs::audioInSlot(0), audioOut = EffectConfigs::audioOutSlot();
            patch.setPosition(audioIn, { -420.0f, 0.0f });
            patch.setPosition(audioOut, { 420.0f, 0.0f });

            for (int bus = 1; bus < Constants::outputBusCount; ++bus)
                patch.setPosition(EffectConfigs::audioInSlot(bus), { -420.0f, EffectConfigs::audioInStackGap * (float) bus });

            const int filter = patch.add(EffectType::Filter, { -200.0f, -110.0f });
            const int reverb = patch.add(EffectType::Reverb, { 20.0f, -110.0f });
            const int compressor = patch.add(EffectType::Compressor, { 20.0f, 110.0f });

            patch.connect({ audioIn, 0 }, { filter, 0 });
            patch.connect({ filter, 0 }, { reverb, 0 });
            patch.connect({ reverb, 0 }, { audioOut, 0 });
            patch.connect({ filter, 0 }, { compressor, 0 });
            patch.connect({ compressor, 0 }, { audioOut, 0 });

            for (int cable = 0; cable < patch.getCableCount(); ++cable)
                if (patch.getCable(cable).source.slot == compressor)
                    patch.setMuted(cable, true);

            patch.setView({ 0.0f, 0.0f }, 1.0f);

            // No modulation and no floating layer: nothing in a still picture opens a window.
            static EffectUiContext context { registry, domainState, watcher, patch, processor->getTempoSource(), nullptr, nullptr };
            return std::make_unique<EffectsCanvasComponent>(ConfigKeys::EffectsCanvas, context);
        } });
}

//==============================================================================

std::vector<ScreenshotTestRunner::Entry> ScreenshotTestRunner::manualEntries()
{
    std::vector<Entry> pictures;

    // The regression entries the manual shows as they are, under the manual's file names.
    const std::pair<const char*, const char*> reused[] = { { "OvertoneComponent", "overtone" },
                                                           { "HarmonicEditor", "harmonic-editor" },
                                                           { "EffectsStripComponent", "effects-strip" },
                                                           { "MixTab", "mix" },
                                                           { "EffectsCanvas", "effects" } };

    for (const auto& [keyName, picture] : reused)
        for (const auto& entry : entries)
            if (entry.keyName == keyName)
            {
                auto copy = entry;
                copy.keyName = picture;
                pictures.push_back(copy);
            }

    auto& registry = processor->getParameterRegistry();

    // Width and height 0 keep the size the component gives itself.
    pictures.push_back({ "AhdsrComponent", "amp-envelope", 0, 0, [&registry]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<AhdsrComponent>(ConfigKeys::Ahdsr, AhdsrBinding::ampEnvelope(), registry);
    } });

    auto& domainState = processor->getDomainStateRegistry();

    // The whole editor at its default size, on the tab it opens on.
    pictures.push_back({ "AddictiveAudioProcessorEditor", "interface", Constants::width, Constants::height,
                         []() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<EditorHost>();
    } });

    pictures.push_back({ "LfoComponent", "lfo", 0, 0, [this, &registry, &domainState]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<LfoComponent>(ConfigKeys::Lfo, 0, registry, domainState, *domainStateWatcher, *floatingLayer);
    } });

    pictures.push_back({ "AhdsrComponent", "envelope", 0, 0, [&registry]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<AhdsrComponent>(ConfigKeys::Envelope, AhdsrBinding::envelope(0), registry);
    } });

    pictures.push_back({ "ModWheelComponent", "mod-wheel", 0, 0, [this, &registry, &domainState]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<ModWheelComponent>(ConfigKeys::ModWheel, 0, registry, domainState, *domainStateWatcher);
    } });

    pictures.push_back({ "KeyboardStripComponent", "keyboard", Constants::width, Constants::keyboardStripHeight,
                         [this, &registry, &domainState]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<KeyboardStripComponent>(ConfigKeys::KeyboardStrip, processor->getKeyboardInput(), registry, domainState,
                                                        *domainStateWatcher);
    } });

    const auto& matrixConfig = ConfigFactory::getInstance().getMixMatrixConfig(ConfigKeys::MixMatrix);

    pictures.push_back({ "UnisonPopupComponent", "unison", matrixConfig.getPopupWidth(), matrixConfig.getPopupHeight(),
                         [this, &matrixConfig, &domainState]() -> std::unique_ptr<juce::Component>
    {
        return std::make_unique<UnisonPopupComponent>(matrixConfig, 0, domainState, *domainStateWatcher);
    } });

    // One window per effect type at the size it opens at, each a fresh instance at its defaults.
    const std::pair<EffectType, const char*> effects[] = { { EffectType::Filter, "filter" }, { EffectType::Eq, "eq" },
                                                           { EffectType::Compressor, "compressor" },
                                                           { EffectType::Distortion, "distortion" },
                                                           { EffectType::Chorus, "chorus" }, { EffectType::Delay, "delay" },
                                                           { EffectType::Reverb, "reverb" } };

    for (const auto& [type, picture] : effects)
    {
        pictures.push_back({ "EffectEditor", picture, 0, 0, [this, &registry, type = type]() -> std::unique_ptr<juce::Component>
        {
            auto& patch = processor->getEffectsPatch();
            static EffectUiContext context { registry, processor->getDomainStateRegistry(), *domainStateWatcher, patch,
                                             processor->getTempoSource(), nullptr, nullptr };

            const int slot = patch.add(type, { 0.0f, 0.0f });
            return EffectUi::createEditor(slot, context);
        } });
    }

    return pictures;
}

int ScreenshotTestRunner::renderManualImages(const juce::File& folder)
{
    folder.createDirectory();
    int failures = 0;

    // Building the editor for the interface picture stores its size, so the user's saved size is put back after.
    auto& settings = UserSettingsManager::getInstance();
    settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

    const int savedWidth = settings.getEditorWidth();
    const int savedHeight = settings.getEditorHeight();

    for (const auto& entry : manualEntries())
    {
        const auto file = folder.getChildFile(entry.keyName + ".png");
        file.deleteFile();

        juce::PNGImageFormat png;
        std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());

        if (stream == nullptr || ! png.writeImageToStream(renderEntry(entry), *stream))
        {
            std::cout << "FAILED " << file.getFullPathName() << "\n";
            ++failures;
            continue;
        }

        std::cout << "wrote " << file.getFullPathName() << "\n";
    }

    settings.setEditorWidth(savedWidth);
    settings.setEditorHeight(savedHeight);
    settings.save(AddictiveAudioProcessorEditor::getSettingsFile());

    return failures;
}

juce::Image ScreenshotTestRunner::renderEntry(const Entry& entry)
{
    auto component = entry.build();

    if (entry.width > 0 && entry.height > 0)
        component->setSize(entry.width, entry.height);

    // After sizing, deliberately: a menu positions its open list against the trigger's bounds, which
    // are meaningless until setSize() has run. Doing this in build() would place the list against an
    // empty rectangle.
    if (entry.afterSize)
        entry.afterSize(*component);

    juce::Image image = component->createComponentSnapshot(component->getLocalBounds());
    return image.convertedToFormat(juce::Image::ARGB);
}

//==============================================================================

juce::File ScreenshotTestRunner::screenshotDir(const Entry& entry)
{
    return juce::File::getCurrentWorkingDirectory()
        .getChildFile("tests").getChildFile("screenshots").getChildFile(entry.componentType);
}

juce::File ScreenshotTestRunner::baselineFile(const Entry& entry)
{
    return screenshotDir(entry).getChildFile(entry.keyName + "_idle.png");
}

juce::File ScreenshotTestRunner::newRenderFile(const Entry& entry)
{
    return screenshotDir(entry).getChildFile(entry.keyName + "_idle.new.png");
}

juce::File ScreenshotTestRunner::diffOverlayFile(const Entry& entry)
{
    return screenshotDir(entry).getChildFile(entry.keyName + "_idle.diff.png");
}

//==============================================================================

double ScreenshotTestRunner::percentPixelsDiffering(const juce::Image& a, const juce::Image& b)
{
    if (a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight())
        return -1.0;

    const juce::Image::BitmapData da(a, juce::Image::BitmapData::readOnly);
    const juce::Image::BitmapData db(b, juce::Image::BitmapData::readOnly);

    int differing = 0;
    const int total = a.getWidth() * a.getHeight();

    for (int y = 0; y < a.getHeight(); ++y)
    {
        for (int x = 0; x < a.getWidth(); ++x)
        {
            const juce::Colour pa = da.getPixelColour(x, y);
            const juce::Colour pb = db.getPixelColour(x, y);

            if (std::abs((int) pa.getRed()   - (int) pb.getRed())   > perChannelTolerance ||
                std::abs((int) pa.getGreen() - (int) pb.getGreen()) > perChannelTolerance ||
                std::abs((int) pa.getBlue()  - (int) pb.getBlue())  > perChannelTolerance ||
                std::abs((int) pa.getAlpha() - (int) pb.getAlpha()) > perChannelTolerance)
                ++differing;
        }
    }

    return total == 0 ? 0.0 : (100.0 * differing / total);
}

juce::Image ScreenshotTestRunner::buildDiffOverlay(const juce::Image& baseline, const juce::Image& rendered)
{
    // The loop below sizes itself from the baseline and then indexes both bitmaps, and JUCE's pixel
    // accessors do no bounds checking -- so without this a smaller `rendered` is an out-of-bounds
    // read rather than a garbled image.
    if (baseline.getWidth() != rendered.getWidth() || baseline.getHeight() != rendered.getHeight())
        return {};

    const int w = baseline.getWidth();
    const int h = baseline.getHeight();
    juce::Image overlay(juce::Image::ARGB, w, h, true);

    const juce::Image::BitmapData db(baseline, juce::Image::BitmapData::readOnly);
    const juce::Image::BitmapData dr(rendered, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData dOut(overlay, juce::Image::BitmapData::writeOnly);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            const juce::Colour pb = db.getPixelColour(x, y);
            const juce::Colour pr = dr.getPixelColour(x, y);

            const bool differs =
                std::abs((int) pb.getRed()   - (int) pr.getRed())   > perChannelTolerance ||
                std::abs((int) pb.getGreen() - (int) pr.getGreen()) > perChannelTolerance ||
                std::abs((int) pb.getBlue()  - (int) pr.getBlue())  > perChannelTolerance ||
                std::abs((int) pb.getAlpha() - (int) pr.getAlpha()) > perChannelTolerance;

            const juce::Colour out = differs ? juce::Colours::red
                                              : pb.withMultipliedAlpha(0.3f).withMultipliedBrightness(0.6f);
            dOut.setPixelColour(x, y, out);
        }
    }

    return overlay;
}

//==============================================================================

ScreenshotTestRunner::Result ScreenshotTestRunner::diffEntry(const Entry& entry, const bool writeDetails) const
{
    Result result;
    result.componentType = entry.componentType;
    result.keyName = entry.keyName;

    const juce::Image rendered = renderEntry(entry);
    result.renderedSize = { rendered.getWidth(), rendered.getHeight() };
    const juce::File baseline = baselineFile(entry);

    if (writeDetails)
    {
        screenshotDir(entry).createDirectory();
        juce::PNGImageFormat png;
        juce::File nrf = newRenderFile(entry);
        nrf.deleteFile();
        std::unique_ptr<juce::FileOutputStream> stream(nrf.createOutputStream());
        if (stream != nullptr)
            png.writeImageToStream(rendered, *stream);
        result.newRenderFile = nrf;
    }

    if (!baseline.existsAsFile())
    {
        result.outcome = Outcome::New;
        return result;
    }

    const juce::Image baselineImage = juce::ImageFileFormat::loadFrom(baseline).convertedToFormat(juce::Image::ARGB);
    result.baselineSize = { baselineImage.getWidth(), baselineImage.getHeight() };
    const double percent = percentPixelsDiffering(baselineImage, rendered);
    result.percentDifferent = percent < 0.0 ? 100.0 : percent;
    result.outcome = result.percentDifferent > failThresholdPercent ? Outcome::Fail : Outcome::Pass;

    if (writeDetails && result.outcome == Outcome::Fail)
    {
        // Null on a size mismatch, and then no file is written at all: an overlay showing no
        // differences would contradict the 100% this entry just reported. The sizes carried on the
        // Result are what explains the absence to whoever reads the run.
        const juce::Image overlay = buildDiffOverlay(baselineImage, rendered);
        if (overlay.isValid())
        {
            juce::PNGImageFormat png;
            juce::File dof = diffOverlayFile(entry);
            dof.deleteFile();
            std::unique_ptr<juce::FileOutputStream> stream(dof.createOutputStream());
            if (stream != nullptr)
                png.writeImageToStream(overlay, *stream);
            result.diffOverlayFile = dof;
        }
    }

    return result;
}

//==============================================================================

juce::StringArray ScreenshotTestRunner::registeredKeyNames() const
{
    juce::StringArray names;
    for (const auto& entry : entries)
        names.add(entry.componentType + "::" + entry.keyName);
    return names;
}

juce::String ScreenshotTestRunner::duplicateKeyNameError(const juce::StringArray& qualifiedNames)
{
    // Grouped by bare name rather than compared pairwise, so three entries sharing one name are
    // reported once with all three named, not as three separate collisions to fix one at a time.
    std::map<juce::String, juce::StringArray> byKeyName;
    for (const auto& qualified : qualifiedNames)
        byKeyName[qualified.fromLastOccurrenceOf("::", false, false)].add(qualified);

    juce::StringArray messages;
    for (const auto& [keyName, sharing] : byKeyName)
        if (sharing.size() > 1)
            messages.add("Duplicate screenshot key name \"" + keyName + "\": " + sharing.joinIntoString(", "));

    if (messages.isEmpty())
        return {};

    return messages.joinIntoString("\n")
         + "\nA key name must be unique across the whole suite -- --key and --approve resolve on it."
           " Rename the screenshot entry, not the config key.";
}

ScreenshotTestRunner::KeyResolution ScreenshotTestRunner::resolveKey(const juce::StringArray& qualifiedNames,
                                                                    const juce::String& query)
{
    KeyResolution resolution;

    if (query.contains("::"))
    {
        const int index = qualifiedNames.indexOf(query);
        if (index < 0)
            resolution.error = "No screenshot entry named \"" + query + "\".";
        else
            resolution.indices.push_back(index);
        return resolution;
    }

    juce::StringArray candidates;
    for (int i = 0; i < qualifiedNames.size(); ++i)
        if (qualifiedNames[i].fromLastOccurrenceOf("::", false, false) == query)
        {
            resolution.indices.push_back(i);
            candidates.add(qualifiedNames[i]);
        }

    if (resolution.indices.empty())
        resolution.error = "No screenshot entry named \"" + query + "\".";
    else if (resolution.indices.size() > 1)
        resolution.error = "\"" + query + "\" is ambiguous -- " + juce::String(candidates.size())
                         + " entries share that key name: " + candidates.joinIntoString(", ")
                         + ". Pass one of those qualified names instead.";

    if (resolution.error.isNotEmpty())
        resolution.indices.clear();

    return resolution;
}

//==============================================================================

ScreenshotTestRunner::Report ScreenshotTestRunner::runAll(const juce::String& onlyKeyName, const bool writeDetails)
{
    Report report;

    // Validation first, and it fails the whole run rather than the matching entry: while two entries
    // share a name, every result the run reports for either of them is attributed to a name that
    // cannot identify which one it came from.
    report.error = duplicateKeyNameError(registeredKeyNames());
    if (report.error.isNotEmpty())
        return report;

    if (onlyKeyName.isEmpty())
    {
        for (const auto& entry : entries)
            report.results.push_back(diffEntry(entry, writeDetails));
        return report;
    }

    const auto resolution = resolveKey(registeredKeyNames(), onlyKeyName);
    if (resolution.error.isNotEmpty())
    {
        report.error = resolution.error;
        return report;
    }

    for (const int index : resolution.indices)
        report.results.push_back(diffEntry(entries[(size_t) index], writeDetails));

    return report;
}

juce::String ScreenshotTestRunner::approve(const juce::String& keyName)
{
    if (const auto validation = duplicateKeyNameError(registeredKeyNames()); validation.isNotEmpty())
        return validation;

    const auto resolution = resolveKey(registeredKeyNames(), keyName);
    if (resolution.error.isNotEmpty())
        return resolution.error;

    const Entry& entry = entries[(size_t) resolution.indices.front()];

    const juce::Image rendered = renderEntry(entry);
    screenshotDir(entry).createDirectory();
    juce::File baseline = baselineFile(entry);
    baseline.deleteFile();
    std::unique_ptr<juce::FileOutputStream> stream(baseline.createOutputStream());

    juce::PNGImageFormat png;
    if (stream == nullptr || ! png.writeImageToStream(rendered, *stream))
        return "Could not write the baseline for " + entry.componentType + "::" + entry.keyName
             + " to " + baseline.getFullPathName();

    return {};
}

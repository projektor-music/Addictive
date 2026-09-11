/*
  ==============================================================================

    ScreenshotTestRunner.cpp
    Created: 5 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include "ScreenshotTestRunner.h"

#include <array>
#include <map>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"

#include "Graphics/Configs/ConfigFactory.h"

#include "Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Graphics/Components/Interactive/ScrollBarHorizontalComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Units/ParameterPopupComponent.h"
#include "Modulation/Ahdsr/AhdsrComponent.h"
#include "Modulation/Ahdsr/AhdsrGraphComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"

#include "Core/Managers/UserSettingsManager.h"
#include "PluginEditor.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"

#include "Generate/Overtone/Inserts/RemapCurve.h"
#include "Generate/Overtone/Units/RemapEditorComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"
#include "Graphics/Units/TuningComponent.h"

#include "Generate/Overtone/TuningPanelComponent.h"
#include "Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h"
#include "Graphics/Units/MusicalScaleComponent.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Components/General/FloatingWindowComponent.h"
#include "Tests/UnitTests/StubInsertLibrary.h"
#include "Graphics/Units/OutputSectionComponent.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"
#include <cmath>

#include "Core/Analysis/AudioTap.h"
#include "Generate/Overtone/Units/WaveformDisplayComponent.h"

namespace
{
    // Phosphor (regular) private-use-area codepoint reused as representative icon content --
    // matches PresetBrowserComponent's own menu-icon glyph (see res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconList = 0xE2F0;

    // The bar's own size: the generator's content width, and the height its lower region gets once
    // the top row has taken its 3/5. Both are what the generator hands the strip, restated here
    // because a screenshot entry has no generator to ask.
    constexpr int stripWidth = 1190;
    constexpr int stripHeight = 76;

    // The slot height at the DEFAULT window rather than at the generator's minimum, which is what
    // stripHeight is. Derived: the generator's authored 400, less OscillatorHeader's 20 and
    // Panel_Padding's 3, leaves 377 of content; (377 / 5) * 3 goes to the top row and the strip
    // takes the remaining 152; its 2px of padding each side leaves 148.
    //
    // Only the preview entry uses it. Photographing the preview at 76 would photograph its 30px
    // worst case, which is the one size the band cannot say anything at.
    constexpr int defaultSlotHeight = 148;

    // The remap curve editor's photographed size: roughly the content area a floating window opens
    // to, and deliberately WIDE. The whole reason that window exists is that a 182px slot gives a
    // 512-harmonic axis 0.36px per harmonic, so a baseline taken at a narrow size would photograph
    // the problem rather than the fix.
    constexpr int editorWidth = 520;
    constexpr int editorHeight = 300;

    /**
        The width the chain strip gives slot `index` at `stripWidth`.

        Asked of the strip's own arithmetic rather than restated, so a slot is always photographed at
        the width it will actually be given -- the two used to be separate numbers agreeing by hand.

        Passes no locked-slot overhang, and that is deliberate rather than an omission: the overhang
        moves the locked slot's edges and adds to its height without changing any slot's width, and
        width is the only thing asked for here.
    */
    int slotWidthAt(const int index)
    {
        const auto& strip = ConfigFactory::getInstance()
                                .getEffectsStripConfig(ConfigKeys::EffectsStripComponent);
        const auto& panel = ConfigFactory::getInstance()
                                .getPanelConfig(ConfigKeys::HarmonicGlobalsPanel);

        return EffectsStripComponent::slotBoundsIn({ 0, 0, stripWidth, stripHeight }, index,
                                                   panel.getFixedWidth().value_or(0),
                                                   strip.getGutterWidth(), {})
            .getWidth();
    }

    /** The width the chain strip gives its LOCKED slot, which is that slot's own fixed width. */
    int lockedSlotWidth()
    {
        return slotWidthAt(EffectsStripComponent::lockedSlotIndex);
    }

    /**
        The width the chain strip derives for one INSERT slot at `stripWidth`.

        A second helper since 2026-09-06, and it has to be one: the locked slot takes a fixed width
        off the left and the five insert slots divide what is left, so the two are no longer the same
        number. They happen to agree at this particular strip width, which is exactly why sharing one
        helper would have gone unnoticed.
    */
    int insertSlotWidth()
    {
        return slotWidthAt(EffectsStripComponent::lockedSlotIndex + 1);
    }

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
        Poses all five tuning parameters at their registered defaults.

        Every tuning entry calls this, including the ones that want nothing but the defaults. That
        is the rule poseParameter() states rather than an excess of caution: the widest-values entry
        below leaves all five at their extremes, so an entry rendering after it and relying on the
        defaults still being in place would silently capture that instead -- and would keep passing
        against a baseline approved in the same wrong state.
    */
    /**
        Resets every domain-state entry to its default.

        The domain-state counterpart of poseTuningDefaults(), and there for the same reason: the
        engaged-toggle entry below leaves both entries set, so an entry rendering after it and
        relying on the defaults would otherwise capture that state instead -- and would keep passing
        against a baseline approved in the same wrong one.
    */
    void poseDomainStateDefaults(DomainStateRegistry& domainState)
    {
        domainState.resetAllToDefault();
    }

    /**
        Resets domain state, then poses five harmonics at unrelated levels and phases with the other
        507 silenced.

        Shared by the two entries that photograph it, and that sharing is required rather than tidy:
        they exist to be compared against each other -- one in each scale mode -- so posing the patch
        twice would make the comparison depend on the two copies staying identical.

        Harmonics 1, 2, 3, 5 and 9: non-adjacent on purpose, so a partial landing one bin off
        produces a different waveform rather than a slightly different one.

        **Five partials peak HIGHER than all 512 defaults do, which is not the intuition.** The
        default sawtooth peaks at about 1.24 because its alternating phases exist specifically to
        keep its crest factor low; these five are close enough to phase-aligned to reach about 2.18,
        1.76 times as much. That is what makes this patch overflow in absolute mode, and it is why
        the pair of entries using it is worth having: it exercises the deliberate lack of clamping
        and the clip that contains it.

        **Leaves non-default harmonic state behind**, so any entry added after the ones using it that
        reads those arrays has to pose its own defaults first.
    */
    void poseSparseHarmonicPatch(DomainStateRegistry& domainState)
    {
        domainState.resetAllToDefault();

        const auto volumes = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
        const auto phases = domainState.resolve(DomainStateConfigs::harmonicPhaseID);

        for (int element = 0; element < Constants::harmonicAmount; ++element)
            domainState.set(volumes, element, 0.0f);

        // Element index, volume, phase.
        const std::array<std::array<float, 3>, 5> posed { {
            { 0.0f, 1.00f, 0.00f },
            { 1.0f, 0.50f, 0.25f },
            { 2.0f, 0.33f, 0.50f },
            { 4.0f, 0.25f, 0.00f },
            { 8.0f, 0.20f, 0.75f },
        } };

        for (const auto& partial : posed)
        {
            const int element = (int) partial[0];
            domainState.set(volumes, element, partial[1]);
            domainState.set(phases, element, partial[2]);
        }
    }

    void poseTuningDefaults(juce::AudioProcessorValueTreeState& apvts)
    {
        poseParameter(apvts, ParameterConfigs::octaveID, (float) ParameterConfigs::octaveDefault);
        poseParameter(apvts, ParameterConfigs::semitoneID, (float) ParameterConfigs::semitoneDefault);
        poseParameter(apvts, ParameterConfigs::centID, (float) ParameterConfigs::centDefault);
        poseParameter(apvts, ParameterConfigs::coarsePitchID, ParameterConfigs::coarsePitchDefault);
        poseParameter(apvts, ParameterConfigs::frequencyOffsetID, (float) ParameterConfigs::frequencyOffsetDefault);
    }

    /**
        Wraps a fixed-size component so it can be screenshotted through a real layout pass.

        Needed because renderEntry() sets every entry's size explicitly, regardless of whether the
        component claims a fixed one -- registering a fixed-size component directly would simply
        stretch it, and the very behaviour under test would be defeated. Wrapped, the harness takes
        the forced size and the child keeps its own, so a mis-sizing bug surfaces as a visual diff.

        This is deliberately indirect proof. The direct fix is teaching renderEntry() to honour a
        component's own fixed size, which is a testing-infrastructure change deferred for now.

        Takes ownership of the child. Flexes on both axes itself, which it must, since the runner
        will size it.
    */
    class FixedSizeHarness : public BaseComponent
    {
    public:
        /** Adopts `childToWrap` and makes it visible. Do not add further children. */
        explicit FixedSizeHarness(std::unique_ptr<BaseComponent> childToWrap)
            : child(std::move(childToWrap))
        {
            addAndMakeVisible(child.get());
        }

        // Deliberately no getFixedWidth()/getFixedHeight() override: the base's std::nullopt default
        // already makes this unconditionally resizable, which is what the runner needs.
        void resized() override { layoutRow({ child.get() }, getLocalBounds()); }

    private:
        std::unique_ptr<BaseComponent> child;
    };

    /** Menu content with one folder, shared by the open-state entries below. */
    std::vector<MenuNode> folderMenu()
    {
        return { { "Default", "default", {} },
                 { "Bass", {}, { { "Deep Sub", "bass/deep", {} }, { "Reese", "bass/reese", {} } } },
                 { "Init", "init", {} } };
    }

    /** Menu content whose folder holds far more rows than any window can show. */
    std::vector<MenuNode> hugeFolderMenu()
    {
        std::vector<MenuNode> many;
        many.reserve(100);
        for (int i = 1; i <= 100; ++i)
            many.push_back({ "Preset " + juce::String(i), "many/" + juce::String(i), {} });

        return { { "Default", "default", {} },
                 { "Many", {}, std::move(many) },
                 { "Init", "init", {} } };
    }

    /**
        Hosts a dropdown so its list has somewhere to open into.

        Needed because MenuListComponent refuses to float onto its own anchor: a parentless component
        is its own top-level, and attaching the list there would put it back inside the clipping the
        list exists to escape. renderEntry() snapshots a parentless component, so a bare dropdown can
        never be captured open -- wrapping it in this gives the list a real top-level to land on, and
        one whose bounds the snapshot covers.

        The trigger sits at the top and the list opens beneath it, so the entry's height is what
        decides how much of the list is visible.
    */
    class OpenMenuHarness : public juce::Component
    {
    public:
        OpenMenuHarness(ConfigKeys::MenuDropdownType key, std::vector<MenuNode> nodes)
        {
            dropdown = std::make_unique<MenuDropdownComponent>(key, std::move(nodes));
            addAndMakeVisible(dropdown.get());
        }

        // A fixed trigger width, not the harness's full width: the list inherits the trigger's width
        // and a submenu opens beside the list, so a full-width trigger would leave no room and the
        // flyout would flip and clamp back on top of its parent. The harness is made wider than this
        // by the entries that want to see a flyout.
        void resized() override { dropdown->setBounds(0, 0, triggerWidth, triggerHeight); }

        /** Opens the list. Must run after this harness has been sized, or it positions off nothing. */
        void openMenu() const { dropdown->open(); }

        /** Opens the list, then the first folder row in it, so a flyout is on screen. */
        void openFirstFolder()
        {
            openMenu();

            // Rows live inside the list's scrolling viewport rather than directly under it, so they
            // are reached through rowAt() rather than by walking children.
            if (auto* list = findChildOfType<MenuListComponent>(*this))
                for (int i = 0; auto* row = list->rowAt(i); ++i)
                    if (auto* folder = dynamic_cast<MenuFolderComponent*>(row))
                    {
                        if (folder->onClick)
                            folder->onClick();
                        break;
                    }
        }

    private:
        // The list is reparented onto this harness rather than onto the dropdown, so it is found by
        // searching children rather than by asking the dropdown -- which deliberately exposes no
        // handle on it.
        template <typename T>
        static T* findChildOfType(const juce::Component& parent)
        {
            for (int i = 0; i < parent.getNumChildComponents(); ++i)
                if (auto* match = dynamic_cast<T*>(parent.getChildComponent(i)))
                    return match;
            return nullptr;
        }

        static constexpr int triggerWidth = 180;
        static constexpr int triggerHeight = 28;
        std::unique_ptr<MenuDropdownComponent> dropdown;
    };

    //==============================================================================
    /**
        Holds a real editor for a composition entry and puts the user's saved window size back after.

        AddictiveAudioProcessorEditor::resized() persists the editor's size on every pass -- a
        deliberate choice, since JUCE has no "resize gesture ended" callback -- so an entry that sizes
        one would otherwise leave the developer's own window at whatever the last entry rendered at.

        A holder rather than the editor itself because the restore has to happen on destruction, and
        the editor is not this harness's to change.
    */
    class EditorHolder  : public juce::Component
    {
    public:
        explicit EditorHolder(AddictiveAudioProcessor& processor)
            : savedWidth(UserSettingsManager::getInstance().getEditorWidth()),
              savedHeight(UserSettingsManager::getInstance().getEditorHeight()),
              editor(processor)
        {
            addAndMakeVisible(editor);
        }

        ~EditorHolder() override
        {
            auto& settings = UserSettingsManager::getInstance();

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }

        void resized() override
        {
            editor.setBounds(getLocalBounds());

            // Forced rather than left to setBounds(): the editor sizes itself from the developer's
            // saved window size in its constructor, so an entry rendering at exactly that size would
            // assign identical bounds, fire no resized(), and photograph the half-built layout from
            // construction time -- an empty tab area, and a baseline that depends on whatever size
            // the developer last dragged to.
            editor.resized();
        }

    private:
        const int savedWidth;
        const int savedHeight;

        AddictiveAudioProcessorEditor editor;
    };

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

    registerEntries();
}

ScreenshotTestRunner::~ScreenshotTestRunner() = default;

//==============================================================================

void ScreenshotTestRunner::registerEntries()
{
    // Deliberately no "using namespace ConfigKeys" -- ConfigKeys::PresetBrowserComponent and
    // ConfigKeys::TuningComponent are enumerators that exactly match their owning classes'
    // names (PresetBrowserComponent, TuningComponent), so every key below stays fully
    // qualified to avoid that ambiguity rather than relying on namespace lookup rules.
    auto& factory = ConfigFactory::getInstance();
    auto& registry = processor->getParameterRegistry();
    auto& apvts = registry.getAudioProcessorValueTreeState();
    auto& domainState = processor->getDomainStateRegistry();
    auto& watcher = *domainStateWatcher;

    entries.push_back({ "BoxSliderHorizontalComponent", "ControlBoxSliderHorizontal", 150, 24,
        []() -> std::unique_ptr<juce::Component>
        {
            auto slider = std::make_unique<BoxSliderHorizontalComponent>(ConfigKeys::ControlBoxSliderHorizontal);
            slider->setRange(0.0, 1.0);
            slider->setValue(0.5, juce::dontSendNotification);
            return slider;
        } });

    entries.push_back({ "BoxSliderVerticalComponent", "HarmonicBoxSliderVertical", 24, 150,
        []() -> std::unique_ptr<juce::Component>
        {
            auto slider = std::make_unique<BoxSliderVerticalComponent>(ConfigKeys::HarmonicBoxSliderVertical);
            slider->setValue(0.5, juce::dontSendNotification);
            return slider;
        } });

    // The card sizes itself from its own config's fixed pair, so its entry reads those rather than
    // restating them -- a size change in the config then moves the baseline with it instead of
    // silently cropping the render.
    entries.push_back({ "AhdsrComponent", "Ahdsr",
        *factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedWidth(),
        *factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight(),
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            // Posed for the same reason the graph entry is: at the registered defaults sustain sits
            // at 0 dB, so decay draws as a flat line and hold has no length at all. These values
            // give every stage something to show and every readout a distinct number.
            poseParameter(apvts, ParameterConfigs::ampEnvAttackID, 80.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvHoldID, 40.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayID, 300.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvSustainID, -12.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseID, 150.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvAttackTensionID, 0.30f);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayTensionID, 0.70f);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseTensionID, 0.35f);

            return std::make_unique<AhdsrComponent>(ConfigKeys::Ahdsr, registry);
        } });

    // Every readout at the widest string its parameter can produce: "16000.00 ms" on the four
    // times, "-60.00 dB" on sustain. Exists because the fields print a unit as of 2026-08-24, which
    // costs three characters, and a field's text is constrained by height alone -- text too wide
    // for its box overflows horizontally with nothing to catch it. The posed entry above uses
    // comfortable values and so would never show that; this one is the only thing that would.
    entries.push_back({ "AhdsrComponent", "Ahdsr_WidestValues",
        *factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedWidth(),
        *factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight(),
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            // poseParameter clamps into range, so asking for more than the maximum is a way of
            // saying "whatever the widest legal value is" without restating the constant.
            poseParameter(apvts, ParameterConfigs::ampEnvAttackID, ParameterConfigs::ampEnvTimeMaxMs);
            poseParameter(apvts, ParameterConfigs::ampEnvHoldID, ParameterConfigs::ampEnvTimeMaxMs);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayID, ParameterConfigs::ampEnvTimeMaxMs);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseID, ParameterConfigs::ampEnvTimeMaxMs);

            // One step ABOVE the floor, and the step is the whole point. Near the bottom, not at it:
            // a negative two-digit value is the widest the field can read, but the floor itself now
            // prints as "-inf", which is four characters. Posing at the floor would quietly turn the
            // widest-value baseline into a narrow one and stop guarding anything.
            poseParameter(apvts, ParameterConfigs::ampEnvSustainID,
                          ParameterConfigs::ampEnvSustainMinDb + ParameterConfigs::ampEnvSustainStepDb);

            poseParameter(apvts, ParameterConfigs::ampEnvAttackTensionID, 0.30f);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayTensionID, 0.70f);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseTensionID, 0.35f);

            return std::make_unique<AhdsrComponent>(ConfigKeys::Ahdsr, registry);
        } });

    // AhdsrGraphComponent binds all eight envelope parameters, so it takes the registry rather than
    // a parameter. Wide and short, matching the card's own graph slot.
    entries.push_back({ "AhdsrGraphComponent", "AhdsrGraph", 400, 160,
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            // Posed rather than left at the defaults, because the default envelope is degenerate as
            // a baseline: sustain sits at 0 dB, so the decay stage is a flat line at full level and
            // hold is zero-length. A regression in the decay curve, in the sustain level or in the
            // hold segment would all render identically to a correct one. These values give every
            // stage a visible length and bend every curve off linear, so the baseline can actually
            // fail when the drawing is wrong.
            poseParameter(apvts, ParameterConfigs::ampEnvAttackID, 80.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvHoldID, 40.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayID, 300.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvSustainID, -12.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseID, 150.0f);
            poseParameter(apvts, ParameterConfigs::ampEnvAttackTensionID, 0.30f);
            poseParameter(apvts, ParameterConfigs::ampEnvDecayTensionID, 0.70f);
            poseParameter(apvts, ParameterConfigs::ampEnvReleaseTensionID, 0.35f);

            return std::make_unique<AhdsrGraphComponent>(ConfigKeys::AhdsrGraph, registry);
        } });

    // KnobComponent needs a real juce::RangedAudioParameter&. Attack is used because its default
    // of 2 ms sits very near the bottom of a skewed 16-second range, so the baseline captures a
    // short arc rather than a near-empty or near-full one -- a mid-travel default would hide an
    // arc drawn from the wrong end.
    entries.push_back({ "KnobComponent", "AhdsrKnob", 44, 44,
        [&apvts]() -> std::unique_ptr<juce::Component>
        {
            // Restated, not assumed: the graph entry above poses this same parameter, so relying on
            // the registered default here would make this baseline depend on entry order.
            poseParameter(apvts, ParameterConfigs::ampEnvAttackID, ParameterConfigs::ampEnvAttackDefaultMs);
            return std::make_unique<KnobComponent>(ConfigKeys::AhdsrKnob, *apvts.getParameter(ParameterConfigs::ampEnvAttackID));
        } });

    // Posed part-scrolled rather than left at its defaults, for the same reason the graph entry is
    // posed: at the card's default view the window covers the whole extent, so the thumb fills the
    // track and a regression in either its width or its position would render identically to a
    // correct one. A quarter-width thumb, a third of the way along, pins both.
    entries.push_back({ "ScrollBarHorizontalComponent", "AhdsrScrollBarHorizontal", 200, 10,
        []() -> std::unique_ptr<juce::Component>
        {
            auto bar = std::make_unique<ScrollBarHorizontalComponent>(ConfigKeys::AhdsrScrollBarHorizontal);
            bar->setView(300.0f, 500.0f, 2000.0f);
            return bar;
        } });

    entries.push_back({ "ButtonIconComponent", "PresetBrowserButtonIcon", 28, 28,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ButtonIconComponent>(ConfigKeys::PresetBrowserButtonIcon, juce::String::charToString(iconList)); } });

    entries.push_back({ "ButtonTextComponent", "CloseButton", 28, 28,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ButtonTextComponent>(ConfigKeys::CloseButton, "X"); } });
    entries.push_back({ "ButtonTextComponent", "MinimizeButton", 28, 28,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ButtonTextComponent>(ConfigKeys::MinimizeButton, "-"); } });
    entries.push_back({ "ButtonTextComponent", "TabButton", 80, 26,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "Generate"); } });

    entries.push_back({ "HeaderComponent", "ModulationHeader", 400, factory.getHeaderConfig(ConfigKeys::ModulationHeader).getHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<HeaderComponent>(ConfigKeys::ModulationHeader); } });
    entries.push_back({ "HeaderComponent", "OscillatorHeader", 400, factory.getHeaderConfig(ConfigKeys::OscillatorHeader).getHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<HeaderComponent>(ConfigKeys::OscillatorHeader); } });

    entries.push_back({ "MenuDropdownComponent", "PresetBrowserMenuDropdown", 180, 28,
        []() -> std::unique_ptr<juce::Component>
        {
            return std::make_unique<MenuDropdownComponent>(ConfigKeys::PresetBrowserMenuDropdown,
                std::vector<juce::String>{ "Default", "Preset 1", "Preset 2" });
        } });

    entries.push_back({ "MenuItemComponent", "PresetBrowserMenuItem", 180, factory.getMenuItemConfig(ConfigKeys::PresetBrowserMenuItem).getRowHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<MenuItemComponent>(ConfigKeys::PresetBrowserMenuItem, "Preset 1", 0); } });

    // The two panels below are covered in isolation, which says nothing about how HarmonicEditor
    // assembles them -- the 6.7 border bugs lived entirely in that assembly and no baseline could
    // have caught them. This entry covers the composite: the border framing the control bar, and
    // the content panel no longer drawing an outline of its own.
    entries.push_back({ "HarmonicEditor", "HarmonicEditor", 400, 200,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        { return std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, domainState, watcher); } });

    // The truncation scrim, which the entry above cannot show: it renders at the full count,
    // where the scrim is empty by contract. Posed through the afterSize hook, because the scrim
    // is measured against the viewport band and that band does not exist until the entry is sized.
    entries.push_back({ "HarmonicEditor", "HarmonicEditor_Truncated", 400, 200,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        { return std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, domainState, watcher); },
        [](juce::Component& root)
        { if (auto* editor = dynamic_cast<HarmonicEditor*>(&root)) editor->setHarmonicCount(12); } });

    // Open-state coverage. These are the only baselines that can see a list at all -- every other
    // menu entry captures a closed trigger. They rely on the afterSize hook, because a list positions
    // itself against bounds that do not exist until the entry has been sized.
    entries.push_back({ "MenuDropdownComponent", "PresetBrowserMenuDropdown_Open", 180, 140,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<OpenMenuHarness>(ConfigKeys::PresetBrowserMenuDropdown,
                                                   makeFlatMenu({ "Default", "Preset 1", "Preset 2" })); },
        [](juce::Component& root)
        { if (auto* h = dynamic_cast<OpenMenuHarness*>(&root)) h->openMenu(); } });

    entries.push_back({ "MenuDropdownComponent", "PresetBrowserMenuDropdown_OpenWithFolder", 180, 140,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<OpenMenuHarness>(ConfigKeys::PresetBrowserMenuDropdown, folderMenu()); },
        [](juce::Component& root)
        { if (auto* h = dynamic_cast<OpenMenuHarness*>(&root)) h->openMenu(); } });

    entries.push_back({ "MenuDropdownComponent", "PresetBrowserMenuDropdown_OpenFlyout", 380, 140,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<OpenMenuHarness>(ConfigKeys::PresetBrowserMenuDropdown, folderMenu()); },
        [](juce::Component& root)
        { if (auto* h = dynamic_cast<OpenMenuHarness*>(&root)) h->openFirstFolder(); } });

    // A folder with more rows than fit anywhere. Its height is capped to the window and the rows
    // scroll, which is the only reason the entries below it stay reachable at all.
    entries.push_back({ "MenuDropdownComponent", "PresetBrowserMenuDropdown_HugeFolder", Constants::width, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<OpenMenuHarness>(ConfigKeys::PresetBrowserMenuDropdown, hugeFolderMenu()); },
        [](juce::Component& root)
        { if (auto* h = dynamic_cast<OpenMenuHarness*>(&root)) h->openFirstFolder(); } });

    // Its sibling row type, sharing MenuItemConfig -- so this baseline is what would catch the two
    // drifting apart in background, divider, font or height, which sharing the config is meant to
    // prevent. It also covers the caret, the only thing a folder row draws that an item row does not.
    entries.push_back({ "MenuFolderComponent", "PresetBrowserMenuFolder", 180, factory.getMenuItemConfig(ConfigKeys::PresetBrowserMenuItem).getRowHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<MenuFolderComponent>(ConfigKeys::PresetBrowserMenuItem, "Bass", 0); } });

    entries.push_back({ "PanelComponent", "HarmonicBorderPanel", 400, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::HarmonicBorderPanel); } });
    entries.push_back({ "PanelComponent", "HarmonicContentPanel", 400, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::HarmonicContentPanel); } });
    entries.push_back({ "PanelComponent", "MainPanel", Constants::width, Constants::height,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::MainPanel); } });
    entries.push_back({ "PanelComponent", "ModulationPanel", 400, 200,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::ModulationPanel); } });
    // Sized to match the ModulationPanel entry above on purpose: the one thing worth guarding here
    // is that the rack reads clearly DARKER than the dock it sits in, and two same-sized baselines
    // are what makes that comparable by eye when a skin changes.
    entries.push_back({ "PanelComponent", "ModulatorRackPanel", 400, 200,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::ModulatorRackPanel); } });
    entries.push_back({ "PanelComponent", "OscillatorPanel", 400, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::OscillatorPanel); } });
    entries.push_back({ "PanelComponent", "TabPanel", 400, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PanelComponent>(ConfigKeys::TabPanel); } });

    // Posed with text rather than left empty: an empty field renders as a bare box, which would
    // pass its baseline whether or not the text, font and padding were being resolved at all. The
    // string is deliberately long enough to sit against the padding on both sides.
    //
    // The caret is *not* in this baseline and cannot be. It only draws while the field has keyboard
    // focus, which a headless render never grants, and it blinks -- so it would be a flickering
    // difference between runs even if focus were available. Caret colour stays unverified by the
    // suite; the manual pass in the standalone build is what covers it.
    entries.push_back({ "TextEntryComponent", "TextEntry", 90, 24,
        []() -> std::unique_ptr<juce::Component>
        {
            auto field = std::make_unique<TextEntryComponent>(ConfigKeys::TextEntry);
            field->setText("250.00 ms", juce::dontSendNotification);
            return field;
        } });

    // TextLabelDraggableComponent needs a real juce::RangedAudioParameter& -- reuses whichever
    // parameter TuningComponent itself pairs with each key (see TuningComponent.cpp).
    entries.push_back({ "TextLabelDraggableComponent", "TuningTextLabelDraggable", 50, 24,
        [&apvts]() -> std::unique_ptr<juce::Component>
        { return std::make_unique<TextLabelDraggableComponent>(ConfigKeys::TuningTextLabelDraggable, *apvts.getParameter(ParameterConfigs::semitoneID)); } });
    entries.push_back({ "TextLabelDraggableComponent", "TuningTextLabelDraggable_Octave", 50, 24,
        [&apvts]() -> std::unique_ptr<juce::Component>
        { return std::make_unique<TextLabelDraggableComponent>(ConfigKeys::TuningTextLabelDraggable_Octave, *apvts.getParameter(ParameterConfigs::octaveID)); } });

    entries.push_back({ "TextLabelStaticComponent", "TuningTextLabelStatic", 50, 16,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<TextLabelStaticComponent>(ConfigKeys::TuningTextLabelStatic, "Oct"); } });

    entries.push_back({ "ViewportHorizontalComponent", "HarmonicViewportHorizontal", 300, 150,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ViewportHorizontalComponent>(ConfigKeys::HarmonicViewportHorizontal); } });

    entries.push_back({ "ViewportVerticalComponent", "TabAreaViewportVertical", 150, 300,
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<ViewportVerticalComponent>(ConfigKeys::TabAreaViewportVertical); } });

    entries.push_back({ "PresetBrowserComponent", "PresetBrowserComponent", *factory.getPresetBrowserConfig(ConfigKeys::PresetBrowserComponent).getFixedWidth(), *factory.getPresetBrowserConfig(ConfigKeys::PresetBrowserComponent).getFixedHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponent); } });
    entries.push_back({ "PresetBrowserComponent", "PresetBrowserComponentMain", *factory.getPresetBrowserConfig(ConfigKeys::PresetBrowserComponentMain).getFixedWidth(), *factory.getPresetBrowserConfig(ConfigKeys::PresetBrowserComponentMain).getFixedHeight(),
        []() -> std::unique_ptr<juce::Component>
        { return std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponentMain); } });

    // Built directly rather than through the raise gesture, which is exactly why the popup has a
    // standalone constructor: a component rendered in isolation is its own top-level component, so
    // raiseParameterPopup() deliberately refuses there and there would be nothing to capture.
    //
    // Posed on an envelope time, because that is the parameter with the most to show -- a unit, two
    // decimals, and the widest range line in the plugin. A null tempo is what a raiser with no route
    // to one passes; it changes nothing here, since nothing is being typed.
    entries.push_back({ "ParameterPopupComponent", "ParameterPopup",
        *factory.getParameterPopupConfig(ConfigKeys::ParameterPopup).getFixedWidth(),
        *factory.getParameterPopupConfig(ConfigKeys::ParameterPopup).getFixedHeight(),
        [this, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::ampEnvDecayID, 500.0f);

            // Kept on the runner rather than here: the popup holds its editable by reference, and
            // this lambda has returned long before the render happens.
            popupEditables.push_back(std::make_unique<ApvtsEditableParameter>(
                *apvts.getParameter(ParameterConfigs::ampEnvDecayID)));

            return std::make_unique<ParameterPopupComponent>(ConfigKeys::ParameterPopup,
                                                             *popupEditables.back(),
                                                             nullptr);
        } });

    entries.push_back({ "TuningComponent", "TuningComponent", *factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedWidth(), *factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedHeight(),
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseTuningDefaults(apvts);
            return std::make_unique<TuningComponent>(ConfigKeys::TuningComponent, registry);
        } });

    // The tuning row's counterpart to Ahdsr_WidestValues above, and there for the same reason:
    // every field at its widest legal string, all five negative, so the minus sign and the unit
    // suffix are present at once. Frequency offset is the tightest of the five ("-10000 Hz"
    // against a default of "0 Hz"); coarse pitch is the only one that also carries decimals.
    entries.push_back({ "TuningComponent", "TuningComponent_WidestValues", *factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedWidth(), *factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedHeight(),
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::octaveID, (float) ParameterConfigs::octaveMin);
            poseParameter(apvts, ParameterConfigs::semitoneID, (float) ParameterConfigs::semitoneMin);
            poseParameter(apvts, ParameterConfigs::centID, (float) ParameterConfigs::centMin);
            poseParameter(apvts, ParameterConfigs::coarsePitchID, ParameterConfigs::coarsePitchMin);
            poseParameter(apvts, ParameterConfigs::frequencyOffsetID, (float) ParameterConfigs::frequencyOffsetMin);

            return std::make_unique<TuningComponent>(ConfigKeys::TuningComponent, registry);
        } });

    // The scale unit at its own authored size, in the state it opens on: no collection selected, the
    // coarse-pitch toggle lit. Three entries rather than one, because these are the three states
    // whose RENDERING differs -- the trigger's text, and whether the toggle is latched -- and a
    // dropdown's trigger is the only place its value is visible at all when the list is closed.
    entries.push_back({ "MusicalScaleComponent", "MusicalScaleComponent",
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedWidth(),
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedHeight(),
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);

            return std::make_unique<MusicalScaleComponent>(ConfigKeys::MusicalScaleComponent,
                                                           domainState, watcher);
        } });

    // A collection engaged, and deliberately the widest label the menu can put on a trigger:
    // "Major (Ionian)" is the dual-labelled diatomic row, and the trigger is where it has the least
    // room. If a future label stops fitting, this is the baseline that shows it.
    entries.push_back({ "MusicalScaleComponent", "MusicalScaleComponent_Engaged",
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedWidth(),
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedHeight(),
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleKeyID), 0, 8.0f);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleTypeID), 0,
                            (float) MusicalScale::Diatonic);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleModeID), 0, 0.0f);

            return std::make_unique<MusicalScaleComponent>(ConfigKeys::MusicalScaleComponent,
                                                           domainState, watcher);
        } });

    // The two locks in OPPOSITE states, which is what makes this one baseline rather than two. It
    // photographs the unlatched rendering -- the only place in this unit's baselines it appears,
    // since both toggles default on -- and at the same time proves the pair is two independent
    // controls rather than one drawn twice, which a both-off baseline could not show.
    entries.push_back({ "MusicalScaleComponent", "MusicalScaleComponent_CoarseOff",
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedWidth(),
        *factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedHeight(),
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleCoarseID), 0, 0.0f);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID), 0, 1.0f);

            return std::make_unique<MusicalScaleComponent>(ConfigKeys::MusicalScaleComponent,
                                                           domainState, watcher);
        } });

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

    // Half the width, where every slot is narrow enough that the derived division is doing visible
    // work. It is the only baseline that would show slots widening unevenly or a ragged right edge,
    // both of which the layout suite asserts about arithmetic and neither of which it can see.
    entries.push_back({ "EffectsStripComponent", "EffectsStripComponent_Narrow",
        stripWidth / 2, stripHeight,
        [&registry, &domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            return std::make_unique<EffectsStripComponent>(ConfigKeys::EffectsStripComponent, registry,
                                                           domainState, watcher,
                                                           HarmonicInsertTypeInfo::shipping());
        } });

    // One floating window at the size it opens at, hosting a plain placeholder. Nothing draws in a
    // floating window yet, so what this baseline holds is the CHROME: the title bar with its close
    // button, the border, the padding band the content is given, and the resize grip in the corner.
    // Those are the parts a config change moves, and none of them is visible in any other entry.
    entries.push_back({ "FloatingWindowComponent", "FloatingWindowComponent",
        factory.getFloatingWindowConfig(ConfigKeys::FloatingWindow).getDefaultWidth(),
        factory.getFloatingWindowConfig(ConfigKeys::FloatingWindow).getDefaultHeight(),
        []() -> std::unique_ptr<juce::Component>
        {
            return std::make_unique<FloatingWindowComponent>(ConfigKeys::FloatingWindow,
                                                             std::make_unique<juce::Component>(),
                                                             "Remap");
        } });

    // The three insert-slot faces, each at exactly the width the strip derives for a slot.
    //
    // They are posed through a STUB LIBRARY rather than the shipping one, which is empty until the
    // remap insert arrives -- so without this the occupied faces could not be photographed at all
    // and the only picture of a slot would be its dummy. The stub lives in the test tree and never
    // ships.
    //
    // The chain, watcher and library are function-local statics rather than locals: the entries are
    // lambdas run later, and every reference the slot holds has to outlive the render.
    entries.push_back({ "InsertSlotComponent", "InsertSlotComponent_Empty",
        insertSlotWidth(), stripHeight,
        [&registry, &domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            static HarmonicChainState chain(domainState, registry);
            static StubInsertLibrary library;

            chain.remove(0);

            return std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent, 0, chain,
                                                         registry, domainState, watcher, library);
        } });

    // An effect reaching all three targets, with its depths at three different values -- so a column
    // bound to the wrong parameter is visible as a number in the wrong place rather than as three
    // identical readouts that agree however they are wired.
    entries.push_back({ "InsertSlotComponent", "InsertSlotComponent_Occupied",
        insertSlotWidth(), stripHeight,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            static HarmonicChainState chain(domainState, registry);
            static StubInsertLibrary library;

            library.addSimple(1, "Remap");
            chain.place(1, 1);

            poseParameter(apvts, ParameterConfigs::insertDepthVolumeID(1), 100.0f);
            poseParameter(apvts, ParameterConfigs::insertDepthPhaseID(1), 45.0f);
            poseParameter(apvts, ParameterConfigs::insertDepthRatioID(1), 0.0f);

            return std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent, 1, chain,
                                                         registry, domainState, watcher, library);
        } });

    // An effect that reaches volume only. The two unreachable columns are PAINTED -- a dim label
    // with no toggle and no field beneath it -- and this is the only place that rendering is
    // checked, since no unit case can say how "greyed" reads.
    entries.push_back({ "InsertSlotComponent", "InsertSlotComponent_GreyedTargets",
        insertSlotWidth(), stripHeight,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            static HarmonicChainState chain(domainState, registry);
            static StubInsertLibrary library;

            InsertDescription volumeOnly;
            volumeOnly.name = "Volume Only";
            volumeOnly.targets = { true, false, false };
            library.add(2, volumeOnly);

            chain.place(2, 2);
            poseParameter(apvts, ParameterConfigs::insertDepthVolumeID(2), 60.0f);

            return std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent, 2, chain,
                                                         registry, domainState, watcher, library);
        } });

    // The same face at the height it actually has at the default window, occupied by the SHIPPING
    // remap and posed with a drawn curve -- so what is photographed is the real painter rather than
    // a stub's rectangle. A flat curve would not do: a broken painter draws a flat line too.
    //
    // Block 1 and the same three depths as the entry above, deliberately. The entries are lambdas
    // run in an order this file does not control, and both write the same occupant and the same
    // parameters -- so the two agree whichever runs last. Block 1's CURVE is written here and
    // nowhere else, which is why it is the block this can use at all.
    entries.push_back({ "InsertSlotComponent", "InsertSlotComponent_Preview",
        insertSlotWidth(), defaultSlotHeight,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            static HarmonicChainState chain(domainState, registry);

            chain.place(1, (int) HarmonicInsertTypeInfo::Type::Remap);

            poseParameter(apvts, ParameterConfigs::insertDepthVolumeID(1), 100.0f);
            poseParameter(apvts, ParameterConfigs::insertDepthPhaseID(1), 45.0f);
            poseParameter(apvts, ParameterConfigs::insertDepthRatioID(1), 0.0f);

            RemapCurve drawn;
            drawn.movePoint(0, 0.0f, 0.95f);
            drawn.movePoint(1, 1.0f, 0.15f);
            drawn.addPoint(0.3f, 0.4f);
            drawn.addPoint(0.65f, 0.8f);
            drawn.writeTo(domainState, domainState.resolve(DomainStateConfigs::insertCurveID(1)));

            return std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent, 1, chain,
                                                         registry, domainState, watcher,
                                                         HarmonicInsertTypeInfo::shipping());
        } });

    // The remap curve editor, at roughly the size its floating window opens to. Three poses, and
    // each one exists for something the others cannot show.
    //
    // A curve is domain state, so posing one is writing the entry -- there is no parameter to pose
    // and no mouse to drive. Each pose uses a different BLOCK so the three do not overwrite each
    // other, which they would if they shared an entry: the entries here are lambdas run later, in
    // an order this file does not control.
    //
    // What none of them can check is whether any of it READS -- whether a handle is easy to see
    // against the curve, whether the grid competes with the line. A baseline pins that the picture
    // has not changed, not that it was right to begin with.

    // The default: two pinned endpoints, flat at the value that leaves volume alone. This is what a
    // user meets on opening a freshly placed remap, so it is the one pose that has to look finished
    // rather than merely correct.
    entries.push_back({ "RemapEditorComponent", "RemapEditorComponent",
        editorWidth, editorHeight,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            domainState.resetToDefault(domainState.resolve(DomainStateConfigs::insertCurveID(0)));

            return std::make_unique<RemapEditorComponent>(ConfigKeys::RemapEditor, domainState,
                                                          watcher, 0);
        } });

    // A drawn curve: five points at five different heights, with the interior ones unevenly spaced.
    // Even spacing would hide a paint that positioned handles by index rather than by their stored
    // x, which is the mistake a logarithmic axis invites.
    entries.push_back({ "RemapEditorComponent", "RemapEditorComponent_Edited",
        editorWidth, editorHeight,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            RemapCurve drawn;
            drawn.movePoint(0, 0.0f, 1.0f);
            drawn.movePoint(1, 1.0f, 0.1f);
            drawn.addPoint(0.18f, 0.35f);
            drawn.addPoint(0.42f, 0.9f);
            drawn.addPoint(0.8f, 0.5f);
            drawn.writeTo(domainState, domainState.resolve(DomainStateConfigs::insertCurveID(3)));

            return std::make_unique<RemapEditorComponent>(ConfigKeys::RemapEditor, domainState,
                                                          watcher, 3);
        } });

    // A bent segment, which is the only pose that shows a bend handle anywhere other than on a
    // straight line. Two segments bent in opposite directions, because a handle that tracked the
    // midpoint of the two LEVELS instead of the curve's own height would sit correctly on one of
    // them and visibly off the other.
    entries.push_back({ "RemapEditorComponent", "RemapEditorComponent_Bent",
        editorWidth, editorHeight,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            RemapCurve bent;
            bent.movePoint(0, 0.0f, 0.05f);
            bent.movePoint(1, 1.0f, 0.05f);
            bent.addPoint(0.5f, 0.95f);
            bent.setSegmentShape(0, 0.9f);
            bent.setSegmentShape(1, 0.1f);
            bent.writeTo(domainState, domainState.resolve(DomainStateConfigs::insertCurveID(4)));

            return std::make_unique<RemapEditorComponent>(ConfigKeys::RemapEditor, domainState,
                                                          watcher, 4);
        } });

    // The locked slot on its own, at exactly the width the strip above derives for it.
    entries.push_back({ "HarmonicGlobalsComponent", "HarmonicGlobalsComponent",
        lockedSlotWidth(), stripHeight,
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, ParameterConfigs::basicsPhaseDefault);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, ParameterConfigs::basicsRandomizeDefault);
            poseParameter(apvts, ParameterConfigs::basicsCountID, (float) ParameterConfigs::basicsCountDefault);

            return std::make_unique<HarmonicGlobalsComponent>(ConfigKeys::HarmonicGlobalsComponent,
                                                              registry);
        } });

    // Every field at its widest string, in a slot only ~55px wide per column. drawText clips with
    // an ellipsis rather than shrinking, so a font or a decimal count that stops fitting shows up
    // here and nowhere else -- the same job TuningComponent_WidestValues does for the tuning unit.
    entries.push_back({ "HarmonicGlobalsComponent", "HarmonicGlobalsComponent_WidestValues",
        lockedSlotWidth(), stripHeight,
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::basicsPhaseID,
                          ParameterConfigs::basicsPhaseMax - ParameterConfigs::basicsPhaseStep);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, ParameterConfigs::basicsRandomizeMax);
            poseParameter(apvts, ParameterConfigs::basicsCountID, (float) ParameterConfigs::basicsCountMax);

            return std::make_unique<HarmonicGlobalsComponent>(ConfigKeys::HarmonicGlobalsComponent,
                                                              registry);
        } });

    // The output module at its own fixed width and a height typical of the generator row's top
    // band. Height is deliberately generous: the knob absorbs all the slack, so a tall canvas is
    // what shows whether the label, readout and toggle rows stay pinned where they belong.
    entries.push_back({ "OutputSectionComponent", "OutputSectionComponent",
        *factory.getPanelConfig(ConfigKeys::OutputSectionPanel).getFixedWidth(), 220,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::oscVolumeID, ParameterConfigs::oscVolumeDefaultDb);
            poseDomainStateDefaults(domainState);

            return std::make_unique<OutputSectionComponent>(ConfigKeys::OutputSectionComponent,
                                                            registry, domainState, watcher);
        } });

    // The floor, which prints "-inf dB" rather than a number. It is the only readout in the plugin
    // whose text is not a formatted value, so it is the one place a rendering rule rather than a
    // value is under test -- and "-inf dB" is also wider than "0.00 dB", making this the module's
    // widest-value baseline as well.
    entries.push_back({ "OutputSectionComponent", "OutputSectionComponent_Silent",
        *factory.getPanelConfig(ConfigKeys::OutputSectionPanel).getFixedWidth(), 220,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::oscVolumeID, ParameterConfigs::oscVolumeMinDb);
            poseDomainStateDefaults(domainState);

            return std::make_unique<OutputSectionComponent>(ConfigKeys::OutputSectionComponent,
                                                            registry, domainState, watcher);
        } });

    // Both toggles engaged. Reachable only since the toggles became bound: the module vends no
    // accessor, so the state has to be written into the registry BEFORE construction and picked up
    // by the seed the constructor performs. It is also the only entry in the suite where a latched
    // ButtonTextComponent is photographed at all.
    entries.push_back({ "OutputSectionComponent", "OutputSectionComponent_Engaged",
        *factory.getPanelConfig(ConfigKeys::OutputSectionPanel).getFixedWidth(), 220,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseParameter(apvts, ParameterConfigs::oscVolumeID, ParameterConfigs::oscVolumeDefaultDb);

            poseDomainStateDefaults(domainState);
            domainState.set(domainState.resolve(DomainStateConfigs::oscMuteID), 0, 1.0f);
            domainState.set(domainState.resolve(DomainStateConfigs::oscPolarityID), 0, 1.0f);

            return std::make_unique<OutputSectionComponent>(ConfigKeys::OutputSectionComponent,
                                                            registry, domainState, watcher);
        } });

    // Automated coverage for the editor-wide downscale step. Rendered via
    // FixedSizeHarness (a real layoutRow() pass) inside a 140x100 canvas, with
    // GlobalScaleManager forced to exactly 0.7 (910/1300 width ratio) before construction --
    // layoutRow() applies that single global step uniformly to every fixed-axis child, so
    // TuningComponent (fixedWidth 200) renders at 0.7 * 200 == 140 regardless of the canvas
    // narrowness itself (only the *global* scale drives this now, not local allotted-space
    // competition -- see BaseComponent::layoutRow()'s own doc comment). Canvas chosen to exactly
    // match that footprint (140 wide) so the render isn't clipped or padded. Visually,
    // TuningComponent renders at its normal internal layout (logically still 200x60) uniformly
    // scaled down to a 140x42 footprint, anchored at the harness's top-left.
    entries.push_back({ "TuningComponent", "TuningComponent_Starved", 140, 100,
        [&registry, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseTuningDefaults(apvts);
            GlobalScaleManager::getInstance().updateFromEditorWidth(910);
            return std::make_unique<FixedSizeHarness>(std::make_unique<TuningComponent>(ConfigKeys::TuningComponent, registry));
        } });

    // Rendered inside a 400x240 canvas via FixedSizeHarness (see above). Automated coverage for
    // the per-axis fixed-size rework: the panel's width stays fixed at 200 -- left-aligned on the
    // row's main axis -- while its height flexes and stretches to fill the full 240 cross-axis
    // extent, rather than staying frozen at 120 and centering as it did when a component could
    // only be fixed on both axes or neither.
    //
    // As of 2026-09-05 it also photographs the pair the panel now holds: the scale unit anchored at
    // the panel's top and the tuning unit directly beneath it, both at their own authored 60px, with
    // the remaining height left empty below them. That empty band is the layout choice nobody
    // explicitly picked, so this baseline is where a decision to centre the pair instead would show.
    entries.push_back({ "TuningPanelComponent", "TuningPanelComponent", 400, 240,
        [&registry, &domainState, &watcher, &apvts]() -> std::unique_ptr<juce::Component>
        {
            poseTuningDefaults(apvts);
            poseDomainStateDefaults(domainState);

            return std::make_unique<FixedSizeHarness>(
                std::make_unique<TuningPanelComponent>(ConfigKeys::TuningPanel, registry,
                                                       domainState, watcher));
        } });

    // One tap for every waveform entry. The computed-view entries never read it; the measured-view
    // entries pose it explicitly, which is the whole reason a headless render can photograph a view
    // that normally shows live audio.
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

    // A 200 Hz sine, which at the default 20 ms window is exactly four cycles. Chosen so the frame
    // is a whole number of periods: a triggered trace of a steady tone should start and end at the
    // same phase, so a broken trigger shows up as a partial cycle at one edge rather than as
    // something a reader has to measure.
    const auto posePitchedTap = [&]
    {
        screenshotTap.prepare(1, Constants::analysisTapCapacitySamples, posedTapRate);

        std::vector<float> block((size_t) posedTapBlock, 0.0f);

        for (int sample = 0; sample < posedTapBlock; ++sample)
            block[(size_t) sample] = 0.5f * std::sin(2.0f * juce::MathConstants<float>::pi
                                                     * 200.0f * (float) sample / (float) posedTapRate);

        const float* channels[] = { block.data() };

        for (int push = 0; push < 8; ++push)
            screenshotTap.push(channels, 1, posedTapBlock);
    };

    // The default sawtooth, in a canvas roughly the share of the generator row the block actually
    // gets. It flexes on both axes, so no FixedSizeHarness is needed -- the forced size is the size
    // it would claim anyway.
    //
    // This is the plugin's first baseline of a picture COMPUTED from state rather than of controls
    // showing it, which is what makes it worth having: a sign flip, a scaling error or an
    // off-by-one in the reconstruction's bin mapping all still produce a plausible-looking
    // waveform, and only a pixel comparison against an approved frame would notice.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent", 460, 220,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);

            return std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                              domainState, watcher, screenshotTap);
        } });

    // Absolute scale on the default patch, which is the mode's own claim made checkable: the
    // reference is the peak of the cycle the DECLARED defaults produce, so this frame must show the
    // saw filling the box exactly -- and it does, pixel for pixel identical to the normalised entry
    // above. That identity is the assertion.
    //
    // **On its own this frame cannot tell the two modes apart**, precisely because it is identical:
    // a bug that made absolute silently fall back to normalised would pass it. The sparse-patch
    // entry below is what closes that, and the pair is why both exist.
    //
    // Posed through setScaleMode() rather than through the menu, because a headless harness cannot
    // open one: showFor() refuses an anchor with no parent, and it exists precisely so this frame
    // is reachable without one.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_Absolute", 460, 220,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->setScaleMode(WaveformDisplayComponent::ScaleMode::Absolute);
            return block;
        } });

    // The same five-partial patch as the entry below, in absolute mode -- the one frame where the
    // two scale modes visibly disagree. This patch peaks 1.76x the default saw's own peak, so its
    // trace runs off the top and bottom of the box where normalised fits it exactly.
    //
    // **The overflow is the feature, not a defect in the frame.** Absolute mode deliberately does
    // not clamp: a patch louder than the reference is drawn louder, which is the whole information
    // normalised cannot express. This baseline is therefore also the only coverage of the clip that
    // keeps an overflowing trace off the block's neighbours.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_PosedAbsolute", 460, 220,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseSparseHarmonicPatch(domainState);

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->setScaleMode(WaveformDisplayComponent::ScaleMode::Absolute);
            return block;
        } });

    // The same quiet patch in normalised mode. The default saw is a smooth ramp whose partials all
    // fall off together, so it is exactly the shape a bin-mapping error is hardest to see in -- move
    // every partial up one harmonic and it is still a ramp. Here the shape depends on WHICH partials
    // are present, so the same error is unmissable.
    //
    // Written straight into the registry BEFORE construction, picked up by the seed the constructor
    // performs -- the same route the output module's engaged-toggles entry uses, since neither block
    // vends an accessor.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_Posed", 460, 220,
        [&domainState, &watcher]() -> std::unique_ptr<juce::Component>
        {
            poseSparseHarmonicPatch(domainState);

            return std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                              domainState, watcher, screenshotTap);
        } });

    // The measured view over a silent tap: a flat centre line, and the point of it is everything
    // AROUND that line. It pins the view label reading "Measured" rather than "Computed", the
    // chrome, and the fact that the view draws at all rather than leaving the panel empty.
    //
    // Silence is posed into the tap rather than left unprepared on purpose. An unprepared tap makes
    // captureFrame() return early, so the frame would never be captured and the picture would be
    // identical whether or not the read path worked. Posing silence makes the whole path run --
    // read, trigger, copy, draw -- and only the DATA is trivial.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_Measured", 460, 220,
        [&domainState, &watcher, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            poseSilentTap();

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->switchToView(WaveformDisplayComponent::ViewType::Measured);

            // Posed through switchToView() and refreshNow() rather than through the menu and the
            // timer, because a headless harness has neither: showFor() refuses an unparented anchor,
            // and nothing pumps a message loop. Both exist precisely so this frame is reachable.
            block->refreshCurrentView();

            return block;
        } });

    // The same view over a 200 Hz sine, and this is the frame that actually tests something. The
    // silent entry above cannot tell a working trigger from a broken one, a correct window length
    // from a wrong one, or a right scaling from a doubled one -- every one of those still draws a
    // flat line on silence. Here they are all visible at once: four whole cycles filling the box.
    //
    // **A partial cycle at either edge means the trigger moved**, which is the failure mode
    // WaveformTriggerTests pins numerically and this pins by eye. The two are worth having together
    // because the unit test cannot see the drawing and this cannot report a phase.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_MeasuredSine", 460, 220,
        [&domainState, &watcher, &posePitchedTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            posePitchedTap();

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->switchToView(WaveformDisplayComponent::ViewType::Measured);

            block->refreshCurrentView();

            return block;
        } });

    // The one baseline of a LONG window, and the reason the 1 s option is usable at all. A decaying
    // 55 Hz note over a full second: at this length the trace is not a wave any more, it is the
    // note's amplitude ENVELOPE, which is the readable picture on a bass note and the thing the
    // developer raised the ceiling for.
    //
    // It is also the only place the column reduction is visible. 48,000 samples land in ~460 pixel
    // columns, so a polyline through every sample would draw whichever one each column happened to
    // hit -- a moire rather than a decay. Each column's own lowest and highest is what makes this a
    // clean taper instead, and a regression to per-sample drawing would show here immediately.
    //
    // Built as the view directly rather than through the display, which vends no way to set a
    // window: the block picks it from its own menu, and a baseline should not depend on driving one.
    entries.push_back({ "WaveformMeasuredViewComponent", "WaveformMeasuredView_LongWindow", 460, 220,
        []() -> std::unique_ptr<juce::Component>
        {
            screenshotTap.prepare(1, Constants::analysisTapCapacitySamples, posedTapRate);

            // Long enough to fill the whole window plus the trigger's headroom, so no part of the
            // trace is reading samples older than this fixture wrote.
            const int total = (int) (1.5 * posedTapRate);
            std::vector<float> note((size_t) total, 0.0f);

            for (int sample = 0; sample < total; ++sample)
            {
                const float seconds = (float) sample / (float) posedTapRate;
                const float envelope = std::exp(-2.0f * seconds);

                note[(size_t) sample] = 0.9f * envelope
                                        * std::sin(2.0f * juce::MathConstants<float>::pi * 55.0f * seconds);
            }

            const float* channels[] = { note.data() };
            screenshotTap.push(channels, 1, total);

            auto view = std::make_unique<WaveformMeasuredViewComponent>(ConfigKeys::WaveformMeasuredViewComponent,
                                                                        screenshotTap);
            view->setWindowMilliseconds(1000.0);
            view->refreshNow();

            return view;
        } });

    // The spectrum over a silent tap: the curve sits flat along the floor, and everything worth
    // pinning here is the frame around it -- the log frequency axis, its 1/2/5 gridlines, the decade
    // labels, the decibel lines and the "Spectrum" label. None of those depends on the signal, which
    // is what makes silence the right fixture for them.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_Spectrum", 460, 220,
        [&domainState, &watcher, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            poseSilentTap();

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->switchToView(WaveformDisplayComponent::ViewType::Spectrum);

            block->refreshCurrentView();

            return block;
        } });

    // The same view over the 200 Hz sine the measured waveform uses, which is what makes the axis
    // checkable rather than merely present: a single peak, and it must sit between the 100 and 1k
    // gridlines nearer the 100 end. A log axis inverted, offset, or built on the wrong base still
    // draws a believable curve with the peak in the wrong place, and nothing but a picture reports
    // that.
    //
    // Run to steady state rather than captured on one frame, because the attack constant means a
    // single frame catches the curve partway up -- deterministic, but it would pin the smoothing's
    // transient rather than the axis.
    entries.push_back({ "WaveformDisplayComponent", "WaveformDisplayComponent_SpectrumSine", 460, 220,
        [&domainState, &watcher, &posePitchedTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            posePitchedTap();

            auto block = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                    domainState, watcher, screenshotTap);
            block->switchToView(WaveformDisplayComponent::ViewType::Spectrum);

            for (int frame = 0; frame < 30; ++frame)
                block->refreshCurrentView();

            return block;
        } });

    // The whole generator, and the only entry in the suite that photographs a composition rather
    // than a component. Everything else here renders one block in isolation, which is exactly why
    // the editor's own arithmetic went untested long enough to leave two panels overlapping by 26px
    // -- a lane made of correct blocks is not a correct lane.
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

            // The waveform display inside it reads the tap, so it needs one that has been prepared
            // -- otherwise that block alone would render differently here than in its own entry.
            poseSilentTap();

            return std::make_unique<OvertoneComponent>(ConfigKeys::OvertoneComponent, registry,
                                                       domainState, watcher, screenshotTap);
        } });

    // The same generator at a DOWNSCALED step, which is the one thing about it nothing else
    // photographs. Every defect the 2026-09-07 round found below the top row was identical at step
    // 1.0 and wrong at every step under it: the locked slot stayed 200 wide under a tuning column
    // shrunk to 100, and the exit arrow -- centred on that slot and drawn at authored pixel sizes --
    // ended up over the harmonic editor's left edge at twice the size it should have been.
    //
    // 715 is the editor width whose ratio against the 1300 reference snaps to the ladder's 0.5 floor,
    // which is the step every one of those failures was largest at. The generator's own size is left
    // at the composition height: what is being photographed is the SCALE, and changing two things at
    // once would leave the picture unable to say which one moved something.
    //
    // renderEntry() resets the step to the reference before every entry, so this cannot leak into
    // whatever runs next.
    entries.push_back({ "OvertoneComponent", "OvertoneComponent_Downscaled", 1200, 221,
        [&registry, &domainState, &watcher, &apvts, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, ParameterConfigs::basicsPhaseDefault);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, ParameterConfigs::basicsRandomizeDefault);
            poseParameter(apvts, ParameterConfigs::basicsCountID, (float) ParameterConfigs::basicsCountDefault);

            poseSilentTap();

            GlobalScaleManager::getInstance().updateFromEditorWidth(715);

            return std::make_unique<OvertoneComponent>(ConfigKeys::OvertoneComponent, registry,
                                                       domainState, watcher, screenshotTap);
        } });

    // The same generator at its MINIMUM height, which is the size the exit arrow is most likely to
    // be wrong at and which nothing else renders. At 200 the top row is exactly 120px, so the
    // tuning panel's two fixed units fill it and its slack is ZERO -- the arrow then has only the
    // locked slot's reserved band to live in. A picture is the only thing that can say whether it
    // still reads as an arrow rather than as a stub, which is a judgement no unit case can make.
    entries.push_back({ "OvertoneComponent", "OvertoneComponent_Minimum", 1200, 200,
        [&registry, &domainState, &watcher, &apvts, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            poseDomainStateDefaults(domainState);
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, ParameterConfigs::basicsPhaseDefault);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, ParameterConfigs::basicsRandomizeDefault);
            poseParameter(apvts, ParameterConfigs::basicsCountID, (float) ParameterConfigs::basicsCountDefault);

            poseSilentTap();

            return std::make_unique<OvertoneComponent>(ConfigKeys::OvertoneComponent, registry,
                                                       domainState, watcher, screenshotTap);
        } });

    // The whole editor, which nothing rendered until 2026-09-06. Every other entry photographs one
    // component, and the editor's own arithmetic is the one thing that cannot be seen that way -- it
    // shipped two panels overlapping by 26px, a 30px dead strip and a 125px band of nothing beneath
    // the generator, all with every component baseline green.
    //
    // 1300 x 559 restates Constants::width and Constants::minHeight as literals, per the 2026-09-05
    // lesson: the harness has no editor to ask, and a half-derived size reads as authoritative while
    // being neither. minHeight is headerHeight(28) + editorSeparatorHeight(1) + minTabAreaHeight(200)
    // + modulatorPanelHeight(270) + keyboardStripHeight(60).
    //
    // The minimum is the size the breakage appeared at: it is where the tab area is tightest, and so
    // the only entry that shows the generator being held at its floor and the viewport scrolling
    // rather than the controls vanishing.
    entries.push_back({ "PluginEditor", "PluginEditor_Minimum", 1300, 559,
        [this, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            // The whole default state, not a handful of posed parameters: this entry renders every
            // block at once, so anything an earlier entry posed and did not restore -- the widest
            // envelope times, a moved harmonic -- would otherwise show up here and make the baseline
            // depend on which entries ran before it.
            processor->resetToDefaultState();
            poseSilentTap();

            return std::make_unique<EditorHolder>(*processor);
        } });

    // The same composition at the reference window size, which is what the developer actually opens
    // the plugin at. The pair is the point: one shows the layout under pressure, the other shows it
    // at rest, and a change that moves only one of them is saying something specific.
    entries.push_back({ "PluginEditor", "PluginEditor", 1300, 700,
        [this, &poseSilentTap]() -> std::unique_ptr<juce::Component>
        {
            processor->resetToDefaultState();
            poseSilentTap();

            return std::make_unique<EditorHolder>(*processor);
        } });
}

//==============================================================================

juce::Image ScreenshotTestRunner::renderEntry(const Entry& entry)
{
    // Reset to the 1300x700 reference (global step 1.0) before every entry, so a previous
    // entry's own build() lambda setting GlobalScaleManager to exercise the global downscale
    // step (e.g. TuningComponent_Starved below) can never leak into the next one.
    GlobalScaleManager::getInstance().updateFromEditorWidth(Constants::width);

    auto component = entry.build();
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

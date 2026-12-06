/*
  ==============================================================================

    EffectWindowContentComponent.cpp
    Created: 23 Oct 2026 10:28:29pm
    Author:  Projektor

  ==============================================================================
*/

#include "EffectWindowContentComponent.h"

#include "Core/Presets/PresetController.h"
#include "Core/Randomization/Randomization.h"
#include "Effects/Canvas/EffectRandomizer.h"
#include "Core/Presets/PresetLibrary.h"
#include "Core/Presets/PresetSession.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Patch/EffectPresetTarget.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Units/PresetBrowserBinding.h"
#include "Graphics/Units/PresetBrowserComponent.h"

//==============================================================================

EffectWindowContentComponent::EffectWindowContentComponent(std::unique_ptr<juce::Component> editorToHost, const int slot,
                                                           EffectUiContext& context)
    : editor(std::move(editorToHost))
{
    const auto editorSize = editor != nullptr ? editor->getBounds() : juce::Rectangle<int>();

    if (editor != nullptr)
        addAndMakeVisible(editor.get());

    if (context.presetSession != nullptr)
    {
        browser = std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponent);
        target = std::make_unique<EffectPresetTarget>(context.patch, context.parameters, context.domainState, slot);

        auto controller = std::make_unique<PresetController>(*target, PresetLibrary(PresetLibrary::userRoot(), target->getFolderPath()),
                                                             *context.presetSession, PresetSession::effectKey(slot));
        binding = std::make_unique<PresetBrowserBinding>(*browser, std::move(controller), context.watcher);

        browser->setExtraFolder([slot]
                                {
                                    return Randomization::folder(EffectRandomizer::hasPresets(slot) ? Randomization::Presets::Available
                                                                                                    : Randomization::Presets::Empty);
                                },
                                [this, slot, &context](const juce::String& id) { EffectRandomizer::perform(id, slot, context, random); });

        if (context.openManual)
        {
            const auto open = [openManual = context.openManual,
                               scope = EffectUi::chapterAnchor(EffectConfigs::typeOfSlot(slot))] { openManual(scope); };
            browser->onManualButtonClicked = open;
            browser->onOpenManual = open;
        }
    }

    // The hosting window reads this size before it lays anything out.
    setSize(juce::jmax(editorSize.getWidth(), minimumWidth), editorSize.getHeight());
}

EffectWindowContentComponent::~EffectWindowContentComponent() = default;

juce::Component* EffectWindowContentComponent::getTitleBarAccessory()
{
    return browser.get();
}

int EffectWindowContentComponent::getTitleBarAccessoryWidth() const
{
    return *ConfigFactory::getInstance().getPresetBrowserConfig(ConfigKeys::PresetBrowserComponent).getFixedWidth();
}

bool EffectWindowContentComponent::adoptWindowAction(const juce::String& label, std::function<void()> action)
{
    if (browser == nullptr)
        return false;

    browser->setWindowAction(label, std::move(action));
    return true;
}

void EffectWindowContentComponent::resized()
{
    if (editor != nullptr)
        editor->setBounds(getLocalBounds());
}

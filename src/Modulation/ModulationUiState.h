/*
  ==============================================================================

    ModulationUiState.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <map>
#include <vector>

#include "Core/Parameters/DomainStateWatcher.h"

#include "Graphics/Configs/ConfigKeys.h"

#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationTargets.h"

class Modulatable;
class ModulatorRoster;

//==============================================================================
/**
    What the interface knows about modulation that the router does not: which modulator is armed,
    which holds focus, and what colour each one draws in.

    **Owned by the editor, never a singleton.** Two plugin instances in one host would otherwise
    share an armed modulator and a router pointer, which is a defect rather than a limitation -- and
    the Manager singletons this project does use (colours, fonts, settings) are all genuinely global,
    while this is per instance.

    **Focus and arming are different things.** Arming is a mode the user enters and leaves; focus is
    simply the modulator every on-control display is currently showing, and it survives disarming.
    Arming sets focus; nothing sets arming but the user.

    **The source list is authored here rather than asked of the router.** The router holds sources by
    slot and has no name or colour for one -- both are interface facts, and a router that carried
    them would be a router the audio thread could not be written without. Adding a modulator means
    adding a row to `getSources()`, which is the one place the bar's order is decided.

    Threading: message thread only.

    Ownership & lifetime: holds the router by reference and must not outlive it. Listeners register
    themselves and must deregister before they are destroyed.
*/
class ModulationUiState
{
public:
    //==============================================================================
    /** What a surface implements to hear that the armed or focused modulator changed. */
    struct Listener
    {
        virtual ~Listener();

        /**
            Either the armed or the focused modulator moved.

            One callback for both, deliberately: every surface that cares about one repaints for the
            other too -- a chip shows arming, an on-control display shows focus, and arming changes
            both at once. Carries nothing, so a listener reads the state rather than acting on a
            value a later change may already have superseded.
        */
        virtual void modulationFocusChanged() = 0;
    };

    /**
        One modulator the bar can arm: its id, what a chip calls it, and the accent it draws in.

        A value type rather than an interface, because all three are facts about a TYPE rather than
        about an instance -- the same argument that makes an insert's description type-level.
    */
    struct SourceDescription
    {
        ModulationSourceId id = ModulationSourceId::None;
        juce::String name;
        ConfigKeys::StateColorType accentKey = ConfigKeys::ModulatorAccent_AmpEnv;
    };

    //==============================================================================
    /**
        @param routerToUse  the router assignments are made against. Must outlive this.
        @param watcherToUse the editor's one poller, which a modulatable control rides to follow the
                            live value. Held so a control takes this object alone rather than two
                            references that could come from different editors. Must outlive this.
    */
    ModulationUiState(ModulationRouter& routerToUse, DomainStateWatcher& watcherToUse);

    [[nodiscard]] ModulationRouter& getRouter() const noexcept { return router; }

    /** The editor's one poller, for a control following a value with no version counter behind it. */
    [[nodiscard]] DomainStateWatcher& getWatcher() const noexcept { return watcher; }

    /**
        Every declared modulator, whether or not the patch holds it.

        Returned by const reference rather than rebuilt, so a caller may hold it across a layout pass.
    */
    [[nodiscard]] static const std::vector<SourceDescription>& getSources();

    /** Lets getPresentSources() follow the patch; without one, every declared modulator counts as present. */
    void setRoster(const ModulatorRoster* roster) noexcept;

    /** The Amp Env, then every held modulator in creation order. */
    [[nodiscard]] std::vector<SourceDescription> getPresentSources() const;

    /** `source` left the patch: disarms it and moves focus to the Amp Env if either rested on it. */
    void sourceRemoved(ModulationSourceId source);

    /** `source`'s row, or nullptr for one that is not listed. @param source the modulator to find. */
    [[nodiscard]] static const SourceDescription* findSource(ModulationSourceId source);

    /** The drag description a chip carries for `source`: "modulator:" followed by its id. */
    [[nodiscard]] static juce::var dragDescriptionFor(ModulationSourceId source);

    /** The modulator a drag description names, or None for one that names no listed modulator. */
    [[nodiscard]] static ModulationSourceId sourceFromDragDescription(const juce::var& description);

    /** The armed modulator, or None. While armed, a plain drag on a control assigns instead of adjusting. */
    [[nodiscard]] ModulationSourceId getArmed() const noexcept { return armed; }

    /** The modulator every on-control display shows. Never None once anything has been armed. */
    [[nodiscard]] ModulationSourceId getFocused() const noexcept { return focused; }

    /**
        Arms `source` and focuses it. Arming the already-armed one disarms, so a chip click toggles.

        @param source the modulator to arm. None disarms.
    */
    void arm(ModulationSourceId source);

    /** Leaves armed mode, keeping focus. What Escape and a click on a non-modulatable area do. */
    void disarm();

    /**
        Focuses `source` without arming it.

        @param source the modulator every on-control display should show. None is ignored, since a
                      display showing nothing is what an unassigned control already draws.
    */
    void setFocused(ModulationSourceId source);

    /**
        The accent colour `source` draws in, everywhere it is referenced.

        Resolved through the config factory on every call rather than cached, so a skin change is
        picked up without this object hearing about it. Transparent for a source that is not listed.

        @param source the modulator whose accent is wanted.
    */
    [[nodiscard]] juce::Colour getAccent(ModulationSourceId source) const;

    /**
        The assignment from the focused modulator onto `target`, or nullopt when there is none.

        The one question every on-control display and the Shift gesture both ask, answered here
        rather than in each of them: it is two router calls and a focus read, and three widget
        families repeating that is where one of them ends up reading the armed modulator instead.

        @param target the value the calling widget edits.
    */
    [[nodiscard]] std::optional<ModulationRouter::AssignmentInfo> focusedAssignmentFor(ModTarget target) const;

    /** What the interface calls `target`: the router's name, or "<target> Depth (<modulator>)" for a depth target. */
    [[nodiscard]] juce::String targetLabel(ModTarget target) const;

    /** Records that `control` shows `target`; Modulatable::wireModulation() calls it. */
    void registerControl(const Modulatable* control, ModTarget target);

    /** Forgets `control`; Modulatable's destructor calls it. */
    void unregisterControl(const Modulatable* control);

    /** Every real target at least one live control shows, ascending. */
    [[nodiscard]] std::vector<ModTarget> getControlledTargets() const;

    /** Registers `listener`. @param listener must be removed before it is destroyed; null is ignored. */
    void addListener(Listener* listener);

    /** Deregisters `listener`. @param listener safe to pass one that was never added. */
    void removeListener(Listener* listener);

private:
    /** Fires every listener. Called once per change, after both fields have settled. */
    void notify();

    ModulationRouter& router;
    DomainStateWatcher& watcher;

    const ModulatorRoster* modulatorRoster = nullptr;

    ModulationSourceId armed = ModulationSourceId::None;

    // Seeded with the first listed modulator rather than None, so an on-control display has
    // something to show before anything has been armed -- which is the state the plugin opens in.
    ModulationSourceId focused = ModulationSourceId::AmpEnv;

    juce::ListenerList<Listener> listeners;

    // Which target each live wired control shows, so the Mod Matrix can offer only parameters the interface draws.
    std::map<const Modulatable*, ModTarget> controls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationUiState)
};

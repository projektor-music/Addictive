/*
  ==============================================================================

    FloatingLayerComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FloatingLayerComponent.h"

#include "Graphics/Components/Relayout.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** The one floating-window style. One config for the whole system; see FloatingWindowConfig. */
    const FloatingWindowConfig& windowConfig()
    {
        return ConfigFactory::getInstance().getFloatingWindowConfig(ConfigKeys::FloatingWindow);
    }
}

FloatingLayerComponent::FloatingLayerComponent()
{
    // False for itself, true for children: the layer covers the whole editor, so anywhere it has no
    // window it has to let the click reach what is underneath. Getting this backwards makes the
    // entire plugin unclickable.
    setInterceptsMouseClicks(false, true);
}

FloatingLayerComponent::~FloatingLayerComponent()
{
    // Explicit rather than left to the vector's own destruction, so the order is stated: the windows
    // go first, and each takes its content with it.
    closeAll();
}

FloatingLayerComponent::WindowId FloatingLayerComponent::open(std::unique_ptr<juce::Component> content,
                                                              const juce::String& title,
                                                              juce::Component* owner,
                                                              std::function<void()> onClosed)
{
    if (content == nullptr)
        return invalidWindowId;

    const auto& config = windowConfig();

    // Read before the window takes the content, since hosting it lays it out at the default size.
    const auto contentBounds = content->getBounds();

    auto window = std::make_unique<FloatingWindowComponent>(ConfigKeys::FloatingWindow,
                                                            std::move(content), title);

    if (! contentBounds.isEmpty())
        window->setContentSize(contentBounds.getWidth(), contentBounds.getHeight());

    const auto position = cascadePosition(getLocalBounds(), window->getBounds(),
                                          (int) windows.size(), config.getCascadeStep());

    window->setTopLeftPosition(position);
    window->setBounds(clampToLayer(window->getBounds(), getLocalBounds(),
                                   config.getMinVisibleTopHeight()));

    Entry entry;
    entry.id = nextId++;
    entry.owner = owner;
    entry.hasOwner = owner != nullptr;
    entry.onClosed = std::move(onClosed);
    entry.title = title;

    const auto id = entry.id;
    wireWindow(*window, id);

    addAndMakeVisible(window.get());
    entry.window = std::move(window);
    windows.push_back(std::move(entry));

    return id;
}

void FloatingLayerComponent::wireWindow(FloatingWindowComponent& window, const WindowId id)
{
    // Captured by id rather than by pointer: an id that is already gone is answered benignly, where
    // a captured pointer would have to be kept valid by whatever closed the window first.
    window.onCloseRequested = [this, id] { requestClose(id); };
    window.onBroughtToFront = [this, id] { bringToFront(id); };
    window.onDetachRequested = [this, id] { requestDetach(id); };
}

void FloatingLayerComponent::requestDetach(const WindowId id)
{
    pendingDetaches.push_back(id);
    triggerAsyncUpdate();
}

void FloatingLayerComponent::requestAttach(const WindowId id)
{
    pendingAttaches.push_back(id);
    triggerAsyncUpdate();
}

void FloatingLayerComponent::detach(const WindowId id)
{
    const int index = indexOf(id);

    if (index < 0 || windows[(size_t) index].window == nullptr)
        return;

    auto& entry = windows[(size_t) index];
    auto content = entry.window->releaseContent();
    entry.window.reset();

    // The content keeps its bounds through the release, so the OS window opens at its current size.
    entry.osWindow = std::make_unique<OsWindowComponent>(ConfigKeys::FloatingWindow, entry.title, std::move(content));
    entry.osWindow->onCloseRequested = [this, id] { requestClose(id); };
    entry.osWindow->onAttachRequested = [this, id] { requestAttach(id); };

    if (const auto callback = entry.onDetachedChanged)
        callback(true);
}

void FloatingLayerComponent::attach(const WindowId id)
{
    const int index = indexOf(id);

    if (index < 0 || windows[(size_t) index].osWindow == nullptr)
        return;

    auto& entry = windows[(size_t) index];
    auto content = entry.osWindow->releaseContent();
    entry.osWindow.reset();

    if (content == nullptr)
        return;

    const auto contentBounds = content->getBounds();
    auto window = std::make_unique<FloatingWindowComponent>(ConfigKeys::FloatingWindow, std::move(content), entry.title);
    window->setContentSize(contentBounds.getWidth(), contentBounds.getHeight());

    const auto& config = windowConfig();
    window->setTopLeftPosition(cascadePosition(getLocalBounds(), window->getBounds(),
                                               (int) windows.size(), config.getCascadeStep()));
    window->setBounds(clampToLayer(window->getBounds(), getLocalBounds(), config.getMinVisibleTopHeight()));

    wireWindow(*window, id);
    addAndMakeVisible(window.get());
    entry.window = std::move(window);

    if (const auto callback = entry.onDetachedChanged)
        callback(false);
}

bool FloatingLayerComponent::isOpen(const WindowId id) const
{
    return indexOf(id) >= 0;
}

bool FloatingLayerComponent::isDetached(const WindowId id) const
{
    const int index = indexOf(id);
    return index >= 0 && windows[(size_t) index].osWindow != nullptr;
}

juce::Component* FloatingLayerComponent::getContent(const WindowId id) const
{
    const int index = indexOf(id);

    if (index < 0)
        return nullptr;

    const auto& entry = windows[(size_t) index];

    if (entry.osWindow != nullptr)
        return entry.osWindow->getContent();

    return entry.window != nullptr ? entry.window->getContent() : nullptr;
}

void FloatingLayerComponent::setDetachedChangedCallback(const WindowId id, std::function<void(bool detached)> callback)
{
    const int index = indexOf(id);

    if (index >= 0)
        windows[(size_t) index].onDetachedChanged = std::move(callback);
}

void FloatingLayerComponent::relayoutDetachedWindows()
{
    for (auto& entry : windows)
        if (entry.osWindow != nullptr)
            Relayout::wholeTree(*entry.osWindow);
}

void FloatingLayerComponent::close(const WindowId id)
{
    const int index = indexOf(id);

    // An id that is already gone is the normal case rather than an error: a caller holding one has
    // no way to know the user did not close the window first.
    if (index < 0)
        return;

    // Copied out before the erase, so a callback that closes or opens another window cannot touch
    // the entry it came from.
    const auto onClosed = windows[(size_t) index].onClosed;
    windows.erase(windows.begin() + index);

    if (onClosed)
        onClosed();
}

void FloatingLayerComponent::closeAll()
{
    windows.clear();
}

void FloatingLayerComponent::closeWindowsWithHiddenOwner()
{
    // Run after the walk, so a callback that opens or closes a window cannot disturb the cursor.
    std::vector<std::function<void()>> closedCallbacks;

    // Walked backwards so an erase cannot move an entry past the cursor.
    for (int index = (int) windows.size() - 1; index >= 0; --index)
    {
        const auto& entry = windows[(size_t) index];

        // A window opened with no owner belongs to nothing and outlives everything -- open() takes
        // null on purpose, so it is not an orphan.
        if (! entry.hasOwner)
            continue;

        auto* owner = entry.owner.getComponent();

        // Gone, or on a tab that is no longer shown. Both are the same answer: the window is for
        // something the user cannot see. A detached window stays open across tab switches, so only
        // its owner's destruction closes it.
        const bool orphaned = entry.osWindow != nullptr ? owner == nullptr : ! isVisibleThroughParents(owner);

        if (orphaned)
        {
            if (entry.onClosed)
                closedCallbacks.push_back(entry.onClosed);

            windows.erase(windows.begin() + index);
        }
    }

    for (const auto& onClosed : closedCallbacks)
        onClosed();
}

void FloatingLayerComponent::bringToFront(const WindowId id)
{
    const int index = indexOf(id);

    if (index < 0)
        return;

    if (auto* osWindow = windows[(size_t) index].osWindow.get())
    {
        osWindow->toFront(true);
        return;
    }

    if (windows[(size_t) index].window == nullptr)
        return;

    // JUCE's own child order is the z-order, so there is nothing for this class to track: raising
    // the component IS the state change. Keeping a separate order list would be a second source of
    // truth for something JUCE already answers.
    windows[(size_t) index].window->toFront(false);
}

bool FloatingLayerComponent::focusWindow(const WindowId id)
{
    const int index = indexOf(id);

    if (index < 0)
        return false;

    const auto& entry = windows[(size_t) index];

    if (entry.osWindow != nullptr)
    {
        entry.osWindow->toFront(true);

        if (auto* content = entry.osWindow->getContent())
            content->grabKeyboardFocus();

        return true;
    }

    if (entry.window == nullptr)
        return false;

    entry.window->grabKeyboardFocus();
    return true;
}

void FloatingLayerComponent::requestClose(const WindowId id)
{
    pendingCloses.push_back(id);
    triggerAsyncUpdate();
}

void FloatingLayerComponent::handleAsyncUpdate()
{
    // Swapped out first, so a close that somehow queued another one cannot iterate the vector it is
    // appending to.
    const auto closes = std::move(pendingCloses);
    pendingCloses.clear();
    const auto detaches = std::move(pendingDetaches);
    pendingDetaches.clear();
    const auto attaches = std::move(pendingAttaches);
    pendingAttaches.clear();

    for (const auto id : closes)
        close(id);

    for (const auto id : detaches)
        detach(id);

    for (const auto id : attaches)
        attach(id);
}

void FloatingLayerComponent::childBoundsChanged(juce::Component* child)
{
    if (clamping || child == nullptr)
        return;

    const juce::ScopedValueSetter<bool> guard(clamping, true);

    // A drag moves the window itself, so this is where the layer's own rule is applied: a window may
    // be dragged anywhere as long as its title bar stays reachable. Doing it here rather than inside
    // the drag keeps one owner for the rule, and catches a resize that pushed the bar out too.
    child->setBounds(clampToLayer(child->getBounds(), getLocalBounds(),
                                  windowConfig().getMinVisibleTopHeight()));
}

FloatingWindowComponent* FloatingLayerComponent::getWindow(const WindowId id) const
{
    const int index = indexOf(id);

    return index < 0 ? nullptr : windows[(size_t) index].window.get();
}

FloatingLayerComponent::WindowId FloatingLayerComponent::findWindowForOwner(const juce::Component* owner) const
{
    if (owner == nullptr)
        return invalidWindowId;

    for (const auto& entry : windows)
        if (entry.owner.getComponent() == owner)
            return entry.id;

    return invalidWindowId;
}

bool FloatingLayerComponent::toggleWindowFocus()
{
    if (windows.empty())
        return false;

    if (aWindowHasFocus())
    {
        // Out. giveAwayKeyboardFocus() rather than focusing something specific, because what should
        // receive it depends on what the user was doing before -- and JUCE restores that itself.
        for (const auto& entry : windows)
            if (entry.window != nullptr && entry.window->hasKeyboardFocus(true))
                entry.window->giveAwayKeyboardFocus();

        return true;
    }

    // In, to the FRONTMOST, which is the last child in JUCE's own order -- the same order a click
    // raises a window in, so the keyboard and the pointer agree about which window is current.
    for (int index = getNumChildComponents() - 1; index >= 0; --index)
        if (auto* window = dynamic_cast<FloatingWindowComponent*>(getChildComponent(index)))
        {
            window->grabKeyboardFocus();
            return true;
        }

    return false;
}

bool FloatingLayerComponent::aWindowHasFocus() const
{
    for (const auto& entry : windows)
        if (entry.window != nullptr && entry.window->hasKeyboardFocus(true))
            return true;

    return false;
}

void FloatingLayerComponent::resized()
{
    // Every open window is re-clamped, because the editor shrinking is exactly the case that can
    // leave a title bar outside it without the user having dragged anything.
    const int minVisible = windowConfig().getMinVisibleTopHeight();

    for (auto& entry : windows)
        if (entry.window != nullptr)
            entry.window->setBounds(clampToLayer(entry.window->getBounds(), getLocalBounds(), minVisible));
}

bool FloatingLayerComponent::isVisibleThroughParents(const juce::Component* component) noexcept
{
    // Null is NOT visible. Stated first because the loop below would otherwise fall straight through
    // and report true -- which is the opposite of what a destroyed owner means.
    if (component == nullptr)
        return false;

    for (; component != nullptr; component = component->getParentComponent())
        if (! component->isVisible())
            return false;

    return true;
}

int FloatingLayerComponent::indexOf(const WindowId id) const
{
    for (int index = 0; index < (int) windows.size(); ++index)
        if (windows[(size_t) index].id == id)
            return index;

    return -1;
}

juce::Point<int> FloatingLayerComponent::cascadePosition(const juce::Rectangle<int> layerSize,
                                                         const juce::Rectangle<int> windowSize,
                                                         const int index, const int step) noexcept
{
    const auto centred = juce::Point<int>((layerSize.getWidth() - windowSize.getWidth()) / 2,
                                          (layerSize.getHeight() - windowSize.getHeight()) / 2);

    if (index <= 0 || step <= 0)
        return centred;

    // How many steps fit before a window's TOP-LEFT would pass the layer's bottom-right corner. The
    // window's own size is subtracted first, so the wrap happens while the window is still mostly
    // on screen rather than once it has already left.
    const int roomX = juce::jmax(0, layerSize.getWidth() - centred.x - windowSize.getWidth());
    const int roomY = juce::jmax(0, layerSize.getHeight() - centred.y - windowSize.getHeight());
    const int steps = juce::jmax(1, juce::jmin(roomX, roomY) / step);

    // Wrapping rather than clamping, so a long series of opens keeps producing distinguishable
    // positions instead of stacking every window past the fourth in one corner.
    const int offset = (index % steps) * step;

    return centred.translated(offset, offset);
}

juce::Rectangle<int> FloatingLayerComponent::clampToLayer(juce::Rectangle<int> bounds,
                                                          const juce::Rectangle<int> layerSize,
                                                          const int titleBarHeight) noexcept
{
    if (layerSize.isEmpty())
        return bounds;

    // The TITLE BAR is what must stay reachable, not the whole frame. A window larger than the
    // editor would be unmovable if the frame had to fit, and clamping nothing would let a user lose
    // a window off-screen with no way back.
    const int visible = juce::jmax(1, titleBarHeight);

    const int minX = layerSize.getX() - bounds.getWidth() + visible;
    const int maxX = layerSize.getRight() - visible;
    const int minY = layerSize.getY();
    const int maxY = layerSize.getBottom() - visible;

    bounds.setPosition(juce::jlimit(minX, juce::jmax(minX, maxX), bounds.getX()),
                       juce::jlimit(minY, juce::jmax(minY, maxY), bounds.getY()));

    return bounds;
}

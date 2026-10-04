/*
  ==============================================================================

    NavigationController.cpp
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationController.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>

//==============================================================================

namespace
{
    /** Whether `component` and every parent below `stop` (up to the top when `stop` is null) is visible. */
    bool isVisibleBelow(const juce::Component& component, const juce::Component* stop)
    {
        for (auto* c = &component; c != nullptr && c != stop; c = c->getParentComponent())
            if (! c->isVisible())
                return false;

        return true;
    }

    /** `navigable`'s role, treating a null one as Transparent. */
    Navigable::Role roleOf(const Navigable* navigable)
    {
        return navigable != nullptr ? navigable->getNavigationRole() : Navigable::Role::Transparent;
    }
}

NavigationController::NavigationController(Navigable& rootToUse)
    : root(rootToUse)
{
    juce::Desktop::getInstance().addFocusChangeListener(this);
}

NavigationController::~NavigationController()
{
    juce::Desktop::getInstance().removeFocusChangeListener(this);
}

NavigationTarget NavigationController::getSelection() const
{
    return { dynamic_cast<Navigable*>(selected.getComponent()), selectedSubItem };
}

void NavigationController::setEnabled(const bool shouldBeEnabled)
{
    if (enabled == shouldBeEnabled)
        return;

    endAdjust();
    enabled = shouldBeEnabled;
    notifyChanged();
}

bool NavigationController::isRootChild(const NavigationTarget target) const
{
    return target.navigable != nullptr && target.navigable != &root && parentLevelOf(target) == &root;
}

int NavigationController::pickSpatial(const std::vector<juce::Rectangle<int>>& candidates, const int fromIndex,
                                      const Direction direction)
{
    if (fromIndex < 0 || fromIndex >= (int) candidates.size())
        return -1;

    const bool horizontal = direction == Direction::Left || direction == Direction::Right;
    const int sign = (direction == Direction::Right || direction == Direction::Down) ? 1 : -1;

    const auto mainStart  = [horizontal](const juce::Rectangle<int>& r) { return horizontal ? r.getX() : r.getY(); };
    const auto mainEnd    = [horizontal](const juce::Rectangle<int>& r) { return horizontal ? r.getRight() : r.getBottom(); };
    const auto crossStart = [horizontal](const juce::Rectangle<int>& r) { return horizontal ? r.getY() : r.getX(); };
    const auto crossEnd   = [horizontal](const juce::Rectangle<int>& r) { return horizontal ? r.getBottom() : r.getRight(); };

    // Centres doubled, so an odd size compares exactly instead of rounding two centres onto one pixel.
    const auto mainCentre  = [&](const juce::Rectangle<int>& r) { return mainStart(r) + mainEnd(r); };
    const auto crossCentre = [&](const juce::Rectangle<int>& r) { return crossStart(r) + crossEnd(r); };

    const auto& origin = candidates[(size_t) fromIndex];

    int best = -1;
    std::tuple<int, int, int, int> bestRank {};

    for (int i = 0; i < (int) candidates.size(); ++i)
    {
        if (i == fromIndex)
            continue;

        const auto& candidate = candidates[(size_t) i];

        if (sign * (mainCentre(candidate) - mainCentre(origin)) <= 0)
            continue;

        const int overlap = std::min(crossEnd(candidate), crossEnd(origin))
                          - std::max(crossStart(candidate), crossStart(origin));

        const int leadingGap = std::max(0, sign > 0 ? mainStart(candidate) - mainEnd(origin)
                                                    : mainStart(origin) - mainEnd(candidate));

        const int crossGap = std::max(0, std::max(crossStart(candidate) - crossEnd(origin),
                                                  crossStart(origin) - crossEnd(candidate)));

        // Lowest first: sharing the row or column beats being near, nearness weighs a sideways gap
        // double, then the straighter line wins, then declared order breaks a true tie.
        const auto rank = std::make_tuple(overlap >= 1 ? 0 : 1,
                                          leadingGap + 2 * crossGap,
                                          std::abs(crossCentre(candidate) - crossCentre(origin)),
                                          i);

        if (best < 0 || rank < bestRank)
        {
            best = i;
            bestRank = rank;
        }
    }

    return best;
}

juce::Rectangle<int> NavigationController::localBoundsOf(const NavigationTarget target)
{
    if (target.navigable == nullptr)
        return {};

    if (target.subItem >= 0)
        return target.navigable->getNavigationSubItemBounds(target.subItem);

    return target.navigable->asNavigableComponent().getLocalBounds();
}

void NavigationController::revealInViewports(juce::Component& component, const juce::Rectangle<int> localArea)
{
    for (auto* parent = component.getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
    {
        auto* viewport = dynamic_cast<juce::Viewport*>(parent);

        if (viewport == nullptr)
            continue;

        auto* viewed = viewport->getViewedComponent();

        if (viewed == nullptr || ! viewed->isParentOf(&component))
            continue;

        const auto area = viewed->getLocalArea(&component, localArea);
        const auto view = viewport->getViewArea();

        // Centred and clamped, so the view holds still until the selection crosses the middle and
        // lets it drift to the edge only at either end of the content.
        const int x = juce::jlimit(0, juce::jmax(0, viewed->getWidth() - view.getWidth()),
                                   area.getCentreX() - view.getWidth() / 2);
        const int y = juce::jlimit(0, juce::jmax(0, viewed->getHeight() - view.getHeight()),
                                   area.getCentreY() - view.getHeight() / 2);

        viewport->setViewPosition(x, y);
    }
}

std::vector<NavigationTarget> NavigationController::targetsOf(Navigable& level)
{
    std::vector<NavigationTarget> targets;

    for (int i = 0; i < level.getNavigationSubItemCount(); ++i)
        targets.push_back({ &level, i });

    auto& levelComponent = level.asNavigableComponent();

    for (auto* child : level.getNavigationChildren())
    {
        auto& childComponent = child->asNavigableComponent();

        // A region lists members it is not an ancestor of, so theirs is checked all the way up.
        const auto* stop = levelComponent.isParentOf(&childComponent) ? &levelComponent : nullptr;

        if (isVisibleBelow(childComponent, stop))
            targets.push_back({ child, -1 });
    }

    return targets;
}

std::vector<Navigable*> NavigationController::pathTo(Navigable& rootToSearch, const NavigationTarget target)
{
    std::vector<Navigable*> path;

    const std::function<bool(Navigable&)> search = [&](Navigable& level)
    {
        path.push_back(&level);
        const auto targets = targetsOf(level);

        for (const auto& t : targets)
            if (t == target)
                return true;

        for (const auto& t : targets)
            if (t.subItem < 0 && t.navigable != &level && roleOf(t.navigable) == Navigable::Role::Level
                && search(*t.navigable))
                return true;

        path.pop_back();
        return false;
    };

    search(rootToSearch);
    return path;
}

Navigable& NavigationController::rootFor(const NavigationTarget target) const
{
    if (target.navigable == nullptr || target.navigable == &root || ! pathTo(root, target).empty())
        return root;

    Navigable* outermost = nullptr;

    for (auto* c = &target.navigable->asNavigableComponent(); c != nullptr; c = c->getParentComponent())
    {
        auto* navigable = dynamic_cast<Navigable*>(c);

        if (navigable != nullptr && navigable != &root && roleOf(navigable) == Navigable::Role::Level)
            outermost = navigable;
    }

    return outermost != nullptr ? *outermost : root;
}

Navigable* NavigationController::parentLevelOf(const NavigationTarget target) const
{
    if (target.navigable == nullptr)
        return nullptr;

    auto& targetRoot = rootFor(target);

    if (target.navigable == &targetRoot && target.subItem < 0)
        return nullptr;

    const auto path = pathTo(targetRoot, target);
    return path.empty() ? nullptr : path.back();
}

Navigable* NavigationController::nearestNavigable(juce::Component* component)
{
    for (auto* c = component; c != nullptr; c = c->getParentComponent())
        if (auto* navigable = dynamic_cast<Navigable*>(c); roleOf(navigable) != Navigable::Role::Transparent)
            return navigable;

    return nullptr;
}

NavigationTarget NavigationController::resolvedSelection()
{
    auto* navigable = dynamic_cast<Navigable*>(selected.getComponent());

    if (navigable == nullptr)
    {
        selected = &root.asNavigableComponent();
        selectedSubItem = -1;
        return { &root, -1 };
    }

    if (! isVisibleBelow(*selected, nullptr))
    {
        for (auto* c = selected->getParentComponent(); c != nullptr; c = c->getParentComponent())
        {
            auto* ancestor = dynamic_cast<Navigable*>(c);

            if (roleOf(ancestor) != Navigable::Role::Transparent && isVisibleBelow(*c, nullptr))
            {
                select({ ancestor, -1 }, false);
                return { ancestor, -1 };
            }
        }

        select({ &root, -1 }, false);
        return { &root, -1 };
    }

    selectedSubItem = std::min(selectedSubItem, navigable->getNavigationSubItemCount() - 1);

    return { navigable, selectedSubItem };
}

void NavigationController::select(const NavigationTarget target, const bool takeFocus)
{
    if (target.navigable == nullptr)
        return;

    if (! (target == getSelection()))
        endAdjust();

    auto& component = target.navigable->asNavigableComponent();
    selected = &component;
    selectedSubItem = target.subItem;

    if (auto* parent = parentLevelOf(target))
        remember(*parent, target);

    if (takeFocus && component.isShowing())
    {
        // A stop that does not want focus would hand it on to a child, whose focus callback would
        // then re-seed the selection away from what was just chosen.
        if (target.navigable->takesFocusWhenSelected() && component.getWantsKeyboardFocus())
            component.grabKeyboardFocus();

        revealInViewports(component, localBoundsOf(target));
    }

    notifyChanged();
}

bool NavigationController::keyPressed(const juce::KeyPress& key)
{
    if (! enabled)
        return false;

    const int code = key.getKeyCode();
    const auto modifiers = key.getModifiers();

    const bool isArrow = code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey
                      || code == juce::KeyPress::upKey   || code == juce::KeyPress::downKey;

    const bool isNavigationKey = isArrow
                              || code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey
                              || code == juce::KeyPress::tabKey    || code == juce::KeyPress::returnKey
                              || code == juce::KeyPress::spaceKey  || code == juce::KeyPress::escapeKey;

    if (! isNavigationKey)
        return false;

    if (code == juce::KeyPress::escapeKey && mode != Mode::Adjusting)
        return false;

    if (isArrow && modifiers.isAltDown())
        return false;

    const auto selection = resolvedSelection();
    const bool fine = modifiers.isCtrlDown();

    if (mode == Mode::Adjusting)
    {
        if (isArrow)
        {
            const int dx = code == juce::KeyPress::rightKey ? 1 : (code == juce::KeyPress::leftKey ? -1 : 0);
            const int dy = code == juce::KeyPress::upKey    ? 1 : (code == juce::KeyPress::downKey ? -1 : 0);

            bool changed = false;

            // An armed modulator turns plain arrows into its depth, as it turns a plain drag into one.
            if (modifiers.isShiftDown() || selection.navigable->isModulationArmed())
                changed = selection.navigable->adjustModulation(dx + dy, fine);
            else if (selection.subItem >= 0)
                changed = selection.navigable->adjustNavigationSubItem(selection.subItem, dx, dy, fine);
            else
                changed = selection.navigable->adjust(dx, dy, fine);

            if (changed)
                selection.navigable->notifyAccessibilityValueChanged();

            // A moved sub-item carries its ring without its component moving.
            notifyChanged();
            return true;
        }

        if (code == juce::KeyPress::pageUpKey || code == juce::KeyPress::escapeKey)
        {
            endAdjust();
            return true;
        }

        if (code == juce::KeyPress::pageDownKey)
            return true;

        if (code == juce::KeyPress::tabKey)
            endAdjust();
    }

    if (isArrow)
    {
        const auto direction = code == juce::KeyPress::leftKey  ? Direction::Left
                             : code == juce::KeyPress::rightKey ? Direction::Right
                             : code == juce::KeyPress::upKey    ? Direction::Up
                                                                : Direction::Down;
        moveSpatially(direction);
        return true;
    }

    if (code == juce::KeyPress::tabKey)
    {
        moveLinearly(modifiers.isShiftDown() ? -1 : 1);
        return true;
    }

    if (code == juce::KeyPress::pageDownKey)
    {
        stepInward();
        return true;
    }

    if (code == juce::KeyPress::pageUpKey)
    {
        stepOutward();
        return true;
    }

    // Return or Space. Manual mode answers it with the stop's manual entry instead.
    if (manualInterceptor && manualInterceptor(selection.navigable->asNavigableComponent(),
                                               code == juce::KeyPress::returnKey && modifiers.isAltDown()))
    {
        notifyChanged();
        return true;
    }

    // The activated stop may destroy itself, so nothing below touches it.
    {
        const Navigable::ScopedKeyboardActivation activation;

        if (code == juce::KeyPress::returnKey && modifiers.isAltDown())
            selection.navigable->activateAlternative();
        else
            selection.navigable->activate();
    }

    notifyChanged();
    return true;
}

bool NavigationController::moveSpatially(const Direction direction)
{
    const auto selection = resolvedSelection();
    auto* parent = parentLevelOf(selection);

    if (parent == nullptr)
        return false;

    const auto targets = targetsOf(*parent);
    const auto found = std::find(targets.begin(), targets.end(), selection);

    if (found == targets.end())
        return false;

    auto& parentComponent = parent->asNavigableComponent();
    std::vector<juce::Rectangle<int>> bounds;

    for (const auto& t : targets)
        bounds.push_back(parentComponent.getLocalArea(&t.navigable->asNavigableComponent(), localBoundsOf(t)));

    const int picked = pickSpatial(bounds, (int) std::distance(targets.begin(), found), direction);

    if (picked < 0)
        return false;

    select(targets[(size_t) picked], true);
    return true;
}

bool NavigationController::moveLinearly(const int delta)
{
    const auto selection = resolvedSelection();
    auto* parent = parentLevelOf(selection);

    if (parent == nullptr)
        return false;

    const auto targets = targetsOf(*parent);
    const auto found = std::find(targets.begin(), targets.end(), selection);

    if (found == targets.end())
        return false;

    const int index = (int) std::distance(targets.begin(), found) + delta;

    if (index < 0 || index >= (int) targets.size())
        return false;

    select(targets[(size_t) index], true);
    return true;
}

bool NavigationController::stepInward()
{
    const auto selection = resolvedSelection();
    auto* navigable = selection.navigable;

    // Manual mode never edits a value, so it never adjusts one.
    if (selection.subItem >= 0)
    {
        if (manualInterceptor)
            return false;

        mode = Mode::Adjusting;
        notifyChanged();
        return true;
    }

    if (roleOf(navigable) == Navigable::Role::Level || navigable->getNavigationSubItemCount() > 0)
    {
        const auto targets = targetsOf(*navigable);

        if (targets.empty())
            return false;

        auto* levelComponent = &navigable->asNavigableComponent();

        for (const auto& entry : memory)
        {
            if (entry.level.getComponent() != levelComponent || entry.child == nullptr)
                continue;

            const NavigationTarget remembered { dynamic_cast<Navigable*>(entry.child.getComponent()), entry.subItem };

            if (std::find(targets.begin(), targets.end(), remembered) != targets.end())
            {
                select(remembered, true);
                return true;
            }
        }

        select(targets.front(), true);
        return true;
    }

    if (navigable->canAdjust() && ! manualInterceptor)
    {
        mode = Mode::Adjusting;
        notifyChanged();
        return true;
    }

    return false;
}

void NavigationController::cancelAdjust()
{
    endAdjust();
}

bool NavigationController::stepOutward()
{
    const auto selection = resolvedSelection();
    auto* parent = parentLevelOf(selection);

    if (parent == nullptr || parent == &rootFor(selection))
        return false;

    select({ parent, -1 }, true);
    return true;
}

void NavigationController::endAdjust()
{
    if (mode != Mode::Adjusting)
        return;

    mode = Mode::Navigating;

    if (auto* navigable = dynamic_cast<Navigable*>(selected.getComponent()))
        navigable->navigationAdjustEnded();

    notifyChanged();
}

void NavigationController::remember(Navigable& level, const NavigationTarget child)
{
    auto* levelComponent = &level.asNavigableComponent();
    auto* childComponent = &child.navigable->asNavigableComponent();

    memory.erase(std::remove_if(memory.begin(), memory.end(),
                                [](const Memory& entry) { return entry.level == nullptr; }),
                 memory.end());

    for (auto& entry : memory)
    {
        if (entry.level.getComponent() == levelComponent)
        {
            entry.child = childComponent;
            entry.subItem = child.subItem;
            return;
        }
    }

    memory.push_back({ levelComponent, childComponent, child.subItem });
}

void NavigationController::mousePressed(juce::Component* originalComponent)
{
    // A click ends adjusting even on the stop being adjusted, which select() alone would keep.
    endAdjust();

    if (auto* navigable = nearestNavigable(originalComponent))
    {
        const NavigationTarget target { navigable, navigable->getLastInteractedSubItem() };
        select(target, false);

        // The lowest level the press can reach, so arrows change what was clicked at once.
        const bool adjustable = target.subItem >= 0
                             || (roleOf(navigable) == Navigable::Role::Leaf && navigable->canAdjust());

        if (enabled && adjustable && ! manualInterceptor)
            mode = Mode::Adjusting;
    }

    notifyChanged();
}

void NavigationController::globalFocusChanged(juce::Component* focusedComponent)
{
    if (focusedComponent == nullptr || focusedComponent == selected.getComponent())
        return;

    // Focus that settled on a container of the selection says nothing new about where the user is.
    if (selected != nullptr && focusedComponent->isParentOf(selected.getComponent()))
        return;

    // Another editor's window, or anything else outside this tree, is not this controller's to follow.
    auto& rootComponent = root.asNavigableComponent();

    if (focusedComponent != &rootComponent && ! rootComponent.isParentOf(focusedComponent))
        return;

    auto* navigable = nearestNavigable(focusedComponent);

    if (navigable == nullptr || &navigable->asNavigableComponent() == selected.getComponent())
        return;

    select({ navigable, navigable->getLastInteractedSubItem() }, false);
}

void NavigationController::notifyChanged()
{
    if (onChanged)
        onChanged();
}

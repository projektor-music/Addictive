/*
  ==============================================================================

    WaveformViewComponent.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    The one type WaveformDisplayComponent holds its current view as, and the base every view of
    that block derives.

    It exists so the host can own whichever view is selected behind a single
    `std::unique_ptr`, without knowing what any of them draws. A view is handed the host's content
    box as its bounds and fills it; the host keeps the panel, the padding, the options button and
    the menu, and reads nothing a view holds.

    A view is deliberately NOT a PanelComponent. The host already paints the panel, and a second
    panel inside it would resolve and paint a second background and outline over the first -- the
    same reason the block's own config carries no background, outline or fixed size.

    **It declares no update(), refresh() or tick(), and that omission is the design rather than an
    oversight.** The views do not share a refresh mechanism: the computed view is driven by
    domain-state watches it registers itself, and the measured ones by their own timers. A
    base-class tick would be a contract two of the three could not honour, and a host calling it
    would be driving something that drives itself. The host switches views; it does not run them.

    Anything a view needs to be told is therefore declared on the concrete view, not here, and
    reached through the concrete type the host built.

    Threading: message thread only, as for any component.
*/
class WaveformViewComponent  : public BaseComponent
{
public:
    /** Virtual, so the host may destroy any view through a pointer to this base. */
    ~WaveformViewComponent() override = default;

protected:
    /**
        Protected rather than public: this class draws nothing and is never useful on its own, so
        only a derived view may construct it.
    */
    WaveformViewComponent() = default;
};

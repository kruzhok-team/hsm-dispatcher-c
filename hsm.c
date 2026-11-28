/* -----------------------------------------------------------------------------
 * The Cyberiada C/C++ simple dispatcher
 *
 * The C dispatcher header
 *
 * Based on the ideas of Miro Samek (https://state-machines.com)
 * Copyright (C) 2021 Artem Sereev <ksotar@yandex.ru>
 * Copyright (C) 2026 Alexey Fedoseev <aleksey@fedoseev.net>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see https://www.gnu.org/licenses/
 *
 * ----------------------------------------------------------------------------- */

#include "hsm.h"
#include <stddef.h>

const CybEvt standard_events[] = {
    {(CybSignal)(CYB_EMPTY_SIG)},
    {(CybSignal)(CYB_ENTRY_SIG)},
    {(CybSignal)(CYB_EXIT_SIG)},
    {(CybSignal)(CYB_INIT_SIG)},
};

CybState CybHsm_top(void *const me, const CybEvt *const event)
{
    (void)(me);
    (void)(event);

    return (CybState)(CYB_RET_IGNORED);
}

static void do_transition(CybHsm *me)
{
    CybStateHandler source = me->current_;
    CybStateHandler effective = me->effective_;
    CybStateHandler target = me->target_;

    while (source != effective) {
        source(me, &standard_events[CYB_EXIT_SIG]);
        source(me, &standard_events[CYB_EMPTY_SIG]);
        source = me->effective_;
    }

    if (source == target) {
        source(me, &standard_events[CYB_EXIT_SIG]);
        target(me, &standard_events[CYB_ENTRY_SIG]);

        me->current_ = target;
        me->effective_ = target;
        me->target_ = NULL;
        return;
    }

    CybStateHandler path[CYB_MAX_DEPTH];
    ptrdiff_t top = 0;
    ptrdiff_t lca = -1;

    path[0] = target;
	
    // Make the path from the current state to the most distant parent
    while (target != &CybHsm_top) {
        target(me, &standard_events[CYB_EMPTY_SIG]);
        target = me->effective_;
        path[++top] = target;

        if (target == source) { // Exit if came to the self
            lca = top;
            break;
        }
    }

    while (lca == -1) {
        // Exit from the states
        source(me, &standard_events[CYB_EXIT_SIG]);
        source(me, &standard_events[CYB_EMPTY_SIG]);
        source = me->effective_;

		// If the current state is the parent, stop the iteration
		// There is no situation when we do more than one iteration
        for (ptrdiff_t i = 0; i <= top; ++i) {
            if (path[i] == source) {
                lca = i;
                break;
            }
        }
    }

    target = path[lca];

    if (lca == 0) {
        target(me, &standard_events[CYB_ENTRY_SIG]);
    }

    for (ptrdiff_t i = lca - 1; i >= 0; --i) {
        target = path[i];
        target(me, &standard_events[CYB_ENTRY_SIG]);
    }

    me->current_ = target;
    me->effective_ = target;
    me->target_ = NULL;
}

void CybHsm_ctor(CybHsm *const me, CybStateHandler initial)
{
    me->current_ = initial;
    me->effective_ = initial;
    me->target_ = NULL;
}

void CybMsm_init(CybHsm *me, const CybEvt *const event)
{
    me->current_(me, event);

    me->effective_ = &CybHsm_top;
    do_transition(me);
}

CybState CybMsm_dispatch(CybHsm *me, const CybEvt *const event)
{
    CybState result = me->current_(me, event);

    while (result == CYB_RET_SUPER) {
        result = me->effective_(me, event);
    }

    switch (result) {
    case (CybState)(CYB_RET_TRAN):
        do_transition(me);
        break;
    case (CybState)(CYB_RET_HANDLED):
    case (CybState)(CYB_RET_UNHANDLED):
    case (CybState)(CYB_RET_IGNORED):
        me->effective_ = me->current_;
        break;
    default:
        break;
    }

    return result;
}

CybState CybMsm_simple_dispatch(CybHsm *me, CybSignal signal)
{
    const CybEvt event = {signal};
    return CybMsm_dispatch(me, &event);
}

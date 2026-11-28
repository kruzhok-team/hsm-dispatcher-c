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

static const CybEvt standard_events[CYB_USER_SIG] = {
    {(CybSignal)(CYB_EMPTY_SIG)},
    {(CybSignal)(CYB_ENTRY_SIG)},
    {(CybSignal)(CYB_EXIT_SIG)},
    {(CybSignal)(CYB_INIT_SIG)},
    {(CybSignal)(CYB_VERTEX_SIG)},
};

CybErrorHandler CybHsm_on_error = NULL;

void CybHsm_error(void *const me, int code)
{
    if (CybHsm_on_error != NULL) {
        CybHsm_on_error((CybHsm *)me, code);
    }
}

CybState CybHsm_top(void *const me, const CybEvt *const event)
{
    (void)(me);
    (void)(event);

    return (CybState)(CYB_RET_IGNORED);
}

static void set_current(CybHsm *me, CybStateHandler state)
{
    me->current_ = state;
    me->effective_ = state;
    me->target_ = NULL;
}

// Leave the states up to the common ancestor of the source and the target,
// enter the states down to the target; 0 on success
static int do_transition(CybHsm *me)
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
        set_current(me, target);
        return 0;
    }

    CybStateHandler path[CYB_MAX_DEPTH];
    const ptrdiff_t path_size = (ptrdiff_t)(sizeof(path) / sizeof(path[0]));
    ptrdiff_t top = 0;
    ptrdiff_t lca = -1;

    path[0] = target;

    // Make the path from the target to the most distant parent
    while (target != &CybHsm_top) {
        target(me, &standard_events[CYB_EMPTY_SIG]);
        target = me->effective_;
        if (top + 1 >= path_size) {
            CybHsm_error(me, CYB_ERR_DEPTH);
            set_current(me, source);
            return -1;
        }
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

        // If the current state is on the path, it is the common ancestor
        for (ptrdiff_t i = 0; i <= top; ++i) {
            if (path[i] == source) {
                lca = i;
                break;
            }
        }
    }

    // lca == 0: the target encloses the source, the transition is local and
    // the target is not entered again (PNST 1044, 6.3.2)
    for (ptrdiff_t i = lca - 1; i >= 0; --i) {
        path[i](me, &standard_events[CYB_ENTRY_SIG]);
    }

    set_current(me, path[0]);
    return 0;
}

// Take the transition, then the initial transitions of the entered state:
// a composite state or a choice answers CYB_INIT_SIG with Q_TRAN()
static void transition(CybHsm *me)
{
    if (do_transition(me) == 0) {
        while (me->current_(me, &standard_events[CYB_INIT_SIG]) == (CybState)(CYB_RET_TRAN)) {
            me->effective_ = me->current_;
            if (do_transition(me) != 0) {
                break;
            }
        }
    }
    me->effective_ = me->current_;
}

void CybHsm_ctor(CybHsm *const me, CybStateHandler initial)
{
    set_current(me, initial);
    me->busy_ = 0;
}

void CybMsm_init(CybHsm *me, const CybEvt *const event)
{
    if (me->busy_) {
        CybHsm_error(me, CYB_ERR_REENTRY);
        return;
    }
    me->busy_ = 1;

    me->current_(me, event);

    me->effective_ = &CybHsm_top;
    transition(me);

    me->busy_ = 0;
}

CybState CybMsm_dispatch(CybHsm *me, const CybEvt *const event)
{
    if (me->busy_) {
        CybHsm_error(me, CYB_ERR_REENTRY);
        return (CybState)(CYB_RET_IGNORED);
    }
    me->busy_ = 1;

    CybState result = me->current_(me, event);

    while (result == CYB_RET_SUPER) {
        result = me->effective_(me, event);
    }

    switch (result) {
    case (CybState)(CYB_RET_TRAN):
        transition(me);
        break;
    case (CybState)(CYB_RET_HANDLED):
    case (CybState)(CYB_RET_UNHANDLED):
    case (CybState)(CYB_RET_IGNORED):
        me->effective_ = me->current_;
        break;
    default:
        break;
    }

    me->busy_ = 0;
    return result;
}

CybState CybMsm_simple_dispatch(CybHsm *me, CybSignal signal)
{
    const CybEvt event = {signal};
    return CybMsm_dispatch(me, &event);
}

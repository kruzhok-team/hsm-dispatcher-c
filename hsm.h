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

#ifndef HSM_H
#define HSM_H

#include <stdint.h>

// The deepest nesting of states, the top state included; a build may override it
#ifndef CYB_MAX_DEPTH
#define CYB_MAX_DEPTH 8
#endif

typedef int CybSignal;
typedef int CybState;

typedef struct {
    CybSignal sig;
} CybEvt;

typedef CybState (*CybStateHandler)(void *const me, const CybEvt *const event);

enum {
    CYB_EMPTY_SIG = 0,
    CYB_ENTRY_SIG,
    CYB_EXIT_SIG,
    CYB_INIT_SIG,
    CYB_VERTEX_SIG,
    CYB_USER_SIG,
};

enum {
    CYB_RET_SUPER,
    CYB_RET_UNHANDLED,
    CYB_RET_HANDLED,
    CYB_RET_IGNORED,
    CYB_RET_TRAN,
};

// The errors reported through CybHsm_on_error
enum {
    CYB_ERR_DEPTH = 1,  // a transition path deeper than CYB_MAX_DEPTH
    CYB_ERR_REENTRY,    // a dispatch while the machine is dispatching
    CYB_ERR_CHOICE,     // a choice without a true branch (raised by the handler)
};

typedef struct {
    CybStateHandler current_;
    CybStateHandler effective_;
    CybStateHandler target_;
    int busy_;
} CybHsm;

typedef void (*CybErrorHandler)(CybHsm *const me, int code);

#define CYB_MSM_UPCAST(me) ((CybHsm *)(me))
#define CYB_STATE_CAST(handler) ((CybStateHandler)(handler))

#define CYB_UNHANDLED() ((CybState)(CYB_RET_UNHANDLED))
#define CYB_HANDLED() ((CybState)(CYB_RET_HANDLED))
#define Q_TRAN(target) \
    ((CYB_MSM_UPCAST(me))->target_ = CYB_STATE_CAST(target),	\
	 (CybState)(CYB_RET_TRAN))
#define Q_SUPER(super)											\
    ((CYB_MSM_UPCAST(me))->effective_ = CYB_STATE_CAST(super),	\
	 (CybState)(CYB_RET_SUPER))

#define CYB_MSM_INIT(me, event) (CybMsm_init(me, event))
#define CYB_MSM_DISPATCH(me, event) (CybMsm_dispatch(me, event))

// Macro to simple dispatch calls with signal only
#define SIMPLE_DISPATCH(me_, sig_) \
        do { CybEvt e_; e_.sig = sig_##_SIG; CYB_MSM_DISPATCH(me_, &e_); } while (0)
// Macro to simple dispatch calls with signal only
#define SIGNAL_DISPATCH(me_, sig_) \
        do { CybEvt e_; e_.sig = sig_; CYB_MSM_DISPATCH(me_, &e_); } while (0)  
// Macro with clear name
#define PASS_EVENT_TO(obj_)							\
        do { CYB_MSM_DISPATCH(obj_, e);  } while (0)  

#ifdef __cplusplus
extern "C" {
#endif

CybState CybHsm_top(void *const me, const CybEvt *const event);
void CybHsm_ctor(CybHsm *const me, CybStateHandler initial);
void CybMsm_init(CybHsm *me, const CybEvt *const event);
CybState CybMsm_dispatch(CybHsm *me, const CybEvt *const event);
CybState CybMsm_simple_dispatch(CybHsm *me, CybSignal signal);

// The error hook, NULL by default
extern CybErrorHandler CybHsm_on_error;
void CybHsm_error(void *const me, int code);

#ifdef __cplusplus
}
#endif

#endif

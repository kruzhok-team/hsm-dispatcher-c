/* -----------------------------------------------------------------------------
 * The Cyberiada C/C++ simple dispatcher
 *
 * The dispatcher test: the transitions of a hand-written machine and their traces
 *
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

/*
 * The machine (built with CYB_MAX_DEPTH 4):
 *
 *   A                      RESET/ -> A, NEST/ (a nested dispatch)
 *     initial -> A1
 *     A1                   GO_A2/ -> A2, SELF/ -> A1, CH/ act1 -> C
 *     C (choice)           [flag]/ act2 -> B, [else]/ -> A2
 *     A2
 *       initial -> A21
 *       A21                UP/ -> A, OUT/ -> B
 *         A211
 *   B                      BACK/ -> A, BACK2/ -> A21, DEEP/ -> A211
 */

#include <stdio.h>
#include <string.h>

#include "hsm.h"

enum {
    GO_A2_SIG = CYB_USER_SIG,
    UP_SIG,
    SELF_SIG,
    RESET_SIG,
    CH_SIG,
    OUT_SIG,
    BACK_SIG,
    BACK2_SIG,
    DEEP_SIG,
    NEST_SIG,
    NOTHING_SIG,
};

static CybHsm machine;
static char trace[1024];
static int flag;

static void log_step(const char *step)
{
    size_t used = strlen(trace);
    snprintf(trace + used, sizeof(trace) - used, "%s%s", used ? " " : "", step);
}

static void on_error(CybHsm *const me, int code)
{
    char buffer[16];
    (void)(me);
    snprintf(buffer, sizeof(buffer), "error:%d", code);
    log_step(buffer);
}

static CybState st_A(void *const me, const CybEvt *const e);
static CybState st_A1(void *const me, const CybEvt *const e);
static CybState ch_C(void *const me, const CybEvt *const e);
static CybState st_A2(void *const me, const CybEvt *const e);
static CybState st_A21(void *const me, const CybEvt *const e);
static CybState st_A211(void *const me, const CybEvt *const e);
static CybState st_B(void *const me, const CybEvt *const e);

static CybState initial(void *const me, const CybEvt *const e)
{
    if (e->sig == CYB_INIT_SIG) {
        return Q_TRAN(&st_A);
    }
    return Q_SUPER(&CybHsm_top);
}

static CybState st_A(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("A:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("A:exit");
        return CYB_HANDLED();
    case CYB_INIT_SIG:
        return Q_TRAN(&st_A1);
    case RESET_SIG:
        return Q_TRAN(&st_A);
    case NEST_SIG:
        if (CybMsm_simple_dispatch((CybHsm *)me, SELF_SIG) != (CybState)(CYB_RET_IGNORED)) {
            log_step("nested-dispatch-accepted");
        }
        return CYB_HANDLED();
    }
    return Q_SUPER(&CybHsm_top);
}

static CybState st_A1(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("A1:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("A1:exit");
        return CYB_HANDLED();
    case GO_A2_SIG:
        return Q_TRAN(&st_A2);
    case SELF_SIG:
        return Q_TRAN(&st_A1);
    case CH_SIG:
        log_step("act1");
        return Q_TRAN(&ch_C);
    }
    return Q_SUPER(&st_A);
}

static CybState ch_C(void *const me, const CybEvt *const e)
{
    if (e->sig == CYB_INIT_SIG) {
        if (flag) {
            log_step("act2");
            return Q_TRAN(&st_B);
        }
        return Q_TRAN(&st_A2);
    }
    return Q_SUPER(&st_A);
}

static CybState st_A2(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("A2:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("A2:exit");
        return CYB_HANDLED();
    case CYB_INIT_SIG:
        return Q_TRAN(&st_A21);
    }
    return Q_SUPER(&st_A);
}

static CybState st_A21(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("A21:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("A21:exit");
        return CYB_HANDLED();
    case UP_SIG:
        return Q_TRAN(&st_A);
    case OUT_SIG:
        return Q_TRAN(&st_B);
    }
    return Q_SUPER(&st_A2);
}

static CybState st_A211(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("A211:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("A211:exit");
        return CYB_HANDLED();
    }
    return Q_SUPER(&st_A21);
}

static CybState st_B(void *const me, const CybEvt *const e)
{
    switch (e->sig) {
    case CYB_ENTRY_SIG:
        log_step("B:entry");
        return CYB_HANDLED();
    case CYB_EXIT_SIG:
        log_step("B:exit");
        return CYB_HANDLED();
    case BACK_SIG:
        return Q_TRAN(&st_A);
    case BACK2_SIG:
        return Q_TRAN(&st_A21);
    case DEEP_SIG:
        return Q_TRAN(&st_A211);
    }
    return Q_SUPER(&CybHsm_top);
}

typedef struct {
    const char *name;
    CybSignal sig;
    int flag;
    const char *expected;
} Step;

static const Step steps[] = {
    {"nested initial",        GO_A2_SIG,   0, "A1:exit A2:entry A21:entry"},
    {"local to the ancestor", UP_SIG,      0, "A21:exit A2:exit A1:entry"},
    {"self",                  SELF_SIG,    0, "A1:exit A1:entry"},
    {"inherited self",        RESET_SIG,   0, "A1:exit A:exit A:entry A1:entry"},
    {"choice, out",           CH_SIG,      1, "act1 A1:exit act2 A:exit B:entry"},
    {"into the depth",        BACK2_SIG,   0, "B:exit A:entry A2:entry A21:entry"},
    {"out of the depth",      OUT_SIG,     0, "A21:exit A2:exit A:exit B:entry"},
    {"too deep",              DEEP_SIG,    0, "error:1"},
    {"alive after an error",  BACK_SIG,    0, "B:exit A:entry A1:entry"},
    {"choice, else",          CH_SIG,      0, "act1 A1:exit A2:entry A21:entry"},
    {"nested dispatch",       NEST_SIG,    0, "error:2"},
    {"ignored",               NOTHING_SIG, 0, ""},
    {"still in A21",          UP_SIG,      0, "A21:exit A2:exit A1:entry"},
};

static int check(const char *name, const char *expected)
{
    if (strcmp(trace, expected) != 0) {
        printf("FAIL %s\n  expected: %s\n  got:      %s\n", name, expected, trace);
        return 1;
    }
    printf("ok   %s\n", name);
    return 0;
}

int main(void)
{
    int failures = 0;
    CybEvt init_event;

    CybHsm_on_error = &on_error;
    init_event.sig = CYB_INIT_SIG;
    CybHsm_ctor(&machine, CYB_STATE_CAST(&initial));
    CybMsm_init(&machine, &init_event);
    failures += check("initial", "A:entry A1:entry");

    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        trace[0] = '\0';
        flag = steps[i].flag;
        CybMsm_simple_dispatch(&machine, steps[i].sig);
        failures += check(steps[i].name, steps[i].expected);
    }

    return failures ? 1 : 0;
}

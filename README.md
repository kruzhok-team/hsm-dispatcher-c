# Simple HSM Dispatcher for C Language

The HSM dispatcher of the Cyberiada project that runs Hierarchical State Machine diagrams
stored in the CyberiadaML-GraphML format in C language. The dispatcher used by C/C++
code generators of the Cyberiada Project.

The dispatcher was based on the ideas of Miro Samek (https://state-machines.com) and
rewritten by Artem Sereev and Alexey Fedoseev.

The code is distributed under the GNU Lesser General Public License (version 3).

## The Machine

A state is a handler function: it answers the events and names its parent.

```
 application / HAL         hsm.c                              the state handlers
 +----------------+        +---------------------------+      +--------------------+
 | CybMsm_init    | -----> | the initial handler       | ---> | Q_TRAN(&first)     |
 | CybMsm_dispatch| -evt-> | current state, its parents| ---> | CYB_HANDLED(),     |
 |                |        |   (Q_SUPER chain)         |      | Q_TRAN(), Q_SUPER()|
 |                |        | transition():             |      |                    |
 |                |        |   exit, entry, then       | ---> | CYB_EXIT_SIG,      |
 |                |        |   CYB_INIT_SIG to the     |      | CYB_ENTRY_SIG,     |
 |                |        |   entered state           |      | CYB_INIT_SIG       |
 +----------------+        +---------------------------+      +--------------------+
```

The semantics:

* a handler runs the behaviour of a transition and returns `Q_TRAN(target)`;
  the dispatcher then leaves the states up to the common ancestor and enters
  the states down to the target: the behaviour precedes the exits
  (`actionFirst`);
* an event a state does not take goes to its parent (`Q_SUPER(parent)`);
  an event taken by a state does not;
* after a transition the dispatcher sends `CYB_INIT_SIG` to the entered state
  and repeats while it answers `Q_TRAN()`: the initial transitions of the
  composite states; a choice pseudostate is a handler answering
  `CYB_INIT_SIG` with the transition of its true branch, so it is resolved
  after the exits of the first segment;
* a transition to the state itself leaves and enters it; a transition
  between a composite state and its substate is local, the composite state is
  not left (PNST 1044-2025, 6.3.2);
* an event is processed to completion; this is the contract of the caller, as
  in the event loop of M. Samek (PSiCC2, 2.2.8, 6.3.3): the next event is
  dispatched from the loop after `CybMsm_dispatch()` returns, never from a
  handler or an interrupt - an event raised there is kept (a flag, a queue)
  until the loop takes it.

## The Interface

* `CybHsm_ctor(me, initial)` - the machine with its initial handler;
* `CybMsm_init(me, event)` - the initial transition: the initial handler gets
  `event` and answers `Q_TRAN()`;
* `CybMsm_dispatch(me, event)`, `CybMsm_simple_dispatch(me, signal)` - one
  event, the result: `CYB_RET_HANDLED`, `CYB_RET_TRAN`, `CYB_RET_IGNORED`;
* `SIGNAL_DISPATCH(me, signal)` - the same as a statement;
* `CybHsm_on_error` - the hook of the broken contracts, `NULL` by default
  (the role of `Q_onAssert()` in PSiCC2, 6.7): `CYB_ERR_DEPTH` (a path deeper
  than `CYB_MAX_DEPTH`, 8 unless defined at the build), `CYB_ERR_CHOICE`
  (raised by a choice handler without a true branch).

## Tests

    cmake -B build && cd build && ctest

The test drives a hand-written machine through the initial, nested initial,
self, local, inherited and choice transitions and the depth guard, and
compares the traces.

## Installation

    cmake -B build && cd build && cpack -G DEB

The package installs `hsm.c` and `hsm.h` into `/usr/share/hsm-dispatcher-c`,
where the code generators (`hsm-to-c`) take them. Where there are no Debian
packages `pip wheel .` makes the wheel that installs them under the Python prefix.

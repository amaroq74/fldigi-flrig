# flrig developer guide

Transceiver driver development and mutex synchronization architecture — 27 November 2026

## 1. Purpose and scope

This guide is intended for experienced C++ programmers and coding agents
adding a transceiver or modifying an existing driver. It describes the
interfaces and ownership contracts of the current development source baseline.
The source tree remains authoritative: inspect the actual virtual methods,
callers and protocol implementation before changing code.

flrig coordinates operator controls, serial polling, XML-RPC socket clients and
transceiver-specific drivers. These paths share operating state and may
request radio operations concurrently. The code separates serialization of transceiver communications from protection of application state. The objective is coherent cached state, fewer redundant CAT requests, and preservation of established radio-specific behavior.

This document describes the synchronization architecture. It is not a declaration that all shared objects in flrig are race-free. New contributions must preserve
its locking contracts and examine the ownership of any additional state.

## 2. Driver and application boundaries

A transceiver driver is a class derived from `rigbase`, declared in a
manufacturer-specific header under `src/include/` and implemented in a matching
`.cxx` file. It implements the radio's control protocol. Application code
selects a driver through the registry in `src/rigs/rigs.cxx`.

Choose the smallest suitable include:

| Header | Use it when | Avoid it when |
| --- | --- | --- |
| `rigbase.h` | Declaring a derived class or using only the common rig interface | Application globals are not needed |
| `rig_support.h` | A `.cxx` driver needs one of the limited application services below | The driver needs only `rigbase` |
| `support.h` | A justified legacy driver genuinely depends on broader application services | Merely to make an undeclared symbol compile.  Unnecessary inclusion of support.h can cause unexpected recompilation of your driver code. |

`rig_support.h` includes `rigbase.h`. Do not add general-purpose application
functions to it just to satisfy a single transceiver. Prefer a direct include
for an ordinary library dependency, or a narrowly scoped declaration in the
implementation file for an exceptional application dependency. Verify the
signature against its definition.

### Functions and objects available through `rig_support.h`

| Declaration | Intended use |
| --- | --- |
| `XCVR_STATE *vfo` | State of currently selected VFO, ; use when a specific transceiver is no a target for read/write access. It is not a synchronization interface |
| `cached_vfo_state(bool)` | Obtain a synchronized application VFO snapshot |
| `publish_vfo_bandwidth(bool, int)` | Publish one application bandwidth field |
| `publish_vfo_frequency(bool, unsigned long long)` | Publish one application frequency field |
| `update_progress(int)` | Report progress during an applicable rig operation, used during application start/stop |
| `Cserial *RigSerial` | Existing shared serial connection, when a driver requires direct serial facilities |
| `break_in_label(const char *)` | Update the break-in control label |
| `noise_blanker_label(const char *, int on = 0)` | Update noise-blanker label/state indication |
| `noise_reduction_label(const char *, int on = 0)` | Update noise-reduction label/state indication |
| `auto_notch_label(const char *, int on = 0)` | Update automatic-notch label/state indication |
| `highlight_vfo(void *)` | Existing VFO highlighting callback |
| `updateBandwidthControl(void *)` | Existing bandwidth UI callback |

These are **application services**, not virtual methods of `rigbase`.
Call them only when the radio operation requires that corresponding application
behavior. In particular, do not change UI widgets directly from a CAT worker
thread. Where an existing callback is designed for FLTK dispatch, use the
established `Fl::awake(callback, data)` pattern; do not assume that every
function listed above is safe to invoke from any thread.

`src/include/xcvr_state.h` defines `XCVR_STATE`; `rigbase.h` includes it
and defines `VFOQUEUE`. Driver-owned `A` and `B` are distinct from the
application cache. The legacy `vfo` pointer is not a synchronization API.
Use the synchronized cache accessors described below when application state
is required; do not introduce driver-local locks for application state.

### Deliberate exceptions

`src/rigs/tentec/TT550.cxx` retains `support.h`: the TT550 is a headless
transceiver whose operator interface is provided by flrig, including controls
and metering. `src/rigs/rigbase.cxx` also retains `support.h` because it
implements common rig/application services. These are not examples to copy
for a normal new transceiver.

## 3. State and ownership

`src/include/xcvr_state.h` defines `XCVR_STATE`, a copyable value containing
frequency (`freq`), mode (`imode`), bandwidth (`iBW`), filter settings,
source (`src`), split and other operating controls. Source identifiers are
`UI`, `XML`, `SRVR` and `RIG`. They describe origin, not lock ownership.

`src/support/support.cxx` defines `vfoA`, `vfoB` and the active pointer
`vfo`. The pointer is not an independent copy of the active state. A copied
pointer does not protect the object it references. Copy values while holding
the appropriate lock. `xcvr_vfoA` and `xcvr_vfoB` are separate saved radio
state used for restoration; do not confuse them with the live cache.

There are three distinct representations of operating state:

- Application cache: `vfoA`, `vfoB`, and the active pointer `vfo`.
- Driver state: the selected rig, its `inuse` member, driver-specific cached
  values and the actual radio. A cached value is not necessarily a fresh
  hardware observation.
- XML-RPC freshness state: `xml_A` and `xml_B`, of type `XML_DATA`, declared
  in `src/include/xml_server.h`. Frequency, mode, bandwidth and PTT have
  separate timestamps and stale tests using `TOD_STALE`.

Do not assume that publishing an application cache value automatically
updates XML timestamps or that a fresh timestamp proves hardware agreement.

## 4. Mutex contracts

The declarations and lock-order contract are in `src/include/rig.h`;
mutex definitions are in `src/main.cxx`.

| Mutex | Responsibility |
| --- | --- |
| `mutex_xio` | Serialize transceiver communications and compound CAT operations, including temporary VFO selection and restoration. Formerly `mutex_serial`. |
| `mutex_xcvr_state` | Short critical sections for shared application VFO snapshots, publication and active pointer updates. |
| `mutex_replystr` | Existing response-buffer synchronization; not a substitute for transaction serialization. |
| Other existing mutexes | Retain their own queue, PTT, XML-RPC, service-request and tracing responsibilities. Audit their call paths before introducing nesting. |

When both principal mutexes are required, the mandatory order is:

```text
mutex_xio
    mutex_xcvr_state
```

Never acquire or wait for `mutex_xio` while holding `mutex_xcvr_state`.
Never hold the state lock across CAT I/O, sleeps, FLTK calls, XML cache
notifications or formatting that calls into the driver. Keep state critical
sections short. Do not recursively acquire either mutex. A lock protects a
shared field only when its competing readers and writers obey the same
ownership contract (or are otherwise proven not to run concurrently).

### RAII guards and diagnostics

Use `guard_lock` (`src/include/threads.h`, `src/support/threads.cxx`) with a
lexical scope and a meaningful trace label. It is noncopyable. The current
implementation tries to acquire the mutex up to 1000 times, sleeping 1 ms
between busy results; acquisition failure is fatal. The constructor's
optional timeout argument (default 500 ms) is a diagnostic threshold for
elapsed time, not the acquisition retry limit. The destructor traces elapsed
time and releases the mutex. Elapsed time includes acquisition waiting and
is not a precise measurement of critical-section execution time alone.

Do not suppress lock failures or continue protected work without the lock.
A long-lock diagnostic warrants investigation, not automatic removal of the
lock. Do not call normal radio-restoring shutdown from a fatal lock path.

## 5. Implementation patterns

Examples below are illustrative fragments, not new functions to paste into
every driver. Preserve the enclosing function's existing error handling,
CAT sequence, notification order and thread ownership.

### Snapshot before use

```cpp
XCVR_STATE cached;
{
	guard_lock state(&mutex_xcvr_state, "VFO A snapshot");
	cached = vfoA;
}
// Use cached.freq, cached.imode and cached.iBW outside the lock.
```

Copy related fields in one critical section. Reading mode and bandwidth
under separate locks can produce a combination that never existed. For an
active-VFO operation that also depends on hardware selection, establish
selection under `mutex_xio` before taking the state snapshot.

### Readback and publication

```cpp
{
	guard_lock serial(&mutex_xio, "VFO A readback");
	const int mode = selrig->get_modeA();
	const int bw = selrig->get_bwA();
	{
		guard_lock state(&mutex_xcvr_state, "VFO A publish");
		vfoA.imode = mode;
		vfoA.iBW = bw;
	}
	xml_A.update_mode(mode);
	xml_A.update_bw(bw);
}
```

This example assumes A is a valid read target and the existing driver
contract permits these reads in this order. Real operations must respect
active/inactive VFO behavior and readback validity. Do not publish a failed
read as a successful hardware observation. Update only fields owned by the
operation; avoid replacing an entire stale snapshot over unrelated changes.
Perform UI notification after releasing the state lock, using the established
FLTK callback mechanism when called from a worker thread.

### Avoid redundant transactions

Explicit VFO frequency setters in `src/server/xml_server.cxx` use
`xml_cached_vfo_freq(bool use_b)` for protected comparisons. Where a fast
path precedes acquisition of `mutex_xio`, recheck the cache after acquiring
that mutex before issuing a SET. Active-VFO setters establish the active
selection under the I/O mutex. Preserve the return contract of verified
methods: cached equality can satisfy an existing fast path, but it is not
proof of a new CAT readback. Do not silently change verification semantics.

### Driver-facing cache interface

`src/include/rig_support.h` exposes:

```cpp
extern XCVR_STATE cached_vfo_state(bool use_b);
extern void publish_vfo_bandwidth(bool use_b, int bandwidth);
extern void publish_vfo_frequency(bool use_b,
	unsigned long long frequency);
```

`false` selects A; `true` selects B. Implementations acquire the state mutex
internally. Do not call them while already holding it. They do not acquire
`mutex_xio`, issue CAT commands, select a VFO or update XML timestamps.
Use them where their single-field or snapshot contract is sufficient.
Multi-field publication requiring coherence belongs in one state critical
section, not a sequence of independent accessor calls.

### Already-locked helpers

`serviceXCVR()` acquires `mutex_xio` before dispatching queued operations.
A UI callback that independently acquires the same mutex must not be called
from that path. The Elecraft copy routines illustrate the separation:
`K3_A2B()` calls `K3_A2B_locked()` and `cb_KX3_A2B()` calls
`cb_KX3_A2B_locked()`. The locked helpers require the caller to own
`mutex_xio`; they acquire the state lock only for cache work. Preserve this
precondition when adding callers.

## 6. Thread and operation boundaries

- The serial worker (`serial_thread_loop()` in `support/support.cxx`)
  performs polling and services requests. `serviceXCVR()` serializes queued
  VFO and PTT operations. Do not assume that a queue lock also protects CAT
  or VFO state.
- XML-RPC handlers (`server/xml_server.cxx`) may operate concurrently with
  polling and UI callbacks. Use coherent snapshots and preserve selection,
  SET, readback and restoration as one serialized radio operation where
  required.
- FLTK callbacks may initiate radio operations or display cached state.
  Capture values before changing widgets; use existing `Fl::awake()` paths
  for worker-to-UI notification. Do not infer that all legacy UI accesses
  have been converted to main-thread dispatch.
- Peripheral and specialized paths (TMATE2, FSK, Elecraft controls, fake
  split and PTT) must follow the same ownership rules. A different entry
  point does not justify a different lock order.

## 7. Radio-specific CAT behavior

The common layer defines application semantics, not a universal CAT
sequence. Preserve driver-specific selection, command ordering, delays,
readbacks and restoration. For example, the FT-891 and FTdx10 update helpers
require mode before frequency because changing mode can affect frequency.
Do not normalize all drivers to that order: other rigs have different
requirements. Preserve existing order in copy, swap, band selection and
initialization paths, including the Elecraft helpers.

The separate `ft-891-width-command` patch records hardware-confirmed SET
behavior: `NA00;` selects wide, `NA01;` selects narrow, followed by
`SH01nn;` to set the width index. `SH00nn;` was rejected in hardware tests.
The final source's bandwidth GET routines use `SH0;` and the driver's
bandwidth index table; they do not issue `NA0;` in those routines. Do not
confuse a protocol comment with an implemented GET sequence. Inactive VFO
GETs return the driver's cached bandwidth. This is a useful example of why
hardware evidence and source inspection both matter.

## 8. XML-RPC bandwidth consistency

The independent `fix-xml-bandwidth-gets` patch introduces the shared
`xml_get_bandwidth()` helper for `rig.get_bw`, `rig.get_bwA` and
`rig.get_bwB`. The helper establishes active selection under `mutex_xio`,
snapshots mode and bandwidth together, and refreshes a stale active VFO
through the driver. It publishes readback under the state mutex and updates
XML freshness outside that mutex. Inactive VFO requests return application
cached state without selecting or interrogating the inactive VFO.

Bandwidth conversion uses the selected mode's table, or the low/high DSP
tables for packed bandwidth values, with bounds-checked `.at()` access.
Do not assume a bandwidth index is a frequency in Hz. Do not reintroduce
separate freshness behavior for the three GET methods.

`XML_DATA` itself contains ordinary fields and inline update/stale methods;
those methods do not provide internal locking. Audit competing accesses and
caller serialization when extending this mechanism. The state mutex does
not automatically protect XML timestamps.

## 9. Initialization, shutdown and restart

`initRig()` in `support/init_user_interface.cxx` marks the rig offline and
performs initialization with an I/O guard around the radio setup path.
`support/init_rig.cxx` and `support/TT550_support.cxx` use short state
critical sections for initialization snapshots, readback and publication.
Keep CAT and UI work outside the state mutex. Audit all callers before
moving a helper or adding another I/O guard.

`cbExit()` in `support/support.cxx` calls `exit_server()` before saving
cached VFO state or closing/restoring the rig. The server implementation
uses an atomic `run_server` flag, `rig_server.work(0.1)` in the worker loop,
and `pthread_join()` before dispatcher shutdown. The 100 ms dispatcher
wait is not a bound on the completion time of an executing CAT request.
`set_server_port()` uses stop followed by start. `rig.shutdown` schedules
shutdown through `Fl::awake()` rather than joining its own worker.

Never join a worker while holding a lock it may require to finish. Preserve
server shutdown before radio restoration. `restore_xcvr_vals()` takes
`mutex_xio`; this serializes its CAT operations but does not by itself prove
that serial polling is stopped throughout the entire shutdown lifecycle.

## 10. Adding a new transceiver

### Step 1: Choose an existing driver to model

Start with a driver using a similar CAT protocol, transport, VFO arrangement,
and feature set. Reuse protocol patterns, not unrelated application globals.
Inspect `src/include/rigbase.h` for the available virtual methods and
capability flags. Many methods already have defaults; override only the
methods required to communicate with the hardware and expose supported
features.  Many Icom transceivers use identical CAT protocols and nearly all use an identical set of basic commands.  Kenwood and newer Yaesu transceivers similarly share command protocol.

### Step 2: Add the class declaration

Create, for example, `src/include/other/EXAMPLE.h`:

```cpp
#ifndef EXAMPLE_H
#define EXAMPLE_H

#include "rigbase.h"

class RIG_EXAMPLE : public rigbase {
public:
	RIG_EXAMPLE();

	bool check() override;
	void set_vfoA(unsigned long long f) override;
	unsigned long long get_vfoA() override;
	void set_modeA(int val) override;
	int get_modeA() override;
};

#endif // EXAMPLE_H
```

This is an **interface skeleton**, not a working CAT driver. The exact
methods and any additional overrides depend on the transceiver. Consult
`rigbase.h` for exact method names, return types, and argument types.

### Step 3: Implement the protocol

Create `src/rigs/other/EXAMPLE.cxx`, include `"other/EXAMPLE.h"`, and implement the
constructor and overrides. Set `name_` to the unique display name, configure
transport defaults and supported `has_*` capability flags, and establish
appropriate mode, bandwidth, and frequency defaults. Follow a comparable
existing driver for command formatting, response validation, retries, timeouts,
and state updates.

`rigbase` provides methods such as `set_vfoA`, `get_vfoA`, `set_modeA`,
`get_modeA`, `set_bwA`, `get_bwA`, `set_PTT_control`, `get_PTT`, and `check`.
The base implementations frequently update cached state only; **they do not
necessarily send a CAT command**. A hardware feature must be implemented in
the derived driver before it is advertised as supported.

The `rigbase` constructor calls `initialize()`. Avoid depending on a derived
`initialize()` override being invoked by that base-constructor call; C++
virtual dispatch during base construction does not reach the derived class.
Follow the selected existing driver for initialization sequencing.

### Step 4: Register the class

1. Add the new driver header to `src/include/rigs.h`, following the existing
   manufacturer/header organization.
2. In `src/rigs/rigs.cxx`, define a global instance alongside the other
   drivers:

   ```cpp
   RIG_EXAMPLE rig_EXAMPLE;
   ```

3. Add the corresponding registry entry to the `rig_entry rigs[]` table:

   ```cpp
   RIG_ENTRY(rig_EXAMPLE),
   ```

   Keep it before the terminating `{ nullptr, nullptr, nullptr }` entry.
   `RIG_ENTRY` records the instance pointer, address of `name_`, and symbol.
   Registry lookup by name uses the displayed `name_`, so it must be unique.

### Step 5: Add the source to both build systems

Add the new `.cxx` file to the rig source list in `src/Makefile.am`, and
ensure the new `.h` file is included in the distributed header/source lists.
Also add the implementation to `FLRIG_SOURCES` in `src/CMakeLists.txt`
and update any applicable header lists if required. The supplied top-level `CMakeLists.txt` delegates
to `add_subdirectory(src)`; it is not itself the rig source list.

Do not assume that a successful local build proves a new header is included
in a release tarball.

## 11. Updating an existing transceiver

Before editing a driver, identify the exact model, firmware if relevant,
transport, capability flags and the operator-visible problem. Inspect the
existing implementation and any inherited protocol helpers (for example,
Icom common services) before duplicating functionality.

1. Trace the affected virtual methods from UI, polling and XML-RPC callers.
   Establish which caller owns `mutex_xio` and whether the operation can
   address an inactive VFO without temporarily selecting it.
2. Compare the manufacturer's protocol specification with existing code and
   available hardware traces. Record command strings, expected responses,
   mode-dependent tables and failure behavior. Do not infer one model's
   protocol from another model's similar command names.
3. Preserve the existing SET/readback/restore sequence unless correcting a
   demonstrated protocol defect. Treat compound commands as a single
   serialized operation. Do not add a nested I/O guard to a driver method
   already called with that mutex held.
4. Check driver cache updates, application cache publication and XML
   freshness separately. Do not use a raw `vfo` dereference as a shortcut
   for synchronized state access. Preserve the distinction between requested
   values, cached values and confirmed radio observations.
5. Review all affected modes, bandwidth indices, VFOs and capability flags.
   Validate response length and contents before indexing or converting;
   preserve bounded waits and existing failure semantics. Do not advertise
   an operation that merely updates a base-class cache.
6. Keep the correction local to the affected model unless evidence supports
   a common-layer change. For shared helpers, review every derived class
   and report which hardware paths have not been tested.

For a new driver, the same review applies to every implemented operation.
An emulator can validate framing, error handling and sequencing, but does
not establish hardware compatibility.

## 12. Validation and packaging

1. Compile and link the native application.
2. Confirm the new transceiver appears in the selection list and resolves
   through the rig registry.
3. Exercise identification/check, frequency and mode changes, VFO selection,
   bandwidth, PTT, and each advertised capability with appropriate hardware
   or a protocol emulator. Test error responses and timeouts.
4. Confirm that CAT activity does not update FLTK widgets from a worker
   thread and that any application state accesses follow current conventions.
5. Run `make distcheck` and confirm the new sources and headers are present
   in the generated distribution archive.
6. If maintaining the CMake build, configure and build that path too.
7. Run `git diff --check`, inspect the diff, and refresh the intended StGit
   patch.

### Review checklist

- [ ] Unique `name_`, correct derived class, and correct virtual signatures
- [ ] Only hardware-supported `has_*` flags enabled
- [ ] CAT commands and responses validated, with bounded waits
- [ ] No unnecessary `support.h` include or direct UI widget manipulation
- [ ] Driver registered in `rigs.h` and `rigs.cxx`
- [ ] Autotools and CMake source lists updated
- [ ] Native build, behavioral tests, and `make distcheck` completed

### Concurrency and regression review

Apply these requirements to all contributions, regardless of how the code
was generated. Before merging a change:

1. Identify the operation, its entry points, thread context, shared fields,
   and all relevant readers and writers.
2. Establish which locks are already held by callers. Check every return
   path, nested helper, callback and worker join for ownership conflicts.
3. Preserve CAT command ordering, selection and restoration, and existing
   verification and notification semantics. Document hardware-specific
   deviations with evidence.
4. Use focused patches, existing C++ conventions (tabs, same-line opening
   braces, braces for new conditional bodies, readable line lengths), and
   meaningful trace labels. Avoid unrelated refactoring.
5. Build on supported targets as available; test the affected operation and
   concurrent XML-RPC polling/SET activity. Report exact hardware and
   untested paths. Inspect traces for lock failures, unexpected CAT commands,
   excessive waits and incorrect cached state. Trace success is not proof
   of race freedom.

Suggested regression coverage: active and explicit A/B frequency, mode and
bandwidth GET/SET; verified setters; offset limits; swap and copy; band
selection; PTT; initialization; shutdown with a polling client; restart and
reconnection. Test inactive bandwidth GETs independently of active GETs.
Exercise rig-specific and peripheral paths on appropriate hardware.

## 13. Remaining limitations

- Rig-owned `inuse` and live replacement of `selrig` do not have a universal
  synchronization contract across all readers and writers. Static registry
  object lifetime does not establish safe concurrent selection. Some XML
  handlers also access rig capabilities or tables outside the I/O guard.
- Direct driver accesses remain, for example `vfo->imode` in FT891 and
  FT991A, and frequency/mode accesses in Xiegu-G90. Their safety depends on
  actual caller ownership; classify them before converting them. A lock
  around a reader alone is insufficient.
- The XML freshness cache, other shared flags, peripheral paths and full
  serial-worker shutdown ordering have not been certified race-free.
- A successful build and one radio's operational test cannot establish
  correctness of all driver paths. Do not claim comprehensive coverage.

## 14. Development baseline and acceptance

The synchronization stages were tested and accepted incrementally by the principal developer, W1HKJ, using native builds and FT-891 hardware with flclient. After   shutdown and restart of flrig 100% functional operation and immediate flclient
reconnection was achieved. These are reported operational results, not an independent race analysis or a claim of testing every rig or platform.

Update this document when the ownership contracts or public cache interfaces change.

# flrig transceiver driver developer guide

This guide describes the rig-driver interfaces after the
`reduce-support-header-dependencies` change, and the steps for adding a new
transceiver. It documents the current implementation, not a proposed
thread-safety API.

## 1. Driver and application boundaries

A transceiver driver is a class derived from `rigbase`, declared in a
manufacturer-specific header under `src/rigs/` and implemented in a matching
`.cxx` file. It implements the radio's control protocol. Application code
selects a driver through the registry in `src/rigs/rigs.cxx`.

Choose the smallest suitable include:

| Header | Use it when | Avoid it when |
| --- | --- | --- |
| `rigbase.h` | Declaring a derived class or using only the common rig interface | Application globals are not needed |
| `rig_support.h` | A `.cxx` driver needs one of the limited application services below | The driver needs only `rigbase` |
| `support.h` | A justified legacy driver genuinely depends on broader application services | Merely to make an undeclared symbol compile |

`rig_support.h` includes `rigbase.h`. Do not add general-purpose application
functions to it just to satisfy a single transceiver. Prefer a direct include
for an ordinary library dependency, or a narrowly scoped declaration in the
implementation file for an exceptional application dependency. Verify the
signature against its definition.

### Functions and objects available through `rig_support.h`

| Declaration | Intended use |
| --- | --- |
| `XCVR_STATE *vfo` | Current application VFO state; legacy access, not a synchronization interface |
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

`rigbase.h` defines `XCVR_STATE` and `VFOQUEUE`. A driver also has its own
`A` and `B` state members, while application-wide `vfoA`, `vfoB`, and `vfo`
are separate objects/pointers. **The current direct state access is not
synchronized.** Do not describe it as thread-safe or introduce a new locking
scheme in a driver. State synchronization is separate architectural work.

### Deliberate exceptions

`src/rigs/tentec/TT550.cxx` retains `support.h`: the TT550 is a headless
transceiver whose operator interface is provided by flrig, including controls
and metering. `src/rigs/rigbase.cxx` also retains `support.h` because it
implements common rig/application services. These are not examples to copy
for a normal new transceiver.

## 2. Adding a new transceiver

### Step 1: Choose an existing driver to model

Start with a driver using a similar CAT protocol, transport, VFO arrangement,
and feature set. Reuse protocol patterns, not unrelated application globals.
Inspect `src/include/rigbase.h` for the available virtual methods and
capability flags. Many methods already have defaults; override only the
methods required to communicate with the hardware and expose supported
features.

### Step 2: Add the class declaration

Create, for example, `src/rigs/other/EXAMPLE.h`:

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

Create `src/rigs/other/EXAMPLE.cxx`, include `EXAMPLE.h`, and implement the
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
Also update the corresponding rig source/header lists in the **source-level
CMake configuration** (`src/CMakeLists.txt` or whichever included CMake file
currently owns those lists). The supplied top-level `CMakeLists.txt` delegates
to `add_subdirectory(src)`; it is not itself the rig source list.

Do not assume that a successful local build proves a new header is included
in a release tarball.

### Step 6: Validate behavior and packaging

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

## 3. Scope of this guide

This guide records the interfaces in the supplied flrig 2.0.13 development
sources. It does not introduce synchronized `XCVR_STATE` accessors or change
existing driver behavior. Revisit the state-access guidance when that later
architectural change is implemented.

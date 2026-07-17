# FlightFactor A320 Startup Switch Synchronization Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Move the FlightFactor A320's five TCAS/ATC selectors to the WinWing panel's physical positions once at startup without changing the transponder code.

**Architecture:** `ProductTCAS` retains whether a complete hardware report has arrived and exposes read-only access to active positions. `FFA320TCASProfile` waits for that snapshot and all FlightFactor selector datarefs, then reuses its existing reconciliation path for active selector definitions only.

**Tech Stack:** C++23, X-Plane SDK 4.20, CMake/CTest, WinWing HID reports, existing `Dataref` and `AppState` abstractions.

## Global Constraints

- Synchronize only ATC system, transponder mode, altitude reporting, TCAS traffic filter, and TCAS mode.
- Never replay keypad or IDENT buttons and never write the transponder code during startup.
- Run once per FlightFactor profile after hardware and selector datarefs are ready.
- Preserve the aircraft value when no physical position is active.
- Keep existing post-startup selector reconciliation.

---

### Task 1: Retain and Query the TCAS Hardware Snapshot

**Files:**
- Modify: `src/include/products/tcas/product-tcas.h`
- Modify: `src/include/products/tcas/product-tcas.cpp`
- Test: `tests/ff-a320-tcas-logic-tests.cpp`

**Interfaces:**
- Consumes: decoded TCAS HID report bitmaps.
- Produces: `bool hasHardwareButtonState() const` and `bool isHardwareButtonActive(uint16_t) const`.

- [ ] **Step 1: Write failing source-contract tests**

```cpp
check(product.find("hardwareButtonStateReceived = true") != std::string::npos,
    "TCAS records the initial hardware snapshot");
check(product.find("isHardwareButtonActive") != std::string::npos,
    "TCAS exposes physical button positions");
```

- [ ] **Step 2: Run the focused test and verify RED**

```bash
clang++ -std=c++23 -Wall -Wextra -Werror \
  -Isrc/include/products/tcas/profiles \
  tests/ff-a320-tcas-logic-tests.cpp \
  src/include/products/tcas/profiles/ff-a320-tcas-logic.cpp \
  -o /tmp/ff-a320-tcas-logic-tests && \
/tmp/ff-a320-tcas-logic-tests \
  src/include/products/tcas/profiles/ff-a320-tcas-profile.cpp \
  src/include/products/tcas/product-tcas.cpp
```

Expected: FAIL on the two new checks.

- [ ] **Step 3: Implement the snapshot query**

Add to `ProductTCAS`:

```cpp
bool hardwareButtonStateReceived = false;
bool hasHardwareButtonState() const;
bool isHardwareButtonActive(uint16_t hardwareButtonIndex) const;
```

Set `hardwareButtonStateReceived = true` after decoding every valid 13-byte input report and before the unchanged-bitmap return. Implement the query using the existing low/high bitmap split and return false for indices at or above 96.

- [ ] **Step 4: Run Step 2 and verify GREEN**

Expected: exit 0.

- [ ] **Step 5: Commit**

```bash
git add src/include/products/tcas/product-tcas.h \
  src/include/products/tcas/product-tcas.cpp \
  tests/ff-a320-tcas-logic-tests.cpp
git commit -m "feat: expose TCAS hardware switch snapshot"
```

### Task 2: Apply Physical Selector Positions Once FlightFactor Is Ready

**Files:**
- Modify: `src/include/products/tcas/profiles/ff-a320-tcas-profile.h`
- Modify: `src/include/products/tcas/profiles/ff-a320-tcas-profile.cpp`
- Test: `tests/ff-a320-tcas-logic-tests.cpp`

**Interfaces:**
- Consumes: the two `ProductTCAS` snapshot queries from Task 1.
- Produces: private `syncSelectorsFromHardwareWhenReady()` and `startupSelectorsSynchronized` state.

- [ ] **Step 1: Write failing startup contract tests**

```cpp
check(profile.find("syncSelectorsFromHardwareWhenReady") != std::string::npos,
    "FF profile schedules startup selector synchronization");
check(profile.find("hasHardwareButtonState") != std::string::npos &&
        profile.find("TCASDatarefType::SET_VALUE") != std::string::npos,
    "startup synchronization uses active selector definitions only");
```

- [ ] **Step 2: Run Task 1 Step 2 and verify RED**

Expected: FAIL on the new profile checks.

- [ ] **Step 3: Implement readiness-gated one-time synchronization**

Add:

```cpp
bool startupSelectorsSynchronized = false;
void syncSelectorsFromHardwareWhenReady();
```

Call it from the constructor. Return if synchronized; otherwise require a hardware snapshot and all five selector datarefs. Iterate `buttons`, select only active `TCASDatarefType::SET_VALUE` definitions, read each current selector, save its target in `selectorTargets`, and call `reconcileSelector`. Mark complete only after the pass. If not ready, retry after 250 ms with `AppState::executeAfter(250, product, ...)`. Do not reference `kTransponderCode` or execute keypad/IDENT commands.

- [ ] **Step 4: Run Task 1 Step 2 and verify GREEN**

Expected: exit 0.

- [ ] **Step 5: Commit**

```bash
git add src/include/products/tcas/profiles/ff-a320-tcas-profile.h \
  src/include/products/tcas/profiles/ff-a320-tcas-profile.cpp \
  tests/ff-a320-tcas-logic-tests.cpp
git commit -m "feat: sync FlightFactor selectors from hardware at startup"
```

### Task 3: Verify, Install, and Cold-Start Test

**Files:**
- Verify: all changed source and test files
- Install: `build/mac_x64/winctrl.xpl`

**Interfaces:**
- Consumes: Tasks 1 and 2.
- Produces: verified arm64 plugin installed for live testing.

- [ ] **Step 1: Format and run automated verification**

```bash
/opt/homebrew/bin/clang-format -i \
  src/include/products/tcas/product-tcas.h \
  src/include/products/tcas/product-tcas.cpp \
  src/include/products/tcas/profiles/ff-a320-tcas-profile.h \
  src/include/products/tcas/profiles/ff-a320-tcas-profile.cpp \
  tests/ff-a320-tcas-logic-tests.cpp
ln -s /tmp/XPSDK420/SDK SDK
PYTHONPATH=/tmp/codex-cmake /tmp/codex-cmake/bin/cmake \
  -S . -B build -DSDK_VERSION=420 -DBUILD_TESTING=ON
PYTHONPATH=/tmp/codex-cmake /tmp/codex-cmake/bin/ctest \
  --test-dir build --output-on-failure
PYTHONPATH=/tmp/codex-cmake /tmp/codex-cmake/bin/cmake \
  --build build --target winctrl -j4
file build/mac_x64/winctrl.xpl
git diff --check
unlink SDK
```

Expected: one of one CTest passes; build exits 0; binary is a Mach-O 64-bit arm64 bundle.

- [ ] **Step 2: Install the binary**

```bash
cp build/mac_x64/winctrl.xpl \
  "/Users/juan.jalil/X-Plane 12/Resources/plugins/winctrl/mac_x64/winctrl.xpl"
```

- [ ] **Step 3: Validate a cold start**

Place all five physical selectors differently from FlightFactor's saved state before starting X-Plane. Expected: virtual selectors move once to physical positions; the transponder code remains FlightFactor's saved/default code; virtual and physical keypad entry still update both displays per digit.

- [ ] **Step 4: Push the verified branch**

```bash
git push origin codex/ff-a320-tcas
```

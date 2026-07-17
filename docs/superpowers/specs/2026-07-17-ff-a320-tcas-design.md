# FlightFactor A320 TCAS Support Design

## Goal

Add a dedicated WINCTRL aircraft profile for the WinWing TCAS/ATC panel when the FlightFactor Airbus A320 Ultimate for X-Plane 12 is loaded. The profile must drive the four-digit transponder display and map every physical control that the aircraft exposes, while keeping aircraft-installation changes to the minimum required for correct state and annunciation.

## Scope

This delivery covers only `ProductTCAS`. MCDU, FCU/EFIS, RMP, throttle, and other WinWing products are explicitly excluded.

The supported aircraft identity is FlightFactor's A320 with:

- `sim/aircraft/view/acf_author` beginning with `FlightFactor`
- `sim/aircraft/view/acf_ICAO` equal to `A320`

The profile must not require FF custom datarefs during eligibility because X-Plane connects USB devices before the aircraft connector publishes them on a cold simulator start.

## Architecture

Create `FFA320TCASProfile`, following the existing `TCASAircraftProfile` implementations. Register it in `ProductTCAS::setProfileForCurrentAircraft()` before profiles with broader eligibility checks.

The profile uses a hybrid integration:

- FF public commands under `a320/Pedestal/*` operate the virtual ATC/TCAS selectors and buttons.
- Standard X-Plane transponder datarefs provide the displayed squawk code when they reflect the FF system correctly.
- Standard X-Plane commands provide keypad `0` and clear behavior if FF's documented public API continues to omit those controls.
- Internal FF variables are published through the aircraft connector only when live validation shows they are necessary for power, failure annunciation, selector synchronization, or display state.

No connector variables will be published speculatively. Any required aircraft-side `publish.txt` entries will be limited to the exact variables consumed by the profile and documented alongside the profile.

## Control Mapping

The profile will map the TCAS panel's physical input indices using the existing product convention:

- Keypad `1` through `7`: FF `a320/Pedestal/ATC_NumN_button` commands.
- Keypad `0` and `CLR`: standard X-Plane transponder commands unless a live FF command/dataref is discovered.
- `IDENT`: FF `a320/Pedestal/ATC_Ident_button`.
- ATC system selector: FF `ATC_System_switch+/-` commands.
- ATC mode selector: FF `ATC_Mode_switch+/-` commands.
- Altitude reporting selector: FF `ATC_Alt_switch+/-` commands.
- Traffic altitude selector: FF `TCAS_Show_switch+/-` commands.
- TCAS mode selector: FF `TCAS_Traffic_switch+/-` commands.

Because the hardware reports absolute selector positions but FF exposes relative `+/-` commands, the profile will translate a hardware position change into the minimum relative command sequence using the current FF selector state. Exact position ranges and direction are established during live validation, not guessed from names.

## Display, Lighting, and Failure State

The LCD shows the active four-digit squawk code and preserves leading zeroes. The first implementation reads X-Plane's standard transponder code. Live validation must confirm that code entry from both the physical panel and virtual cockpit updates this value.

Backlight, LCD power, and the `ATC FAIL` LED follow FF state when suitable public or minimally published values exist. If the required FF values are unavailable, the profile falls back only to X-Plane avionics/electrical state for display power and leaves unsupported failure annunciation off; it must not synthesize a failure indication.

## Error Handling

Missing optional state datarefs disable only the related lighting or annunciation feature. Missing required identity or control datarefs makes the profile ineligible, leaving the device with no active profile rather than partially controlling another aircraft.

Selector translation ignores repeated reports of the current hardware position. Relative commands are emitted only on `xplm_CommandBegin`, preventing duplicated movement from held-button phases.

## Testing

Automated tests or isolated testable helpers will verify:

- FF A320 eligibility and rejection of other FlightFactor aircraft.
- All button-index mappings.
- Relative selector direction and step count for each validated position range.
- Four-digit squawk formatting, including leading zeroes.
- Profile registration order and source-list inclusion.
- Graceful behavior when optional power or annunciation datarefs are absent.

Build verification will compile the plugin on the available macOS toolchain.

Live validation requires X-Plane 12, the FF A320 loaded, and the WinWing TCAS panel connected. It will record public dataref values at every selector position, confirm command direction, test keypad `0` and clear, verify display synchronization, and exercise lighting/power behavior. Findings that require internal variables will result in a minimal connector publication list before the final build.

## Success Criteria

- WINCTRL automatically selects `FFA320TCASProfile` only for the FF A320.
- Every supported physical TCAS/ATC control changes the corresponding virtual control exactly once.
- Absolute hardware selectors remain synchronized with the virtual cockpit after aircraft load and manual cockpit changes.
- The physical display shows the correct four-digit squawk code with leading zeroes.
- Display and lighting turn off with the validated aircraft power state.
- Existing aircraft profiles continue to build and behave unchanged.

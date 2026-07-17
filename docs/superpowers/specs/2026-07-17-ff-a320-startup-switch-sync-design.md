# FlightFactor A320 TCAS Startup Switch Synchronization Design

## Goal

When the FlightFactor A320 and WinWing TCAS panel become ready, move the aircraft's TCAS/ATC selector switches to the physical panel's current positions once. Do not change the aircraft's transponder code during startup synchronization.

## Scope

Synchronize these five selectors:

- ATC system: unit 1 or unit 2
- Transponder mode: STBY, AUTO, or ON
- Altitude reporting: OFF or ON
- TCAS traffic filter: THRT, ALL, ABV, or BLW
- TCAS mode: STBY, TA, or TA/RA

The keypad and four-digit transponder code are excluded. The physical display continues to mirror FlightFactor's authoritative digit-state datarefs, including partial entry.

## Design

`ProductTCAS` retains the most recent complete hardware button bitmap received from the device. It exposes a read-only query for whether a hardware button is currently active.

`FFA320TCASProfile` waits until all five FlightFactor selector datarefs exist. It then performs one startup synchronization pass. For each selector, it finds the active physical position from the profile's existing `SET_VALUE` button definitions and uses the existing selector reconciliation logic to move the aircraft to that target.

The synchronization is idempotent: a selector already at its physical target emits no command. It runs once per profile instance, after both a hardware report and the FlightFactor selector datarefs are available, regardless of which becomes ready first.

After startup, the existing behavior remains: physical switch changes command the aircraft, and virtual selector changes are reconciled back to the established physical target.

## Safety and Failure Handling

- Never replay momentary keypad or IDENT buttons during startup.
- Never write the transponder code during startup.
- Do not synchronize from an incomplete or unavailable hardware report.
- Retry readiness checks with the existing owner-scoped delayed-task mechanism.
- Cancel pending work automatically when the product/profile is destroyed.
- Preserve FlightFactor's current aircraft value when no physical position is active for a selector.

## Testing

Add focused tests for selecting startup targets from a hardware bitmap and for ignoring momentary buttons. Verify that all five selectors reconcile correctly, unchanged selectors emit no commands, missing hardware state causes no writes, and no transponder-code command or write is introduced. Run the complete test suite and SDK 4.20 arm64 plugin build, then validate with a cold X-Plane start using deliberately mismatched virtual and physical selector positions.

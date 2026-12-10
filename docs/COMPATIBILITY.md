# Hardware compatibility checklist

Copy this into an issue/report for your device. Do not mark a test complete from
a simulator or compiler result. Preserve failures and limitations in the report.

## Test environment

- Counter project / repository / commit:
- Board and radio chip:
- Arduino-ESP32 or ESP-IDF version:
- The Gathering (Open Life Counter Multiplayer) version:
- Didget firmware version:
- Soul Dial firmware version(s), if tested:
- Date, host device, player count, channel:

## Required mixed-game checks

- [ ] Discover and join a Didget-created **mixed** room.
- [ ] Host a room and join it from Didget.
- [ ] Test 2, 3 and 4 seats; occupied seats cannot be stolen or double assigned.
- [ ] Starting life 20, 30 and 40 is consistent across devices.
- [ ] Simultaneous life changes converge; no change requires another first edit.
- [ ] Poison, commander A/B from every source, and ordinary life stay consistent.
- [ ] Directed damage/lifelink is not applied twice on retry; uncertain results
      are visible and do not silently replay.
- [ ] Mana W/U/B/R/G/C, shared Storm, Energy and Experience sync.
- [ ] Energy/Experience survive turns; document the device's mana-clearing policy.
- [ ] Turn tracking enabled at start, disabled remotely, and re-enabled remotely.
- [ ] Pass normally and immediately after receiving a turn; repeated packets do
      not add turns; native on-behalf-of-player passes reconcile.
- [ ] Game elapsed time and table turn count remain consistent.
- [ ] Leave/rejoin and power-loss recovery restore the same seat and latest totals.
- [ ] Retain absent seats in turn order; no accidental reassignment.
- [ ] In a managed room, the original coordinator leaves or powers off; a ready
      compatible backup takes over and surviving devices continue updating.
- [ ] Rejoin after that takeover; verify all counters and commander source rows.
- [ ] Two nearby rooms remain distinct; occupied code is reported when detected.
- [ ] Slow rendering, repeated edits, packet loss and bounded queues are handled.
- [ ] Confirm the example/UI does not send startup defaults during recovery.

## Unofficial Soul Dial checks

- [ ] Join a Soul Dial-hosted room and test the supported counters and turns.
- [ ] Soul Dial joins a room hosted by this implementation.
- [ ] Four-player mixture includes both Didget and Soul Dial.
- [ ] Test native drag/dial edits and partner commanders, not only +/- controls.
- [ ] Test host disappearance; document that native Soul Dial rooms do not have
      the DGMH managed takeover/reopen guarantee.
- [ ] Record the tested Soul Dial firmware version; do not extrapolate to all versions.

## Optional product features

Didget spectator broadcasts, stream overlays, shared-device seats, NFC, printing,
sound, deck inventory and native Didget rooms are outside this first SDK. Do not
claim these are provided because the mixed-session tests pass.

Report observed results, known failures, repeat count and redacted logs. A
compatibility report is a test record, not formal certification.

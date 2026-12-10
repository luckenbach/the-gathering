# Integration guide

## Architecture

`Session` owns the game state machine and composes the compatibility client,
coordinator, directed damage and coordinator lease. It does not draw screens,
read buttons, connect to an access point, print, or save device settings.

`EspNowRadio` is the Arduino-ESP32 3.x transport. It copies 28/52-byte frames into
a 24-entry receive queue and processes them in `poll`. Protocol TX is paced at
one queued v5 packet per 20 ms. The core queue is eight packets; callers must
handle `false` and pending states rather than assuming every request succeeded.
Lease frames use a separate short broadcast every 500 ms. Monitor `drops` and
`sendFailures`. Do not block the loop with slow screen rendering or long delays.

The six `src/compat` headers retain the source names from Didget V4.0.0. They
are independent C++17 code, not the Didget application. Existing mixed wire
semantics are preserved. The two public headers are the preferred API.

## Lifecycle and controls

1. Start the radio without an AP connection. Construct `Session` with the stable
   physical device ID and TX callback. Set short player/deck labels.
2. In idle discovery call `radio.poll` continuously. It cycles channels 1–11
   every 450 ms and records up to eight lobbies, expiring entries after 15 s.
   Allow several seconds to discover rooms across channels. Match rooms by both
   host ID and room key, not by code alone.
3. Join with `radio.join(session, lobbyIndex, millis())`. Wait for `Joined`, then
   show free seats and call `claim`. Seat confirmation is asynchronous.
4. To host, use `radio.host` with 2–4 seats, code 0001–FFFF, starting life 20/30/40,
   and a turn-tracking choice. Host occupies seat 0. Start only when all seats
   are claimed and peers are live.
5. After start, display authoritative known totals. `phase`, `recovering`,
   `lifeReady` and each counter's `known` flag control editing availability.
6. Use `adjust(Life, delta, now)` for ordinary life. Other counter types are in
   the `Counter` enum. Commander references identify the attacking/source seat,
   not the receiving seat; source+6 is partner B. Use reference 255 for ordinary
   counters. When using `adjust(Commander,...)`, coupled life handling is enabled.
7. Use `attack(targetSeat, Damage, now)` for combined damage, poison, commander
   A/B and lifelink. Its target updates are confirmed before lifelink gain. Do
   not also perform the same life/commander change elsewhere. Show
   `session.damage.status`, `.active`, `.success` and `.uncertain`; an uncertain
   partial action needs inspection, not a blind retry that might double damage.
8. `pass` is available only when `state.canPass()` is true. A successful request
   is not yet an accepted turn; render the accepted active seat. Native Soul
   Dial peers can advance the room on behalf of another player. The coordinator
   reconciles those actions with Didget's local permission rules.
9. `setTurnTracking` can be used by an admitted participant. Re-enabling starts
   counting from one at the enabling participant. Render the setting from state
   on every device, not only the one whose menu was used.
10. Intentional leave calls `leave` before radio shutdown. The adapter's async
    broadcasts are best effort. Give the radio a short opportunity to transmit
    before sleeping; host takeover also works by lease timeout if release is lost.

## Counter scope and application policy

Life, poison, Energy, Experience and mana are per seat. Storm is shared at the
room level (stored at canonical seat 0 by the compatibility core). The host
clears Storm when a turn advances. Energy and Experience must persist across
turn changes. This SDK does not impose a mana-emptying rule: mana persistence
or clearing is an application/game policy. If matching Didget's turn-based mana
emptying, enqueue the appropriate own-seat changes after an accepted transition;
do not infer transitions from repeated timers or zero-duration turns.

The wrapper accepts player/deck labels of at most 15 bytes each; longer strings
are truncated. Prefer ASCII for the initial example (byte truncation may split
UTF-8). The underlying wire format can carry a 27-byte deck label; applications
needing that should use a validated low-level text implementation rather than
changing packet formats. The core may briefly send its historical default
`Didget` label during claim; the wrapper publishes your configured label next.

## Recovery and host continuity

The example deliberately does not save a game. Integrating products should
persist a validated 32-byte `ResumeTicket` using `encodeResume`, with the radio
channel/coordinator MAC supplied by `radio.ticket`. Store their own personal
turn statistics separately if needed: this ticket identifies a room/seat, not a
complete backup of local history. `radio.restore` requests authoritative totals;
do not send startup defaults over a restored seat.

Keep seats and totals in an ongoing game when a player disconnects. Disconnected
seats remain in turn order; a Soul Dial can advance on their behalf. Intentional
leave and sudden power loss are distinct: a product can offer same-session
rejoin after leave but should not offer a stale boot recovery after the user has
explicitly left and then powered off. Make this policy visible to the user.

Didget-managed rooms have a stable virtual room host ID, plus a physical
coordinator identified by `DGMH`. A ready compatible backup can promote after
release/timeout. Its cache must include the complete room state; never elect a
device with unknown totals. Soul Dial-hosted rooms have no DGMH takeover lease:
remaining peers may continue to sync, but reopening that room after the native
host disappears is not guaranteed. Do not invent a native host election.

## Radio and resource integration

Use one owner of the ESP-NOW/Wi-Fi stack. This adapter will not start while an
AP connection is active and should not be combined with another component that
changes channel. It uses unencrypted broadcast. Another ESP-NOW user, BLE/audio
memory load, long flash writes or Wi-Fi power saving can affect reliability.
Only call the session from the application loop. Treat `.state` as read-only
outside advanced/test integrations; direct mutation bypasses protocol checks.

The Arduino adapter binds known sender IDs to MACs and checks the current host
MAC, but these checks are not cryptographic authentication. A nearby transmitter
can spoof identities. This is for trusted tabletop use. Do not transmit Wi-Fi
credentials or secrets. Additional identity/authentication would need a separate
negotiated profile and cannot silently break legacy devices.

Use `src/compat` directly for an ESP-IDF or other transport port. Preserve
receive filtering, MAC binding, channel behavior, bounded queues, packet pacing,
lease handling and timer cadence. Run all tests and the hardware matrix.

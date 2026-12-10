# Integrating with a coding assistant

Give your coding assistant this repository and this request:

> Integrate The Gathering (Open Life Counter Multiplayer) 0.1.0 into my ESP32 life counter so it
> can host and join Didget Mixed Game rooms and the supported unofficial Soul
> Dial profile. Read README.md, docs/INTEGRATION.md, docs/PROTOCOL.md and
> docs/COMPATIBILITY.md first. Reuse the included Session and EspNowRadio code;
> do not invent packets. Keep my UI independent of the network state. Begin with
> the SerialCounter example on my board, then connect my screen and controls.
> Run the portable tests and compile my firmware. Clearly separate software
> test results from hardware interoperability results. Ask for my board/pin
> details when needed. Do not claim compatibility until I test with real devices.

## Required knowledge

- The public entry point is `src/OpenLifeCounterMultiplayer.h`; the Arduino
  transport is `src/OpenLifeCounterEspNow.h`.
- This targets **mixed** rooms. It does not speak Didget's separate native
  wireless multiplayer protocol.
- Own one session per device/radio. Preserve the stable device identity across
  restart. Do not use a fresh random ID whenever the application starts.
- Poll the bounded receive queue in the main loop; never run protocol state,
  UI drawing, allocation or flash writes from the ESP-NOW receive callback.
- Seat ownership, accepted baselines, revisions, confirmation and recovery are
  meaningful. A displayed default of 40 is not an authoritative remote total.
- Pass turns only through the library. Do not increment a table/personal turn
  count based on clicks, repeated state broadcasts or elapsed seconds.
- The host's wire identity differs from the physical coordinator identity in
  managed rooms. Preserve this distinction through takeover and rejoining.
- Directed commander damage includes life loss. Use `attack` for combined
  actions; do not also subtract life independently. Partial actions can be
  unconfirmed; show the status and ask the user to inspect totals before retry.
- Counters of zero may be unknown. Check `.known` and life `.lifeReady` before
  exposing editing or rendering a value as synchronized.
- Never serialize raw C++ structs as radio frames or game saves. Use the codec
  and resume helpers. Room codes and checksums are not authentication.
- Preserve MIT/NOTICE. Keep device secrets, Wi-Fi passwords, full private
  firmware and manufacturer readbacks out of this repository and bug reports.

## Deliverables for a builder

Provide a working board-specific example, how to flash it, compile/test results,
and a filled compatibility report with actual device firmware versions. Document
unsupported features. For a feature requiring a wire change, propose an optional
versioned extension instead of silently altering the existing profile.

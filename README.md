# The Gathering

**Open Life Counter Multiplayer**

An open-source ESP32 multiplayer life-counter library, extracted from Didget's
mixed multiplayer implementation. Build your own counter with your own screen,
buttons and features, and use this library to join compatible mixed games.

**Version 0.1.0 — community draft.** This is a proposed interoperability baseline,
not an industry standard or a manufacturer-endorsed protocol. The extracted core
comes from Didget V4.0.0. The new portable wrapper and Arduino example have software
tests; a new builder's device must pass the hardware checklist before claiming
compatibility. See [validation](docs/VALIDATION.md).

## What it connects to

| Room/device | Scope |
| --- | --- |
| Didget mixed multiplayer | Target interoperability profile; host or join, 2–4 seats |
| Soul Dial | Unofficial adapter for the tested v5 subset; host or join |
| Another counter using this library | Same mixed profile and optional coordinator takeover |
| Didget native wireless multiplayer | Separate protocol; not included here. Choose Mixed Game on Didget. |
| Internet, Convoke, SpellTable | Not included |

Supported game data: life, poison, commander damage by source, partner commanders
A/B, six mana colors, Storm, Energy, Experience, turn tracking, game elapsed time,
seat names and deck labels. One player per device, up to four players. Source
seat indices are zero-based throughout the API. Storm is a room-wide shared
counter in this compatibility profile; Energy and Experience are per-seat.

The optional `DGMH` coordinator extension lets participating compatible devices
take over a Didget-managed room after coordinator loss when a complete backup is
available. Soul Dial does not implement that extension. Its native host-loss and
rejoin limitations still apply. No new device can guarantee compatibility with
every future Soul Dial firmware release.

## Start here

1. Install the library folder into Arduino IDE's libraries directory, or use
   **Sketch → Include Library → Add .ZIP Library** with the distribution ZIP.
2. Select an ESP32-S3 board and Arduino-ESP32 **3.3.11** (the compiled baseline).
3. Open `examples/SerialCounter/SerialCounter.ino`, upload it, and open Serial
   Monitor at 115200 baud with newline endings.
4. On Didget, create a **Mixed Game**, or create a room on Soul Dial.
5. Enter `l` to list discovered rooms. Enter `j 0` to join room index 0, then
   `c 1` to claim the second seat. Seat 0 is normally held by the host.
6. Start on the host. Use `+`, `-`, `p`, and the other commands printed by `help()`.

To host the example instead: listen for existing rooms, then enter `h 8428 4` for
room code `8428` and four seats; join from the other devices; enter `s` when all
seats are claimed. Codes are four hexadecimal characters, `0001`–`FFFF`.
Numeric-only digits are a friendly default. A code is not a password.

The example needs no display and does not write flash or retain a game across
power loss. It is an integration reference, not finished life-counter firmware.

## Build your product

Use [the integration guide](docs/INTEGRATION.md), [wire profile](docs/PROTOCOL.md)
and [compatibility checklist](docs/COMPATIBILITY.md). A coding assistant can start
with [AI_INTEGRATION.md](AI_INTEGRATION.md). Keep your application/UI separate
from this library; do not redesign the wire format to suit your screen.

```cpp
#include <OpenLifeCounterEspNow.h>
using namespace OpenLifeCounter;
EspNowRadio radio;
// After radio.begin(), use radio.deviceId() to construct Session.
// In loop(): radio.poll(session, millis());
// UI action: session.adjust(Life, -1, millis());
```

Portable core tests need Node.js and a C++17 compiler:

```sh
node tests/run.mjs
```

The test runner also supports `node tests/run.mjs --zig /path/to/zig` for
freestanding WebAssembly checks. GitHub Actions runs the portable tests and
compiles the ESP32-S3 example. A green build is not a hardware test result.

## Share, contribute, and license

[Publishing instructions](docs/PUBLISHING.md) explain how to upload this folder
to GitHub without the command line. Publish only this package, not the parent
Didget workspace. [CONTRIBUTING.md](CONTRIBUTING.md) explains compatibility reports
and protocol changes. The implementation and documentation are MIT licensed;
see [LICENSE](LICENSE) and [NOTICE](NOTICE).

This package contains no Didget activation system, signing keys, whole-device
firmware, UI, NFC, printing, voice recognition, proprietary artwork, Soul Dial
firmware, device readbacks, or raw user game captures.

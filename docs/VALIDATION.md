# Validation record — initial extraction

SDK: 0.1.0 community draft, prepared 2026-12-10.

## Source lineage

The six `src/compat/SoulDial*.h` files were extracted from the Didget V4.0.0
mixed-game implementation. Only SPDX headers and stale research comments were
changed during extraction; packet/state algorithms remain the original core.
The wrapper, Arduino transport, example, public documentation and packaging are
new. Existing Didget mixed-mode hardware testing does not automatically validate
these new integration boundaries.

No manufacturer firmware, private code outside those six independent headers,
device readbacks, raw packet captures, activation data or signing material is
part of the public package. Tests use synthetic room state and identifiers.

## Executed software checks

Portable C++ compiled to freestanding WebAssembly with Zig and executed in Node:

- `core_host.cpp`: coordinator/client exchange, seat counts, admission, counters,
  intents, revision/epoch guards, malformed inputs and bounded snapshots.
- `four_player.cpp`: 2/3/4-seat bounds, all-seat life and commander reference
  access, v5 encoding and single-byte corruption rejection.
- `host_completion.cpp`: bounded snapshot completion and repeated repair under
  synthetic changing state; no captured-device fixtures included.
- `session.cpp`: four public-wrapper sessions, names, admission/start, life,
  Energy/Experience persistence, full turn rotation, turn configuration, partner
  commander damage/lifelink, same-seat restore, coordinator power-loss election
  and continued state updates.
- `turn_rejoin.cpp`: validated recovery tickets for 2/3/4 seats, unknown totals
  during restore, turn conversion, and lease checksum/corruption rejection.

All five fixtures passed. Compiled the actual SerialCounter sketch with the
installed Arduino-ESP32 **3.3.11**, target `esp32:esp32:esp32s3`: 896,620 bytes
program, 48,064 bytes globals. No physical device was flashed for these checks.
The new GitHub workflow is included but has not run on GitHub yet; native
address/undefined-sanitizer runs in that workflow remain pending.

## Required next validation

Flash the example onto a spare ESP32-S3 and complete docs/COMPATIBILITY.md with
Didget V4.0.0 and the owner's Soul Dial units. In particular verify actual radio
discovery/admission, receive-queue load, MAC binding, packet pacing, names/decks,
turns, damage and handoff/rejoin. Other ESP32 variants and ESP-IDF transport ports
are not validated by the S3 compilation. Do not call this SDK hardware-certified
or production-proven until the extracted example passes that test.

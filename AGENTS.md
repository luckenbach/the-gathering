# Contributor instructions

Read README.md and AI_INTEGRATION.md before changing the integration.
Preserve the v5 compatibility envelope and DGMH v1 extension. Do not change
existing field meanings without a versioned compatibility proposal.
Run `node tests/run.mjs` (C++17 compiler required), and compile SerialCounter
against Arduino-ESP32 3.3.11 for transport changes. State hardware verification
limits explicitly. Use synthetic fixtures; never add device readbacks, private
credentials, signing keys, raw user captures, or unrelated Didget firmware.

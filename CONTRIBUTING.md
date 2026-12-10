# Contributing

Start from the example and keep your device UI outside the library. Report your
board, Arduino/ESP-IDF versions, counter firmware versions, host device, player
count, and exact action sequence. Use docs/COMPATIBILITY.md as the report template.
Remove device identifiers and private game labels from public logs.

For fixes, add a synthetic regression test showing the observed behavior. Run
portable tests and compile the example. Hardware tests should include both
Didget mixed host and join roles when relevant. Do not label untested behavior
as confirmed. Open a pull request with the problem, change and verification.

Protocol proposals should document the need, bytes/limits, version negotiation,
behavior with older devices, resource use, and interoperability test plan.
Preserve existing room and counter semantics. Unknown types stay unsupported;
do not repurpose them. Keep custom extensions optional so native Soul Dial
devices continue to operate. Third-party contributed code needs compatible
licensing and provenance; never submit vendor firmware or private device data.

The initial project is maintained by the repository owner. Public feedback and
test reports can inform future profiles. There is no certification authority or
promise of universal compatibility. Commercial and personal projects are welcome
under the MIT license; preserve the required notices.

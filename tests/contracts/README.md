# Wheel of Destiny 15.25

[wheel-1525.hex](wheel-1525.hex) contains the 245 bytes of the game message
checked by Canary's `WheelPayloadTest.CurrentMonkMatchesOTClient1525`.
The producer maintains the scenario, revision pair and decoded SHA-256
in `canary-bots-with-cast/tests/contracts/README.md`.

The [native test](../protocol_wheel_test.cpp) reads the same hex line here
without requiring a sibling checkout. It parses the payload both alone and
followed by a world time update, then checks the Lua events and remaining
byte count. The historical 15.13 example retains its single quest-bonus byte.

After building the client test target `otclient_protocol_wheel_tests`, use
`ctest --preset windows-tests -R ProtocolGameWheelTest --no-tests=error`
on Windows. An intentional format change requires reviewing the new bytes
from Canary, updating the expected Lua fields and testing the two repositories
together before accepting the new fixture.

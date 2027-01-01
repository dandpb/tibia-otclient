---
name: otclient-qa
description: "Use when running offline OTClient checks for Lua, OTUI, protocol parsing, the Wheel contract or CI decisions. Do not use for live gameplay or to certify visual rendering."
---

# Validate an OTClient change

Work from the client root. Identify the affected paths and read the relevant
subtree guidance linked in [AGENTS.md](../../../AGENTS.md). See the
[test guide](../../../docs/qa.md) for prerequisites. Use `python3` on Linux.

| Change | Offline validation |
| --- | --- |
| QA tooling or workflow selection | `python -B tools/qa/check.py decisions` runs the job-selection tests and simulated agent hooks. |
| Lua or OTUI modules | `python -B tools/qa/check.py lua` needs LuaJIT. Verify that the compile count and both spectator and Wheel completion markers appear. |
| C++ or protocol | `python -B tools/qa/check.py native` requires a matching test build. Use `--test-dir` for a non-default build tree. |

The Lua checks do not render OTUI. Inspect anchors, indentation and callback
cleanup separately. For Wheel packet changes, verify that the native test
reads the following world time correctly. An older executable cannot
establish that the candidate passes.

When no matching build exists, report the gap and consult the
[Windows guide](<../../../docs/building/windows-(cmake).md>) before an
authorized build. Preserve local `init.lua`, installed assets and executables.
Return the commands, results, failing case and any missing coverage.

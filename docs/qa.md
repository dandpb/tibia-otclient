# OTClient quality checks

Run these commands from the OTClient repository root. Use Python 3.10 or later, LuaJIT with the bytecode compiler and the CTest version supplied with CMake 3.24 or later. On Linux, use `python3` if `python` is unavailable.

| Command | Scope |
| --- | --- |
| `python tools/qa/check.py lua` | Compile bootstrap and resource scripts, then run spectator session and Wheel tooltip tests. |
| `python tools/qa/check.py native` | Run CTest and confirm the Canary 15.25 Wheel contract actually ran. |
| `python -B tools/qa/check.py` | Run decision, Lua and native tests in order. |
| `python -B tools/qa/check.py decisions` | Check the CI decision logic with simulated job results. |

Build the candidate before the native checks. On Windows follow the [CMake guide](<building/windows-(cmake).md>) and use `cmake --preset windows-tests` then `cmake --build --preset windows-tests`. The test runner uses `windows-tests`, `linux-debug` or `macos-debug` by host. For another test-enabled build, pass `--test-dir build/windows-release-tests` or the correct build directory.

An empty test selection, a failing test, or a missing or disabled Wheel contract fails the native check. If the contract is absent, confirm the selected CMake cache belongs to this checkout and rebuild the test target. Local CTest runs exercise the binaries in the selected directory. They do not establish which revision built them.

## GitHub Actions

The [branch ruleset](../.github/rulesets/main-quality.json) is a template for GitHub. Checking in this file does not enable branch protection.

The stable job name for branch rules is **OTClient quality**. On a push to `main` or a ready pull request, path detection selects the applicable checks. A documentation-only change outside the configured code paths still reports a result. A draft starts normal validation when it becomes ready. Manual runs and merge groups select every build.

The final job reads only its own workflow dependencies. Each requested job must succeed. Jobs outside the selected paths must be skipped. Check the failing job first. For a cancelled macOS build, inspect the Actions annotations and retry when a hosted runner becomes available. A cancellation leaves macOS unverified.

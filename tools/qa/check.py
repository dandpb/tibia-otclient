"""Run the same OTClient checks locally and on the CI workers."""

import argparse
import os
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WHEEL = "ProtocolGameWheelTest.Canary1525WheelFollowedByWorldTimeDeliversBothUpdates"
LUA_TESTS = {
    "event_schedule_test.lua": "PASS: event schedule responses",
    "cyclopedia_profile_test.lua": "PASS: Cyclopedia defence profile",
    "game_bot_spectator_test.lua": "PASS: spectator startup/profile callbacks",
    "wheel_points_tooltip_test.lua": "Wheel points tooltip tests passed",
}


def check_decisions():
    suite = unittest.defaultTestLoader.discover(str(ROOT / "tools" / "qa"))
    result = unittest.TextTestRunner().run(suite)
    if not result.wasSuccessful() or not result.testsRun or result.skipped:
        sys.exit("Quality decision tests failed, missing or skipped")


def check_lua():
    files = [Path("init.lua"), Path("otclientrc.lua")]
    for directory in ("data", "modules", "mods"):
        scripts = sorted(Path(directory).rglob("*.lua"))
        if not scripts:
            sys.exit(f"No Lua scripts in {directory}/")
        files.extend(scripts)
    for script in files:
        subprocess.run(["luajit", "-b", script, os.devnull], check=True)
    print(f"Compiled {len(files)} Lua files", flush=True)
    for name, marker in LUA_TESTS.items():
        result = subprocess.run(
            ["luajit", Path("tests/lua") / name],
            check=True,
            stdout=subprocess.PIPE,
            text=True,
        )
        print(result.stdout, end="", flush=True)
        if marker not in result.stdout:
            sys.exit(f"{name} did not report completion")


def check_native(build):
    preset = {"win32": "windows-tests", "darwin": "macos-debug"}.get(
        sys.platform, "linux-debug"
    )
    target = ["--test-dir", build] if build else ["--preset", preset]
    with tempfile.TemporaryDirectory() as tmp:
        report = Path(tmp) / "ctest.xml"
        subprocess.run(
            [
                "ctest",
                *target,
                "--no-tests=error",
                "--output-on-failure",
                "--parallel",
                "2",
                "--output-junit",
                report,
            ],
            check=True,
        )
        for case in ET.parse(report).iter("testcase"):
            if case.get("name") == WHEEL and case.get("status") == "run":
                return
        sys.exit(
            f"Required Wheel contract did not run: {WHEEL}. Rebuild the native tests."
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "suite", choices=("all", "decisions", "lua", "native"), default="all", nargs="?"
    )
    parser.add_argument(
        "--test-dir", type=Path, help="Existing native build relative to repo root"
    )
    args = parser.parse_args()
    os.chdir(ROOT)
    try:
        if args.suite in ("all", "decisions"):
            check_decisions()
        if args.suite in ("all", "lua"):
            check_lua()
        if args.suite in ("all", "native"):
            check_native(args.test_dir)
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))

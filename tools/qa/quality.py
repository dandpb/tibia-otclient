"""Check each job against the paths selected in this workflow run."""

import json
import os
import sys

PLATFORMS = {
    "compile": {"build-linux", "build-windows"},
    "macos": {"build-macos"},
    "android": {"build-android-apk"},
    "browser": {"build-browser"},
    "docker": {"build-docker"},
    "scripts": set(),
}


def verify(needs):
    changes = needs.get("changes", {})
    if changes.get("result") != "success":
        raise ValueError("Build scope detection did not succeed")
    scopes = json.loads(changes.get("outputs", {}).get("scopes", ""))
    if not isinstance(scopes, list) or any(scope not in PLATFORMS for scope in scopes):
        raise ValueError(f"Invalid build scope {scopes!r}")

    required = {"checks", "tests-lua"} if scopes else set()
    for scope in scopes:
        required.update(PLATFORMS[scope])
    problems = []
    for job in sorted({"checks", "tests-lua"}.union(*PLATFORMS.values())):
        actual = needs.get(job, {}).get("result", "missing")
        expected = "success" if job in required else "skipped"
        if actual != expected:
            problems.append(f"{job} was {actual}, expected {expected}")
            if job == "build-macos" and actual == "cancelled":
                problems.append(
                    "Inspect macOS job annotations. Retry if no runner was available."
                )
    if problems:
        raise ValueError("\n".join(problems))
    return scopes


if __name__ == "__main__":
    try:
        selected = verify(json.loads(os.environ["JOB_RESULTS"]))
    except ValueError as exc:
        sys.exit(str(exc))
    print("Validated", os.environ["GITHUB_SHA"], selected or "no affected code")

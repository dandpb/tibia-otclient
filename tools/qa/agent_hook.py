"""Copilot checks on tool arguments only. Never execute or log shell input."""

import json
import re
import sys

GIT = re.compile(
    r"(?:^|[;&|])\s*git(?:\.exe)?\s+(clean|reset)\b([^;&|\n]*)",
    re.IGNORECASE | re.MULTILINE,
)


def destructive_git(command: str) -> bool:
    for action, arguments in GIT.findall(command):
        flags = arguments.split("-- ", 1)[0].split()
        if action.lower() == "reset":
            if "--hard" in flags:
                return True
            continue
        short = "".join(f[1:] for f in flags if re.fullmatch(r"-[a-zA-Z]+", f))
        if "n" in short or "--dry-run" in flags:
            continue
        if "f" in short or "--force" in flags:
            return True
    return False


def check(phase: str, event: dict[str, object]) -> dict[str, str]:
    tool = event.get("toolName")
    args = event.get("toolArgs")
    if isinstance(args, str):
        args = json.loads(args)
    if not isinstance(args, dict):
        return {}
    if (
        phase == "pre"
        and tool in ("bash", "powershell")
        and destructive_git(args.get("command", ""))
    ):
        return {
            "permissionDecision": "ask",
            "permissionDecisionReason": (
                "This can discard local OTClient changes or assets. "
                "Check init.lua, data/things and data/sounds before proceeding."
            ),
        }
    if phase == "post" and args.get("path", "").lower().endswith(".otui"):
        added = args.get("file_text" if tool == "create" else "new_str")
        if added and re.search(r"^(?: *\t|(?:  )* \S)", added, re.MULTILINE):
            return {
                "additionalContext": (
                    "Review OTUI indentation in the edited lines. "
                    "Use two spaces per nesting level (modules/AGENTS.md)."
                )
            }
    return {}


if __name__ == "__main__":
    print(json.dumps(check(sys.argv[1], json.load(sys.stdin.buffer))))

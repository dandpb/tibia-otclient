"""Exercise the configured Copilot hooks with inert tool events."""

import json
import shlex
import subprocess
import sys
import unittest
from pathlib import Path

from agent_hook import destructive_git

ROOT = Path(__file__).resolve().parents[2]


class AgentHookTests(unittest.TestCase):
    def invoke(self, phase: str, tool: str, args: object) -> dict[str, str]:
        config = ROOT / ".github/hooks/otclient.json"
        hooks = json.loads(config.read_text(encoding="utf-8"))["hooks"]
        (hook,) = hooks[phase + "ToolUse"]
        self.assertRegex(tool, f"^(?:{hook['matcher']})$")
        python, *command = shlex.split(hook["bash"])
        self.assertEqual(python, "python3")
        self.assertEqual(shlex.split(hook["powershell"]), ["python", *command])
        result = subprocess.run(
            [sys.executable, *command],
            input=json.dumps({"toolName": tool, "toolArgs": args}),
            cwd=ROOT / hook["cwd"],
            text=True,
            capture_output=True,
            check=True,
            timeout=hook["timeoutSec"],
        )
        self.assertFalse(result.stderr)
        reply: dict[str, str] = json.loads(result.stdout)
        return reply

    def test_ask_before_discarding_local_files(self) -> None:
        for command in ("git clean -xfd", "git clean --force", "git reset --hard"):
            with self.subTest(command=command):
                reply = self.invoke("pre", "bash", {"command": command})
                self.assertEqual(reply["permissionDecision"], "ask")
                self.assertIn("init.lua", reply["permissionDecisionReason"])

    def test_powershell_string_arguments(self) -> None:
        args = json.dumps({"command": "git status; Git.exe clean -fdX"})
        reply = self.invoke("pre", "powershell", args)
        self.assertEqual(reply["permissionDecision"], "ask")

    def test_preserve_normal_permission_flow(self) -> None:
        self.assertEqual(self.invoke("pre", "bash", {"command": "git status"}), {})
        for command in (
            "git clean -fdxn",
            "git clean -f --dry-run",
            "git reset --soft HEAD~1",
            "git reset -- init.lua",
            "echo 'git reset --hard'",
        ):
            self.assertFalse(destructive_git(command), command)

    def test_single_space_or_tab_in_otui(self) -> None:
        for tool, args in (
            ("edit", {"new_str": "Window\n   private text"}),
            ("create", {"file_text": "Window\n\tLabel"}),
        ):
            response = self.invoke("post", tool, {"path": "view.otui", **args})
            self.assertIn("two spaces", response["additionalContext"])
            self.assertNotIn("private text", response["additionalContext"])

    def test_valid_indentation_and_other_file_types_are_silent(self) -> None:
        for path, edit in (("view.otui", "  Label\n    id: hint"), ("a.lua", "\tx")):
            args = {"path": path, "new_str": edit}
            self.assertEqual(self.invoke("post", "str_replace_editor", args), {})

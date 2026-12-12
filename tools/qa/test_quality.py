"""Exercise the decisions used by the required GitHub check."""

import json
import unittest

from quality import verify


def results(*scopes, **overrides):
    jobs = {
        "changes": "success",
        "checks": "success" if scopes else "skipped",
        "tests-lua": "success" if scopes else "skipped",
        "build-linux": "skipped",
        "build-windows": "skipped",
        "build-macos": "skipped",
        "build-android-apk": "skipped",
        "build-docker": "skipped",
        "build-browser": "skipped",
    }
    jobs.update(overrides)
    needs = {job: {"result": result} for job, result in jobs.items()}
    needs["changes"]["outputs"] = {"scopes": json.dumps(scopes)}
    return needs


class QualityTests(unittest.TestCase):
    def test_docs_lua_and_native_tests(self):
        verify(results())
        verify(results("scripts"))
        verify(
            results("compile", **{"build-windows": "success", "build-linux": "success"})
        )

    def test_full_build_requires_all_platforms(self):
        jobs = results("compile", "macos", "android", "browser", "docker")
        for job in jobs.values():
            job["result"] = "success"
        verify(jobs)
        for name in jobs:
            for status in ("failure", "skipped", "cancelled"):
                with (
                    self.subTest(job=name, status=status),
                    self.assertRaises(ValueError),
                ):
                    verify({**jobs, name: {"result": status}})

    def test_no_green_when_scope_is_missing_or_unknown(self):
        for scopes in ("", "null", "{}", '["unknown"]'):
            jobs = results()
            jobs["changes"]["outputs"]["scopes"] = scopes
            with self.subTest(scopes=scopes), self.assertRaises(ValueError):
                verify(jobs)

    def test_partial_update_cannot_hide_an_unexpected_failure(self):
        with self.assertRaises(ValueError):
            verify(results("scripts", **{"build-macos": "cancelled"}))

    def test_required_job_cannot_disappear(self):
        jobs = results("scripts")
        del jobs["tests-lua"]
        with self.assertRaises(ValueError):
            verify(jobs)

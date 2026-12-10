import json
import os
from pathlib import Path
import re
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import ci_matrix  # noqa: E402

PLATFORMS = ["emery", "flint", "gabbro"]


class CiMatrixTest(unittest.TestCase):
    def select(self, **env):
        return ci_matrix.select(env, PLATFORMS)

    def test_reads_package_platforms(self):
        self.assertEqual(ci_matrix.target_platforms(), PLATFORMS)

    def test_gate_events_run_full_sanity_and_tags_add_comprehensive(self):
        for event, ref_type, comprehensive in (("pull_request", "branch", False),
                                               ("merge_group", "branch", False),
                                               ("push", "branch", False),
                                               ("push", "tag", True)):
            with self.subTest(event=event, ref_type=ref_type):
                # Dispatch inputs are ignored outside manual runs.
                result = self.select(EVENT=event, REF_TYPE=ref_type, SANITY="false",
                                     COMPREHENSIVE="true", PLATFORMS="emery")
                self.assertTrue(result["run_sanity"])
                self.assertEqual(result["sanity_platforms"], PLATFORMS)
                self.assertEqual(result["run_comprehensive"], comprehensive)
                self.assertEqual(result["comprehensive_platforms"], PLATFORMS)

    def test_default_dispatch_is_the_full_sanity_tier_only(self):
        result = self.select(EVENT="workflow_dispatch", SANITY="true", COMPREHENSIVE="false",
                             PLATFORMS="")
        self.assertTrue(result["run_sanity"])
        self.assertEqual(result["sanity_platforms"], PLATFORMS)
        self.assertFalse(result["run_comprehensive"])

    def test_dispatch_selects_suites_and_platforms(self):
        result = self.select(EVENT="workflow_dispatch", SANITY="false", COMPREHENSIVE="true",
                             PLATFORMS="gabbro, emery")
        self.assertFalse(result["run_sanity"])
        self.assertTrue(result["run_comprehensive"])
        # Order follows package.json, not the input.
        self.assertEqual(result["sanity_platforms"], ["emery", "gabbro"])
        self.assertEqual(result["comprehensive_platforms"], ["emery", "gabbro"])
        everything = self.select(EVENT="workflow_dispatch", PLATFORMS="all")
        self.assertEqual(everything["sanity_platforms"], PLATFORMS)

    def test_dispatch_rejects_unknown_platforms(self):
        with self.assertRaises(SystemExit) as raised:
            self.select(EVENT="workflow_dispatch", PLATFORMS="emery,aplite")
        message = str(raised.exception)
        self.assertIn("Unknown platform: aplite", message)
        self.assertIn("emery, flint, gabbro", message)

    def test_script_prints_github_outputs(self):
        env = dict(os.environ, EVENT="workflow_dispatch", SANITY="false",
                   COMPREHENSIVE="true", PLATFORMS="gabbro")
        process = subprocess.run([sys.executable, str(ROOT / "tools/ci_matrix.py")], env=env,
                                 capture_output=True, text=True, check=True)
        outputs = dict(line.split("=", 1) for line in process.stdout.splitlines())
        self.assertEqual(outputs["run_sanity"], "false")
        self.assertEqual(outputs["run_comprehensive"], "true")
        self.assertEqual(json.loads(outputs["sanity_platforms"]), ["gabbro"])
        self.assertEqual(json.loads(outputs["comprehensive_platforms"]), ["gabbro"])

    def test_workflow_dispatch_inputs_match_what_the_script_reads(self):
        text = (ROOT / ".github/workflows/build.yml").read_text(encoding="utf-8")
        dispatch = text.split("  workflow_dispatch:\n", 1)[1]
        block = re.split(r"\n\S", dispatch, maxsplit=1)[0]
        inputs = re.findall(r"^      (\w+):\s*$", block, re.M)
        self.assertEqual(inputs, ["sanity", "comprehensive", "platforms"])
        step = text.split("id: suites", 1)[1].split("run:", 1)[0]
        for name in inputs:
            self.assertIn(f"{name.upper()}: ${{{{ inputs.{name} }}}}", step)


if __name__ == "__main__":
    unittest.main()

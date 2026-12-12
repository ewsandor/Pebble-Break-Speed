#!/usr/bin/env python3
"""Checks the Clay page's custom function in headless Chromium (DESIGN.md §9.1).

Renders the page with tools/clay_preview.js --selftest, which enters goals of 25/18/12 MPH,
switches to km/h and then breaks the goal order. Expects the goals converted to 40/29/19, the
labels in km/h, Save enabled, then Save disabled. Standard library only; needs Node and a
Chromium or Chrome binary.
"""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
page = ROOT / "build/clay-preview/selftest.html"
subprocess.run(["node", str(ROOT / "tools/clay_preview.js"), "--selftest", "--out", str(page)],
               check=True, stdout=subprocess.DEVNULL)
browser = next((b for b in ("chromium-browser", "chromium", "google-chrome", "chrome")
                if shutil.which(b)), None)
if not browser:
    sys.exit("No Chromium or Chrome found")
dom = subprocess.run([browser, "--headless=new", "--no-sandbox", "--virtual-time-budget=3000",
                      "--dump-dom", str(page)], capture_output=True, text=True, timeout=120).stdout
if "Pressing Select always works." not in dom or "Holding Select always works." in dom:
    sys.exit("The Select control description is missing or outdated")
if "Buzz when listening starts or stops and when a break is detected." not in dom:
    sys.exit("The Vibrate toggle is missing from the page")
match = re.search(r"<title>SELFTEST (\{.*?\})</title>", dom)
if not match:
    sys.exit("The Clay self-test did not run; open the page in a browser to debug")
result = json.loads(match.group(1))
expected = {"exc": "40", "fair": "29", "poor": "19", "label": "Excellent at or above (km/h)",
            "saveEnabled": True, "saveEnabledWhenUnordered": False}
if result != expected:
    sys.exit(f"Clay self-test mismatch:\n  got      {result}\n  expected {expected}")
print("Clay self-test passed")

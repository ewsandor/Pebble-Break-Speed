#!/usr/bin/env python3
"""Choose which emulator suites a Build workflow run tests.

Pull requests, merge queues and pushes run the full sanity gate; release tags
also run the comprehensive tier. A manual run (workflow_dispatch) is a tool: its
inputs pick the suites and platforms. It never releases or publishes.

Reads EVENT, REF_TYPE and the dispatch inputs SANITY, COMPREHENSIVE and
PLATFORMS from the environment, and prints GitHub Actions output lines
(key=value; lists as JSON, booleans lowercase).
"""

import json
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]


def target_platforms():
    package = json.loads((ROOT / "package.json").read_text(encoding="utf-8"))
    return list(package["pebble"]["targetPlatforms"])


def flag(text, default):
    """A workflow boolean input; unset or empty keeps the default."""
    text = text.strip().lower()
    return default if not text else text == "true"


def pick(text, allowed, name):
    """Parse a comma/space separated list; empty or 'all' means every allowed value."""
    items = [item for item in text.replace(",", " ").split() if item]
    if not items or items == ["all"]:
        return list(allowed)
    unknown = [item for item in items if item not in allowed]
    if unknown:
        raise SystemExit(f"Unknown {name}: {', '.join(unknown)} (choose from {', '.join(allowed)})")
    return [item for item in allowed if item in items]


def select(env, platforms):
    event = env.get("EVENT", "")
    if event != "workflow_dispatch":
        tag = event == "push" and env.get("REF_TYPE") == "tag"
        return {"run_sanity": True, "sanity_platforms": platforms,
                "run_comprehensive": tag, "comprehensive_platforms": platforms}

    chosen = pick(env.get("PLATFORMS", ""), platforms, "platform")
    return {"run_sanity": flag(env.get("SANITY", ""), True), "sanity_platforms": chosen,
            "run_comprehensive": flag(env.get("COMPREHENSIVE", ""), False),
            "comprehensive_platforms": chosen}


def main():
    selection = select(os.environ, target_platforms())
    for key, value in selection.items():
        text = json.dumps(value) if isinstance(value, list) else str(value).lower()
        print(f"{key}={text}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

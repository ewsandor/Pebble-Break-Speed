---
name: design-refinement
description: Capture refinements, measurements and decisions in Break Speed's DESIGN.md and keep README, AGENTS.md, skills and mockups consistent with it.
---

# Refining the design document

DESIGN.md is the authority and an index: one file per section in `docs/design/`, named by section
number (`07_02-layout.md` is §7.2; `NN_00-…` indexes a section). Edit the section file, and add a
new subsection as `NN_MM-name.md` plus a line in its `NN_00` index and in the DESIGN.md contents.
§2 holds the requirements, which supersede
`docs/historical/REQUIREMENTS.md`; the rest describes how they are met and is kept as an
as-built record.

## Where a change goes

| Change | Where |
|---|---|
| A product decision: behavior, limits, platforms, UI rules | A §2 requirement, only with the owner's agreement. Ask; do not assume |
| How a requirement is met: algorithm, layout numbers, module | The section named in the requirement's "Design" column |
| A measured value (E-1 … E-11) | That section, with its evidence; then update or remove the E row in §16 |
| A new unknown that needs data | A new E row in §16 |
| A risk | §15 |
| An idea for later | §17 |
| A provisional implementation value | The design section, marked provisional with its E item |

Do not invent detection parameters, correction factors or accuracy claims. Accuracy figures
need the physical protocol in §14.2. Flag confusing or conflicting requirements to the owner
instead of resolving them silently.

## Style

- Concise and formal, with the glossary terms (§1.1): cue strike, rack impact, onset, frame,
  Listening indicator, goal, session, auto-keep.
- Requirements say "shall". Keep IDs stable and never reuse a removed ID.
- Remove stale concepts rather than annotating them; history lives in git and
  `docs/historical/`.
- After implementation changes, update the status table, §4.4 source tree, §11 measurements
  and §14 test status.

## Diagrams

Mermaid blocks must render on GitHub; semicolons inside sequence messages break them.
Validate every block:

```sh
work=$(mktemp -d) && cd "$work" && npm i @mermaid-js/mermaid-cli@11 >/dev/null
echo '{"args":["--no-sandbox"]}' > p.json
python3 - /path/to/repo <<'PY'
import pathlib, re, sys
root = pathlib.Path(sys.argv[1])
text = "".join(f.read_text() for f in [root / "DESIGN.md", *sorted((root / "docs/design").glob("*.md"))])
for i, block in enumerate(re.findall(r"```mermaid\n(.*?)```", text, re.S)):
    pathlib.Path(f"d{i}.mmd").write_text(block)
PY
export PUPPETEER_EXECUTABLE_PATH=$(command -v chromium-browser || command -v google-chrome)
for f in d*.mmd; do npx mmdc -p p.json -i "$f" -o "$f.svg" >/dev/null 2>&1 || echo "FAIL $f"; done
```

## Screens and mockups

`docs/design/mockups/` holds the screen sheets and `settings.png`. For UI changes, capture the
real app on emery, flint and gabbro (`python3 test/emulator/run.py --keep` writes
`build/emulator-tests/<platform>/`; see the emulator-management skill), and the settings page
with the clay-settings skill. Replace a sheet only when the screens it shows changed.

## Consistency pass

After editing DESIGN.md, check the documents that repeat it:

- README.md: user-facing setup, use, privacy, accuracy and observer notes.
- AGENTS.md: commands, structure, conventions.
- `.agents/skills/*/SKILL.md`: commands and section references.
- Section references: `grep -n "§" README.md AGENTS.md .agents/skills/*/SKILL.md src -r` and
  confirm each target still says what the reference expects.

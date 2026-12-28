#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKILL_DIR="$ROOT/skills/blood-gtk"

echo "[1/4] Checking Blood toolchain version alignment across workspace, README, CI, and skill..."
PIN=$(grep -oE 'toolchain:\s*"[0-9]+\.[0-9]+\.[0-9]+"' "$ROOT/workspace.blood" | grep -oE '[0-9]+\.[0-9]+\.[0-9]+')
test -n "$PIN"
grep -Fq "Blood \`$PIN\`" "$SKILL_DIR/SKILL.md" || { echo "FAIL: SKILL.md toolchain mismatch (expected $PIN)" >&2; exit 1; }
grep -Fq "Blood](https://github.com/anomalyco/blood) \`$PIN\`" "$ROOT/README.md" || { echo "FAIL: README.md toolchain mismatch (expected $PIN)" >&2; exit 1; }
grep -Fq "\`$PIN\`" "$ROOT/AGENTS.md" || { echo "FAIL: AGENTS.md toolchain mismatch (expected $PIN)" >&2; exit 1; }
grep -Fq "blood-$PIN-linux-x86_64.tar.gz" "$ROOT/.github/workflows/ci.yml" || { echo "FAIL: ci.yml toolchain mismatch (expected $PIN)" >&2; exit 1; }

echo "[2/4] Checking all referenced files in SKILL.md and AGENTS.md exist..."
for rel in \
    "references/widgets.md" \
    "references/ownership-and-traps.md" \
    "references/headless-testing.md" \
    "examples/counter/main.blood" \
    "examples/form_validation/main.blood" \
    "examples/list_detail/main.blood" \
    "examples/non_copy_msg/main.blood" \
    "examples/plain_gtk/main.blood"; do
    test -f "$SKILL_DIR/$rel" || { echo "FAIL: missing $SKILL_DIR/$rel" >&2; exit 1; }
done

echo "[3/4] Checking skill docs for stale removed API symbols..."
if grep -rnE '\b(AlertOpts|InfoOpts|StatusOpts|items_nl)\b' "$SKILL_DIR"; then
    echo "FAIL: stale symbol found in $SKILL_DIR" >&2
    exit 1
fi
if grep -rnE 'v\.expand\((true|false),' "$SKILL_DIR/references/" "$SKILL_DIR/examples/"; then
    echo "FAIL: old 2-bool v.expand call found in $SKILL_DIR" >&2
    exit 1
fi

echo "[4/4] Building skill plain_gtk recipe and verifying zero libadwaita-1 linkage..."
mkdir -p "$ROOT/target"
(cd "$ROOT" && blood build skill_plain_gtk.main --release -o target/skill-plain-gtk)
ldd "$ROOT/target/skill-plain-gtk" | grep -q libgtk-4
! ldd "$ROOT/target/skill-plain-gtk" | grep -q libadwaita

echo "All skill anti-drift checks passed (Blood $PIN)."

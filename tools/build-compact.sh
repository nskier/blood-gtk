#!/usr/bin/env bash
# Build a compact Blood 0.0.28 release executable using supported driver flags.
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: tools/build-compact.sh [--opt s|z|2|3] [--no-strip] ENTRY -o OUTPUT
  --opt s|z|2|3  LLVM optimization level (default: s)
  --no-strip     Skip strip --strip-all on the final executable
  -o PATH        Output executable path (required)
  -h, --help     Show this help message
EOF
}

opt=s; out=""; entry=""; do_strip=1
while [[ $# -gt 0 ]]; do
    case $1 in
        --opt) [[ $# -ge 2 ]] || { usage >&2; exit 2; }; opt=$2; shift 2 ;;
        --opt=*) opt=${1#*=}; shift ;;
        -o|--output) [[ $# -ge 2 ]] || { usage >&2; exit 2; }; out=$2; shift 2 ;;
        -o=*|--output=*) out=${1#*=}; shift ;;
        --no-strip) do_strip=0; shift ;;
        -h|--help) usage; exit 0 ;;
        -*) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
        *) [[ -z $entry ]] || { usage >&2; exit 2; }; entry=$1; shift ;;
    esac
done

case $opt in
    s|z|2|3) ;;
    *) echo "Unsupported --opt level: $opt (expected s, z, 2, or 3)" >&2; exit 2 ;;
esac

if [[ -z $entry || -z $out || ( -e $out && ! -f $out ) ]]; then
    usage >&2
    exit 2
fi

command -v blood >/dev/null || { echo "Missing required tool: blood" >&2; exit 1; }
if [[ $do_strip -eq 1 ]]; then
    command -v strip >/dev/null || { echo "Missing required tool: strip" >&2; exit 1; }
fi

if [[ -z ${BLOOD_USE_MOLD+x} ]] && command -v mold >/dev/null 2>&1; then
    export BLOOD_USE_MOLD=1
fi

dir=$(dirname -- "$out")
mkdir -p -- "$dir"
tmp=$(mktemp -d -- "$dir/.compact.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT

blood build "$entry" --release --opt "$opt" --lto full --strip-blame -o "$tmp/app"
if [[ $do_strip -eq 1 ]]; then
    strip --strip-all "$tmp/app"
fi
mv -fT -- "$tmp/app" "$out"
printf 'Built %s (%s bytes)\n' "$out" "$(stat -c %s -- "$out")"

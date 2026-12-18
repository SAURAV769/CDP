#!/bin/bash
set -e

FORCE=0
if [ "${1:-}" = "--force" ]; then
  FORCE=1
fi

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
VFILE="$ROOT_DIR/version.properties"

if [ ! -f "$VFILE" ]; then
  cat > "$VFILE" <<'EOF'
VERSION_CODE=24
VERSION_NAME=2.1.24
EOF
  exit 0
fi

# Skip if version.properties was already modified since HEAD (avoid double-bumping)
if [ "$FORCE" -eq 0 ] && git -C "$ROOT_DIR" rev-parse --verify HEAD >/dev/null 2>&1; then
  if ! git -C "$ROOT_DIR" diff --quiet HEAD -- version.properties; then
    exit 0
  fi
fi

CUR_CODE=$(sed -n 's/^VERSION_CODE=//p' "$VFILE" | tr -d '[:space:]')
CUR_CODE=${CUR_CODE:-23}
NEW_CODE=$((CUR_CODE + 1))

CUR_NAME=$(sed -n 's/^VERSION_NAME=//p' "$VFILE" | tr -d '[:space:]')
PREFIX=$(printf '%s' "${CUR_NAME:-2.1.0}" | awk -F. '{print $1 "." $2}')
[ -n "$PREFIX" ] || PREFIX="2.1"
NEW_NAME="${PREFIX}.${NEW_CODE}"

cat > "$VFILE" <<EOF
VERSION_CODE=$NEW_CODE
VERSION_NAME=$NEW_NAME
EOF

#!/usr/bin/env bash
set -euo pipefail
command -v sfdk >/dev/null 2>&1 || { echo "ERROR: sfdk not found. Install/configure Sailfish SDK." >&2; exit 2; }
pushd mobile/sailfish >/dev/null
if [[ -n "${1:-}" ]]; then sfdk config "target=$1"; fi
sfdk build
popd >/dev/null

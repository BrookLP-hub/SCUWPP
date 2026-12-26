#!/usr/bin/env bash
# SCUWPP host/ patch applier — Severed Chains pinned at ab5dfe5, AGPLv3.
# Applies all patches under host/patches-scuwpp/ in order. Idempotent: skips
# already-applied patches via git apply --check.
set -euo pipefail
cd "$(dirname "$0")/severed-chains"
for p in ../patches-scuwpp/*.patch; do
  if git apply --check "$p" 2>/dev/null; then
    git apply "$p"
    echo "applied: $p"
  else
    echo "already applied or not applicable: $p" >&2
    exit 1
  fi
done

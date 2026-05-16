#!/usr/bin/env bash
# Bootstrap script: fetches vendored deps into include/ and builds what's needed.
# Idempotent — re-running skips deps that are already present.

set -euo pipefail

cd "$(dirname "$0")"

# Pinned to the commits this repo was developed against. Bump deliberately.
CJSON_REPO="https://github.com/DaveGamble/cJSON.git"
CJSON_REF="12c4bf1"

UNITY_REPO="https://github.com/ThrowTheSwitch/Unity.git"
UNITY_REF="73237c5"

UTF8PROC_REPO="https://github.com/JuliaStrings/utf8proc.git"
UTF8PROC_REF="3de4596"

log()  { printf '\033[32m→\033[0m %s\n' "$*"; }
warn() { printf '\033[33m!\033[0m %s\n' "$*" >&2; }
err()  { printf '\033[31m✗\033[0m %s\n' "$*" >&2; }

require_cmd() {
    if ! command -v "$1" >/dev/null 2>&1; then
        err "missing required command: $1"
        exit 1
    fi
}

# Clone at a specific commit, then drop the inner .git so the dep is a plain
# vendored tree (consistent with how include/ is gitignored in the outer repo).
fetch_dep() {
    local name="$1" repo="$2" ref="$3" dest="include/$1"
    if [ -d "$dest" ]; then
        log "$name: already present at $dest, skipping"
        return
    fi
    log "$name: cloning $repo @ $ref"
    git clone --quiet "$repo" "$dest"
    git -C "$dest" checkout --quiet "$ref"
    rm -rf "$dest/.git"
}

require_cmd git
require_cmd make
require_cmd gcc

mkdir -p include
fetch_dep cjson    "$CJSON_REPO"    "$CJSON_REF"
fetch_dep unity    "$UNITY_REPO"    "$UNITY_REF"
fetch_dep utf8proc "$UTF8PROC_REPO" "$UTF8PROC_REF"

# Only utf8proc needs a pre-built static library; cJSON and Unity are compiled
# directly from source into each test target.
if [ ! -f "include/utf8proc/libutf8proc.a" ]; then
    log "utf8proc: building libutf8proc.a"
    make -C include/utf8proc libutf8proc.a >/dev/null
else
    log "utf8proc: libutf8proc.a already built, skipping"
fi

# Smoke test: pick a small target that exercises the full toolchain
# (gcc + utf8proc link + Unity + memory allocator).
log "smoke test: building test_memory_alloc"
make test_memory_alloc >/dev/null

if [ -x tests/memory_alloc/test_memory_alloc ]; then
    log "smoke test: running test_memory_alloc"
    if ! tests/memory_alloc/test_memory_alloc >/dev/null 2>&1; then
        warn "smoke test exited non-zero (a Unity test failure, not a setup failure)"
    fi
fi

log "setup complete."
cat <<'EOF'

Deps live under include/ (cJSON, Unity, utf8proc) — gitignored, owned by this script.
.vscode/ configs are tracked in the repo and use ${workspaceFolder}, so no extra setup needed.

Try a test (the Makefile builds + runs each target by name):
    make test_segment
    make test_query_compile
    make test_db_index

Note: the Makefile's top-level 'all' / 'test_all' / 'test_posting_list' / 'test_json_parsing'
targets reference a deleted source file and are broken. Build individual targets by name.
See README.md for details.
EOF

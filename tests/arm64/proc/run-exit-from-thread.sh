#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/../../.." && pwd)"
CC="${CC:-clang}"
ISH_BIN="${ISH_BIN:-$PROJECT_DIR/build-arm64-linux/ish}"
ROOTFS="${ROOTFS:-$PROJECT_DIR/debian-arm64-fakefs}"
TIMEOUT_S="${TIMEOUT_S:-30}"
HOST_TMP="$(mktemp -d)"
trap 'rm -rf "$HOST_TMP"' EXIT

test "$(uname -m)" = aarch64 || { echo 'native AArch64 oracle required' >&2; exit 1; }
test -x "$ISH_BIN"
test -d "$ROOTFS"
"$CC" -O2 -static -pthread -Wall -Wextra -Werror "$SCRIPT_DIR/exit-from-thread.c" -o "$HOST_TMP/exit-from-thread"
status=0
timeout "$TIMEOUT_S" "$HOST_TMP/exit-from-thread" || status=$?
test "$status" = 3 || { echo "native exit status $status, expected 3" >&2; exit 1; }
tar -C "$HOST_TMP" -cf - exit-from-thread |
    timeout "$TIMEOUT_S" "$ISH_BIN" -f "$ROOTFS" /bin/sh -c \
        'mkdir -p /tmp/arm64-exit-from-thread && tar -xf - -C /tmp/arm64-exit-from-thread'
# The fixture runs as init (pid 1), so its exit status is the emulator's.
status=0
timeout "$TIMEOUT_S" "$ISH_BIN" -f "$ROOTFS" /tmp/arm64-exit-from-thread/exit-from-thread || status=$?
test "$status" = 3 || { echo "guest exit status $status, expected 3 (124 = timeout)" >&2; exit 1; }
echo 'exit-from-thread-gate-ok'

#!/bin/sh
# Use the same release data as the complete Linux ST.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 SYSTEM_TEST_CHECKOUT Q43_DATA OUTPUT" >&2; exit 2; }
here=$(cd "$(dirname "$0")/.." && pwd)
system=$(cd "$1" && pwd)
data=$(cd "$2" && pwd)
mkdir -p "$3"
out=$(cd "$3" && pwd)
test -f "$data/issue.inc" && test -f "$data/tiles.bin" && test -f "$data/data.bin" && test -f "$data/objects.bin" || exit 1
mkdir -p "$out/include"
# The shared native wait/IRQ code includes workload.h. Unused fixed-image
# helpers are linker-garbage-collected; the full graph uses a streamed window.
cat > "$out/include/layout.h" <<'END'
#define CASE_ID "09_04_q43_bootstrap"
#define IMAGE_LINES 1U
#define GOLDEN_WORDS 1U
#define OUTPUT_COUNT 0U
END
cc -O2 -Wall -Wextra -Werror -fPIC -shared "$system/src/q43_stream.c" -o "$out/q43_host_stream.so"
AM_HOME=$(cd "$here/../.." && pwd) make -s -C "$here" -f src/09_ckks/q43_native.mk image ARCH=riscv64-xs \
 Q43_OUT="$out" Q43_DATA="$data" CROSS_COMPILE="${CROSS_COMPILE:-riscv64-unknown-linux-gnu-}"

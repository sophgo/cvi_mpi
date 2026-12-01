#!/bin/bash
# Host-side unit test runner for the 2D by-ISO LUT transpose (phobos3 D1).
# Builds test_lut_transpose_host.c (self-contained, no SDK headers) with
# -Wall -Wextra -Werror -O2, runs it, then re-runs an ASan build.
set -e

cd "$(dirname "$0")"

run_case() {
	local label="$1"
	shift
	echo "=== $label: $* ==="
	"$@"
}

run_case "build"  gcc -Wall -Wextra -Werror -O2 -o test_lut_transpose_host test_lut_transpose_host.c
run_case "run"    ./test_lut_transpose_host

run_case "build-asan" gcc -Wall -Wextra -Werror -O1 -g -fsanitize=address -o test_lut_transpose_host_asan test_lut_transpose_host.c
run_case "run-asan"   ./test_lut_transpose_host_asan

rm -f test_lut_transpose_host test_lut_transpose_host_asan

echo "ALL PASS"

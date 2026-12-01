#!/bin/bash
# run.sh - Quick verification script for rpcjson-client
#
# Starts isp-daemon2 in pqtool mode, waits for it to stabilize,
# then runs a series of JSON-RPC client tests.
#
# Usage:
#   ./run.sh                    # use default port 5566
#   ./run.sh --port 5567        # use custom port
#   ./run.sh --no-daemon        # skip starting daemon (already running)

# Note: NOT using set -e because daemon kill/wait returns non-zero

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(cd "${SCRIPT_DIR}/../../build" 2>/dev/null && pwd)"
CLIENT="${SCRIPT_DIR}/rpcjson_client.py"
TESTER="${SCRIPT_DIR}/rpcjson_test.py"

PORT=5566
START_DAEMON=true

while [[ $# -gt 0 ]]; do
    case $1 in
        --port) PORT="$2"; shift 2 ;;
        --no-daemon) START_DAEMON=false; shift ;;
        --help) echo "Usage: $0 [--port PORT] [--no-daemon]"; exit 0 ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

pass() { echo -e "\033[32m  PASS\033[0m $*"; }
fail() { echo -e "\033[31m  FAIL\033[0m $*"; FAILED=1; }

echo "============================================"
echo " rpcjson-client verification"
echo "============================================"
echo " Daemon    : ${BUILD_DIR}/run_pqtool_mode.sh"
echo " Client    : ${CLIENT}"
echo " Port      : ${PORT}"
echo "============================================"
echo ""

# Start daemon
if [ "$START_DAEMON" = true ]; then
    echo "[1] Starting isp-daemon2 on port ${PORT}..."
    PORT_OFFSET=$((PORT - 5566))
    "${BUILD_DIR}/run_pqtool_mode.sh" 1920 1080 3 0 "${PORT_OFFSET}" 2>/dev/null &
    DAEMON_PID=$!
    echo "    Daemon PID: ${DAEMON_PID}"

    # Wait for daemon to stabilize
    echo "    Waiting for daemon to stabilize..."
    sleep 5

    # Verify daemon is running
    if ! kill -0 "$DAEMON_PID" 2>/dev/null; then
        echo "    Daemon failed to start!"
        exit 1
    fi
    pass "Daemon started"
    echo ""
fi

# Run tests
FAILED=

echo "[2] Running JSON-RPC tests..."
echo ""

# Test 1: Get version
echo -n "    CVI_GetVersion ... "
OUTPUT=$(python3 "${CLIENT}" --port "${PORT}" raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}' 2>&1)
if echo "$OUTPUT" | grep -q '"Version"'; then
    pass "returns version info"
else
    fail "unexpected output: $(echo "$OUTPUT" | head -1)"
fi

# Test 2: Get Sharpen
echo -n "    CVI_ISP_GetSharpenAttr ... "
OUTPUT=$(python3 "${CLIENT}" --port "${PORT}" get Sharpen 2>&1)
if echo "$OUTPUT" | grep -q '"Enable"'; then
    pass "returns Sharpen parameters"
else
    fail "unexpected output"
fi

# Test 3: Get BNR
echo -n "    CVI_ISP_GetBNRAttr ... "
OUTPUT=$(python3 "${CLIENT}" --port "${PORT}" get BNR 2>&1)
if echo "$OUTPUT" | grep -q '"PreFilterEnable"'; then
    pass "returns BNR parameters"
else
    fail "unexpected output"
fi

# Test 4: Batch request
echo -n "    Batch (Sharpen + BNR) ... "
OUTPUT=$(python3 "${CLIENT}" --port "${PORT}" batch \
    '{"method":"CVI_ISP_GetSharpenAttr","params":{"s32ViPipe":0},"id":1}' \
    '{"method":"CVI_ISP_GetBNRAttr","params":{"s32ViPipe":0},"id":2}' 2>&1)
if echo "$OUTPUT" | grep -q '"PreFilterEnable"'; then
    pass "returns both module parameters"
else
    fail "unexpected output"
fi

# Test 5: Error handling - invalid method
echo -n "    Error handling (invalid method) ... "
OUTPUT=$(python3 "${CLIENT}" --port "${PORT}" raw '{"jsonrpc":"2.0","method":"InvalidMethod","id":99}' 2>&1 || true)
if echo "$OUTPUT" | grep -q 'Method Not Found'; then
    pass "correctly reports Method Not Found"
else
    fail "unexpected error output"
fi

# Test 6: Error handling - wrong port
echo -n "    Error handling (connection refused) ... "
OUTPUT=$(python3 "${CLIENT}" --port 9999 raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}' 2>&1 || true)
if echo "$OUTPUT" | grep -q 'Connection refused'; then
    pass "correctly reports connection refused"
else
    fail "unexpected error output"
fi

# Test 7: Parameter round-trip test (all modules)
echo ""
echo "[3] Running parameter round-trip tests (all modules)..."
echo ""
python3 "${TESTER}" --port "${PORT}"
TEST_EXIT=$?
if [ $TEST_EXIT -eq 0 ]; then
    pass "all parameter tests passed"
else
    fail "parameter tests failed (exit code: $TEST_EXIT)"
fi

echo ""
echo "============================================"
if [ -z "$FAILED" ]; then
    echo -e " \033[32mAll tests passed!\033[0m"
    RESULT=0
else
    echo -e " \033[31mSome tests failed!\033[0m"
    RESULT=1
fi
echo "============================================"

# Cleanup
if [ "$START_DAEMON" = true ] && kill -0 "$DAEMON_PID" 2>/dev/null; then
    echo ""
    echo "Stopping daemon (PID: ${DAEMON_PID})..."
    kill "$DAEMON_PID" 2>/dev/null
    wait "$DAEMON_PID" 2>/dev/null
    true  # Ensure exit code is controlled by RESULT
fi

exit $RESULT

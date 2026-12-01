# rpcjson-client

JSON-RPC 2.0 client for **isp-daemon2** — simulates pqtool behavior for reading and writing ISP module parameters over TCP.

## Prerequisites

- Python 3.6+ (stdlib only, no pip dependencies)
- `isp-daemon2` (or `isp-tool-daemon-cmodel` in pqtool mode) running on target

## Quick Start

Start the daemon first:

```bash
cd build/
./run_pqtool_mode.sh
# Wait for pipeline to stabilize (~5s)
```

Then use the client:

```bash
# Get version
python3 rpcjson_client.py raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}'

# Read Sharpen parameters
python3 rpcjson_client.py get Sharpen

# Read BNR parameters
python3 rpcjson_client.py get BNR

# Write a parameter
python3 rpcjson_client.py set Sharpen '{"stManual":{"EE2SharpStr":80}}'
```

## Commands

| Command | Description | Example |
|---------|-------------|---------|
| `get <Module>` | Read module parameters (`CVI_ISP_Get{Module}Attr`) | `get Sharpen` |
| `set <Module> <JSON>` | Write module parameters (`CVI_ISP_Set{Module}Attr`) | `set BNR '{"stManual":{"FilterKsize":1}}'` |
| `raw <JSON>` | Send raw JSON-RPC request | `raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}'` |
| `batch <JSON>...` | Send multiple JSON-RPC requests | `batch '<req1>' '<req2>'` |

### Common Options

| Option | Default | Description |
|--------|---------|-------------|
| `--host` | `localhost` | isp-daemon2 host address |
| `--port` | `5566` | TCP port |
| `--timeout` | `10.0` | Connection timeout (seconds) |
| `--vi-pipe` | `0` | VI pipe ID for get/set commands |

## Available Methods

The daemon registers ~170 JSON-RPC methods. Key categories:

**ISP Modules** (use `get`/`set`):
- `BNR`, `Demosaic`, `Sharpen`, `CNR`, `DRC`, `Gamma`, `CCM`, `TNR`, `LDCI`, `DCI`, `Mono`, etc.

**System** (use `raw`):
- `CVI_GetVersion`, `CVI_GetTopInfo`, `CVI_GetChipInfo`, `CVI_GetWDRInfo`, `CVI_GetDRCHistogramInfo`

**Statistics** (use `raw`):
- `CVI_QueryExposureInfo`, `CVI_QueryWBInfo`, `CVI_Get3AStatisticsInfo`, `CVI_GetAFStatisticsInfo`

**Operations** (use `raw`):
- `CVI_I2cRead`, `CVI_I2cWrite`, `CVI_RegGet`, `CVI_RegSet`

> **Tip**: `get X` auto-expands to `CVI_ISP_GetXAttr`. For methods that don't follow this pattern (like `CVI_GetVersion`), use `raw`.

## Python API

```python
from rpcjson_client import RpcJsonClient

client = RpcJsonClient(host="localhost", port=5566)
client.connect()

# Read parameters
sharpen = client.get("Sharpen")
print(sharpen["Enable"])

# Write parameters
client.set("Sharpen", {"stManual": {"EE2SharpStr": 80}})

# Raw call
version = client.call("CVI_GetVersion")

# Batch
results = client.batch_call([
    {"method": "CVI_ISP_GetSharpenAttr", "params": {"s32ViPipe": 0}, "id": 1},
    {"method": "CVI_ISP_GetBNRAttr",    "params": {"s32ViPipe": 0}, "id": 2},
])

client.disconnect()

# Or use context manager
with RpcJsonClient() as client:
    sharpen = client.get("Sharpen")
```

## Verification

```bash
./run.sh              # Full test suite (starts daemon, runs basic tests + parameter round-trip, stops daemon)
./run.sh --port 5567  # Custom port
./run.sh --no-daemon  # Skip daemon start (already running)
```

## Parameter Round-Trip Test

Auto-generates test cases from the module parameter Excel file and tests each parameter:
write value → read back → compare → restore original.

```bash
# Test all modules
python3 rpcjson_test.py

# Test specific modules
python3 rpcjson_test.py --modules BLC,BNR,CCM

# Custom daemon connection
python3 rpcjson_test.py --host 192.168.1.10 --port 5566

# Verbose output (show every test result)
python3 rpcjson_test.py --verbose
```

The test runs in two phases per API:

**Phase 1 — Per-parameter tests (min/mid/max):**
1. Reads parameter definitions from `../code_gen/module_param/isp_module_param_phobos3.xlsx`
2. Recursively expands nested struct members (e.g., LSC LUT arrays, CCM matrices)
3. For each leaf parameter:
   - Reads the full struct via `CVI_ISP_Get{Api}Attr`
   - Modifies **one** member to test values (min, max, mid of its range)
   - Writes the **entire** struct back via `CVI_ISP_Set{Api}Attr`
   - Reads again and compares the **entire** struct to ensure no corruption
   - Restores the original values

**Phase 2 — Module-level random test:**
- After all individual tests, sets **all** parameters to random values at once
- Writes the entire struct, reads back, compares the entire struct
- Restores the original values

Notes:
- `byISO`/`byLV`/`byCT` auto-managed parameters (`stAuto`) are tested — the daemon accepts these values
- Nested struct members (e.g., `LscGainLut[0].RGain`, `stManual.CCM`) are recursively expanded from Excel
- Enum-type parameters are tested with valid enum indices, not random values

## Protocol

```
Client                           isp-daemon2 (port 5566)
  |                                    |
  |--- TCP connect ------------------->|
  |                                    |
  |--- {"jsonrpc":"2.0",              |
  |     "method":"CVI_ISP_GetXXXAttr", |
  |     "id":1} --------------------->|
  |                                    |
  |<-- {"jsonrpc":"2.0",              |
  |     "result":{"status":0,          |
  |       "params":{...}},            |
  |     "id":1} ----------------------|
  |                                    |
  |--- close ------------------------>|
```

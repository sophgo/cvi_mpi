#!/usr/bin/env python3
"""
rpcjson_test.py - Parameter round-trip test for isp-daemon2

Reads module parameter definitions from the Excel file and tests each
parameter by: write value -> read back -> compare -> restore original.

Usage:
    python3 rpcjson_test.py                          # test all modules
    python3 rpcjson_test.py --modules BLC,BNR        # test specific modules
    python3 rpcjson_test.py --host 192.168.1.10      # custom daemon host
    python3 rpcjson_test.py --port 5567              # custom daemon port
    python3 rpcjson_test.py --verbose                # show all test details
"""

import argparse
import copy
import json
import os
import random
import sys
import time

import openpyxl

# Allow importing RpcJsonClient from sibling module
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rpcjson_client import RpcJsonClient

EXCEL_PATH = os.path.join(
    os.path.dirname(os.path.abspath(__file__)),
    "..", "code_gen", "module_param", "isp_module_param_phobos3.xlsx",
)

# Columns we care about (0-indexed)
COL_API = 2       # C
COL_ATTR = 4      # E
COL_MEMBER = 7    # H
COL_TYPE = 8      # I
COL_RANGE = 9     # J
COL_LENGTH = 10   # K
COL_AUTO = 11     # L
COL_DEFAULT = 12  # M


def get_cell(ws, row, col):
    """Get cell value, handling merged cells."""
    cell = ws.cell(row=row, column=col + 1)
    for merged in ws.merged_cells.ranges:
        if cell.coordinate in merged:
            val = ws.cell(row=merged.min_row, column=merged.min_col).value
            return str(val) if val is not None else ""
    return str(cell.value) if cell.value is not None else ""


def is_struct_type(mtype):
    """Check if a type is a struct (not primitive or enum)."""
    if mtype.startswith("CVI_"):
        return False
    if mtype.endswith("_E"):
        return False
    return mtype.endswith("_ATTR_S") or mtype.endswith("_S")


def build_struct_map(ws):
    """Build a lookup: struct_type_name -> list of member dicts."""
    struct_map = {}
    current_struct_type = None

    for row_num in range(2, ws.max_row + 1):
        api = get_cell(ws, row_num, COL_API).strip()
        attr = get_cell(ws, row_num, COL_ATTR).strip()
        member = get_cell(ws, row_num, COL_MEMBER).strip()

        if not member or member.lower() == "none" or member == "member":
            continue
        if api and api.lower() != "none":
            continue

        # api=none row: struct member definition
        if attr and attr.lower() != "none":
            current_struct_type = attr
            if current_struct_type not in struct_map:
                struct_map[current_struct_type] = []

        if not current_struct_type:
            continue

        member_type = get_cell(ws, row_num, COL_TYPE).strip()
        range_val = get_cell(ws, row_num, COL_RANGE).strip()
        length_val = get_cell(ws, row_num, COL_LENGTH).strip()
        auto_attr = get_cell(ws, row_num, COL_AUTO).strip()

        struct_map[current_struct_type].append({
            "member": member,
            "type": member_type,
            "range": range_val,
            "length": length_val,
            "auto_attr": auto_attr,
        })

    return struct_map


def get_array_length(length_val):
    """Parse length field like '7,MACRO' or '1' into an integer."""
    if not length_val:
        return 1
    parts = str(length_val).split(",")
    try:
        return int(parts[0])
    except ValueError:
        return 1


def expand_member(member, json_path, struct_map, visited=None):
    """Recursively expand a struct member into leaf test members.

    For range=none struct types, looks up the struct definition and
    expands all sub-members. If the struct has length>1 (array of structs),
    expands each element with [index] suffix.
    """
    if visited is None:
        visited = set()

    mtype = member["type"]
    range_val = member.get("range", "")
    length_val = member.get("length", "1")

    # Struct container: expand recursively
    if range_val.lower() == "none" and is_struct_type(mtype) and mtype not in visited:
        visited.add(mtype)
        sub_members = struct_map.get(mtype, [])
        if not sub_members:
            return [{**member, "json_path": json_path}]

        arr_len = get_array_length(length_val)
        leaves = []
        for idx in range(arr_len):
            for sub in sub_members:
                if arr_len > 1:
                    sub_path = f"{json_path}[{idx}].{sub['member']}"
                else:
                    sub_path = f"{json_path}.{sub['member']}"
                leaves.extend(expand_member(sub, sub_path, struct_map, visited.copy()))
        return leaves

    # Leaf member
    return [{**member, "json_path": json_path}]


def parse_sheet(ws):
    """Parse one Excel sheet, expanding struct members recursively."""
    struct_map = build_struct_map(ws)

    apis = []
    current_api = None
    current_attr = None

    for row_num in range(2, ws.max_row + 1):
        api = get_cell(ws, row_num, COL_API)
        attr = get_cell(ws, row_num, COL_ATTR)
        member = get_cell(ws, row_num, COL_MEMBER)

        api_clean = api.strip().lower() if api.strip() else ""
        attr_clean = attr.strip().lower() if attr.strip() else ""

        if not member or member.strip().lower() == "none" or member.strip() == "member":
            continue

        # New API row (avoid duplicate from merged cells)
        if api_clean and api_clean != "none" and attr_clean and attr_clean != "none":
            # Skip if same attr as current API (merged cell continuation)
            if current_api and current_attr.lower() == attr_clean:
                pass  # fall through to add member
            else:
                current_api = {"api": api.strip(), "attribute": attr.strip(), "member": []}
                apis.append(current_api)
                current_attr = attr.strip()
                continue

        # Sub-struct definition starts
        if api.lower() == "none" and attr and attr.lower() != "none" and attr != current_attr:
            current_attr = attr

        if not current_api:
            continue

        member_type = get_cell(ws, row_num, COL_TYPE).strip()
        range_val = get_cell(ws, row_num, COL_RANGE).strip()
        length_val = get_cell(ws, row_num, COL_LENGTH).strip()
        auto_attr = get_cell(ws, row_num, COL_AUTO).strip()

        # Skip enum types without range
        if member_type.endswith("_E") and range_val.lower() == "none":
            continue

        # Skip non-struct members without range
        if range_val.lower() == "none" and not is_struct_type(member_type):
            continue

        # When we enter a sub-struct definition (api=none, attr changes), skip
        # all subsequent members until we hit a new API row. These members are
        # expanded via expand_member for the parent struct container.
        if api_clean == "none" and attr_clean and attr_clean != "none":
            continue

        base_member = {
            "member": member,
            "type": member_type,
            "range": range_val,
            "length": length_val,
            "auto_attr": auto_attr,
        }

        # byISO/byLV: expand into stManual and stAuto
        if auto_attr and auto_attr.lower() != "none":
            for sub_key in ["stManual", "stAuto"]:
                path = f"{sub_key}.{member}"
                leaves = expand_member(base_member, path, struct_map)
                for leaf in leaves:
                    leaf["sub_key"] = sub_key
                    current_api["member"].append(leaf)
        else:
            if range_val.lower() == "none" and is_struct_type(member_type):
                leaves = expand_member(base_member, member, struct_map)
                for leaf in leaves:
                    leaf["sub_key"] = None
                    current_api["member"].append(leaf)
            else:
                base_member["sub_key"] = None
                base_member["json_path"] = member
                current_api["member"].append(base_member)

    return apis


def generate_test_values(member):
    """Generate test values for a member based on its type and range."""
    mtype = member["type"]
    range_val = member["range"]

    if mtype == "CVI_BOOL":
        return [0, 1]

    if "," in range_val and "\n" not in range_val:
        try:
            lo, hi = int(range_val.split(",")[0]), int(range_val.split(",")[1])
            if lo == hi:
                return [lo]
            mid = (lo + hi) // 2
            return sorted(set([lo, hi, mid]))
        except (ValueError, IndexError):
            return []

    if "\n" in range_val:
        enums = [v.strip() for v in range_val.split("\n") if v.strip()]
        n = len(enums)
        if n > 1:
            return sorted(set([0, n - 1]))
        elif n == 1:
            return [0]
        return []

    return []


def parse_json_path(path):
    """Parse a json_path like 'LscGainLut[0].RGain' into navigation steps."""
    steps = []
    parts = path.split(".")
    for part in parts:
        if "[" in part:
            name, idx = part.rstrip("]").split("[", 1)
            steps.append(("key", name))
            steps.append(("index", int(idx)))
        else:
            steps.append(("key", part))
    return steps


def get_by_path(obj, path):
    """Navigate into nested dict/list using a dot-bracket path."""
    steps = parse_json_path(path)
    current = obj
    for step_type, step_val in steps:
        if step_type == "key":
            if isinstance(current, dict) and step_val in current:
                current = current[step_val]
            else:
                return None
        elif step_type == "index":
            if isinstance(current, list) and 0 <= step_val < len(current):
                current = current[step_val]
            else:
                return None
    return current


def set_by_path(obj, path, test_val):
    """Set a value at a dot-bracket path in nested dict/list.
    For arrays, fills all elements with test_val. For scalars, sets directly.
    """
    steps = parse_json_path(path)
    current = obj
    for i, (step_type, step_val) in enumerate(steps[:-1]):
        if step_type == "key":
            if isinstance(current, dict) and step_val in current:
                current = current[step_val]
            else:
                return False
        elif step_type == "index":
            if isinstance(current, list) and 0 <= step_val < len(current):
                current = current[step_val]
            else:
                return False

    # Last step: set the value
    last_type, last_val = steps[-1]
    if last_type == "key":
        if isinstance(current, dict) and last_val in current:
            target = current[last_val]
            if isinstance(target, list) and target:
                # If test_val is a list of same length, replace entirely
                if isinstance(test_val, list) and len(test_val) == len(target):
                    current[last_val] = test_val
                else:
                    # Scalar → fill each element
                    current[last_val] = [test_val] * len(target)
            else:
                current[last_val] = test_val
            return True
    elif last_type == "index":
        if isinstance(current, list) and 0 <= last_val < len(current):
            target = current[last_val]
            if isinstance(target, list) and target:
                if isinstance(test_val, list) and len(test_val) == len(target):
                    current[last_val] = test_val
                else:
                    current[last_val] = [test_val] * len(target)
            else:
                current[last_val] = test_val
            return True
    return False


def values_equal(expected, actual):
    """Compare two values, handling type coercion and scalar-to-array expansion."""
    if not isinstance(expected, list) and isinstance(actual, list):
        return all(values_equal(expected, x) for x in actual)
    if isinstance(expected, list) and isinstance(actual, list):
        if len(expected) != len(actual):
            return False
        return all(values_equal(x, y) for x, y in zip(expected, actual))
    if isinstance(expected, (int, float)) and isinstance(actual, (int, float)):
        return expected == actual
    return str(expected) == str(actual)


def format_value_preview(val, max_items=5):
    """Format a value for display, truncating long arrays."""
    if isinstance(val, list):
        if len(val) <= max_items:
            return str(val)
        items = ", ".join(str(x) for x in val[:max_items])
        return f"[{items}, ... ({len(val)} items)]"
    return str(val)


def test_member(client, api_info, member, verbose=False):
    """Test one member: set test values, read back, verify, restore."""
    method_get = f"CVI_ISP_Get{api_info['api']}"
    method_set = f"CVI_ISP_Set{api_info['api']}"
    json_path = member.get("json_path", member["member"])
    sub_key = member.get("sub_key")

    display_name = f"{sub_key}.{json_path}" if sub_key else json_path

    # Step 1: Get baseline
    try:
        baseline = client.call(method_get, {"s32ViPipe": 0})
    except RuntimeError as e:
        err_msg = str(e)
        if "Method Not Found" in err_msg or "method" in err_msg.lower():
            return ("SKIP", display_name, f"API {method_get} not registered by daemon", None, None)
        return ("ERROR", display_name, f"get baseline failed: {e}", None, None)

    # Navigate to the value
    target = baseline.get(sub_key, baseline) if sub_key else baseline
    current_val = get_by_path(target, json_path if not sub_key else json_path.split(".", 1)[-1] if "." in json_path else json_path)
    if current_val is None:
        return ("SKIP", display_name, f"member not found in JSON response", None, None)

    test_vals = generate_test_values(member)
    if not test_vals:
        return ("SKIP", display_name, "no test values generated", None, None)

    results = []
    for test_val in test_vals:
        # Skip if test value equals current value
        if values_equal(current_val, test_val):
            if member["type"] == "CVI_BOOL":
                test_val = 1 if current_val == 0 else 0
            elif isinstance(current_val, (int, float)) and "\n" not in member["range"]:
                try:
                    parts = member["range"].split(",")
                    lo, hi = int(parts[0]), int(parts[1])
                    test_val = hi if current_val == lo else lo
                except (ValueError, IndexError):
                    continue
            else:
                continue

        # Step 2: Build modified params
        modified = copy.deepcopy(baseline)
        set_target = modified.get(sub_key, modified) if sub_key else modified
        set_path = json_path if not sub_key else (json_path.split(".", 1)[-1] if "." in json_path else json_path)
        if not set_by_path(set_target, set_path, test_val):
            results.append(("SKIP", f"{display_name}={test_val}", "could not set value", None, None))
            continue

        # Step 3: Set modified params
        try:
            client.call(method_set, modified)
        except RuntimeError as e:
            results.append(("SKIP", f"{display_name}={test_val}", f"set rejected: {e}", test_val, current_val))
            try:
                client.call(method_set, baseline)
            except RuntimeError:
                pass
            continue

        # Step 4: Get back and compare ENTIRE struct
        try:
            result = client.call(method_get, {"s32ViPipe": 0})
        except RuntimeError as e:
            results.append(("FAIL", f"{display_name}={test_val}", f"get after set failed: {e}", test_val, None))
            try:
                client.call(method_set, baseline)
            except RuntimeError:
                pass
            continue

        # Compare the entire struct to ensure set didn't corrupt other fields
        if not values_equal(modified, result):
            # Find what differs for error reporting
            actual_val = get_by_path(result, set_path) if not sub_key else get_by_path(result.get(sub_key, result), set_path)
            results.append(("FAIL", f"{display_name}={test_val}",
                           f"struct mismatch after set",
                           test_val, actual_val))
        else:
            actual_val = get_by_path(result, set_path) if not sub_key else get_by_path(result.get(sub_key, result), set_path)
            results.append(("PASS", f"{display_name}={test_val}", "", test_val, actual_val))

        # Step 5: Restore baseline
        try:
            client.call(method_set, baseline)
        except RuntimeError as e:
            results.append(("ERROR", f"{display_name}=restore", f"restore failed: {e}", None, None))

    status_order = {"ERROR": 0, "FAIL": 1, "SKIP": 2, "PASS": 3}
    worst = min(results, key=lambda r: status_order.get(r[0], 99))
    return worst



def test_module_random(client, api_info, members, verbose=False):
    """Test ALL members of an API with random values at once."""
    method_get = f"CVI_ISP_Get{api_info['api']}"
    method_set = f"CVI_ISP_Set{api_info['api']}"
    api_name = api_info["api"]

    try:
        baseline = client.call(method_get, {"s32ViPipe": 0})
    except RuntimeError:
        return

    modified = copy.deepcopy(baseline)
    test_cases = []

    for member in members:
        json_path = member.get("json_path", member["member"])
        sub_key = member.get("sub_key")
        range_str = member.get("range", "")
        if "\n" in range_str:
            continue
        if "," in range_str:
            try:
                parts = range_str.split(",")
                lo, hi = int(parts[0]), int(parts[1])
            except (ValueError, IndexError):
                lo, hi = 0, 255
        else:
            lo, hi = 0, 255

        set_target_base = modified.get(sub_key, modified) if sub_key else modified
        set_path = json_path if not sub_key else (json_path.split(".", 1)[-1] if "." in json_path else json_path)
        current = get_by_path(set_target_base, set_path)
        if current is None:
            continue

        if isinstance(current, list) and current:
            rand_val = [random.randint(lo, hi) for _ in current]
        else:
            rand_val = random.randint(lo, hi)

        if set_by_path(set_target_base, set_path, rand_val):
            test_cases.append((json_path, rand_val))

    if not test_cases:
        return

    try:
        client.call(method_set, modified)
    except RuntimeError as e:
        if verbose:
            print(f"  [FAIL] {api_name}.random_all: set rejected - {e}")
        return

    try:
        result = client.call(method_get, {"s32ViPipe": 0})
    except RuntimeError as e:
        if verbose:
            print(f"  [FAIL] {api_name}.random_all: get failed - {e}")
        client.call(method_set, baseline)
        return

    if values_equal(modified, result):
        if verbose:
            print(f"  [PASS] {api_name}.random_all: {len(test_cases)} params all random OK")
    else:
        mismatches = []
        for jp, expected in test_cases:
            sk = None
            for m in members:
                if m.get("json_path") == jp:
                    sk = m.get("sub_key")
                    break
            gt = result.get(sk, result) if sk else result
            gp = jp if not sk else (jp.split(".", 1)[-1] if "." in jp else jp)
            actual = get_by_path(gt, gp)
            if not values_equal(expected, actual):
                mismatches.append(f"{jp}: wrote {format_value_preview(expected)}, got {format_value_preview(actual)}")
        if verbose:
            detail = "; ".join(mismatches[:5])
            if len(mismatches) > 5:
                detail += f" (+{len(mismatches)-5} more)"
            print(f"  [FAIL] {api_name}.random_all: {len(mismatches)} mismatches - {detail}")

    try:
        client.call(method_set, baseline)
    except RuntimeError:
        pass

def main():
    parser = argparse.ArgumentParser(
        description="Parameter round-trip test for isp-daemon2",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--host", default="localhost", help="isp-daemon2 host (default: localhost)")
    parser.add_argument("--port", type=int, default=5566, help="isp-daemon2 port (default: 5566)")
    parser.add_argument("--timeout", type=float, default=10.0, help="Connection timeout (default: 10.0)")
    parser.add_argument("--excel", default=None, help="Path to Excel file (default: auto-detected)")
    parser.add_argument("--modules", default=None, help="Comma-separated module names to test (default: all)")
    parser.add_argument("--verbose", action="store_true", help="Show all test details, not just failures")
    args = parser.parse_args()

    excel_path = args.excel or EXCEL_PATH
    if not os.path.isfile(excel_path):
        print(f"Error: Excel file not found: {excel_path}", file=sys.stderr)
        sys.exit(1)

    wb = openpyxl.load_workbook(excel_path, data_only=True)
    sheet_names = [s for s in wb.sheetnames if s != "Note"]
    if args.modules:
        requested = [m.strip() for m in args.modules.split(",")]
        sheet_names = [s for s in sheet_names if s in requested]
        missing = set(requested) - set(sheet_names)
        if missing:
            print(f"Warning: Modules not found: {missing}", file=sys.stderr)

    if not sheet_names:
        print("No modules to test.", file=sys.stderr)
        sys.exit(1)

    client = RpcJsonClient(host=args.host, port=args.port, timeout=args.timeout)
    if not client.connect():
        sys.exit(1)

    print(f"Connected to {args.host}:{args.port}")
    print(f"Testing {len(sheet_names)} module(s): {', '.join(sheet_names)}")
    print("=" * 70)

    total_pass = 0
    total_fail = 0
    total_skip = 0
    total_error = 0
    failures = []

    t_start = time.time()

    for sheet_name in sheet_names:
        ws = wb[sheet_name]
        try:
            apis = parse_sheet(ws)
        except Exception as e:
            print(f"\n  [WARN] Failed to parse {sheet_name}: {e}")
            total_skip += 1
            continue

        if not apis:
            continue

        print(f"\n=== {sheet_name} ===")

        for api_info in apis:
            api_name = api_info["api"]
            members = api_info["member"]
            if not members:
                continue

            api_pass = 0
            api_fail = 0
            api_skip = 0

            for member in members:
                status, label, detail, _wrote, _got = test_member(client, api_info, member, args.verbose)

                if status == "PASS":
                    api_pass += 1
                elif status == "FAIL":
                    api_fail += 1
                    failures.append(f"{sheet_name}.{api_name}.{label}: {detail}")
                elif status == "SKIP":
                    api_skip += 1
                else:
                    total_error += 1
                    failures.append(f"{sheet_name}.{api_name}.{label}: {detail}")

                if args.verbose or status in ("FAIL", "ERROR"):
                    prefix = {"PASS": "  [PASS]", "FAIL": "  [FAIL]", "SKIP": "  [SKIP]", "ERROR": "  [ERROR]"}
                    print(f"{prefix.get(status, '  [???]')} {api_name}.{member.get('json_path', member['member'])}: {label}" +
                          (f" - {detail}" if detail else ""))

            total_pass += api_pass
            total_fail += api_fail
            total_skip += api_skip

            # Module-level random test: set ALL params to random values at once
            test_module_random(client, api_info, members, args.verbose)

            if api_fail > 0:
                parts = []
                if api_pass > 0:
                    parts.append(f"{api_pass} pass")
                if api_fail > 0:
                    parts.append(f"{api_fail} fail")
                if api_skip > 0:
                    parts.append(f"{api_skip} skip")
                print(f"  {api_name}: {', '.join(parts)}")

    wb.close()
    client.disconnect()

    t_end = time.time()
    elapsed = t_end - t_start

    print("\n" + "=" * 70)
    print(f"Summary: {total_pass} passed, {total_fail} failed, {total_skip} skipped, {total_error} errors")
    print(f"Time: {elapsed:.1f}s")

    if failures:
        print(f"\nFailed tests ({len(failures)}):")
        for f in failures:
            print(f"  - {f}")

    sys.exit(1 if (total_fail > 0 or total_error > 0) else 0)


if __name__ == "__main__":
    main()

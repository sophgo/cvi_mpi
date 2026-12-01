#!/usr/bin/env python3
"""
rpcjson_client.py - JSON-RPC 2.0 client for isp-daemon2

Simulates pqtool behavior: connects to isp-daemon2 over TCP and
reads/writes ISP module parameters via JSON-RPC 2.0 protocol.

Usage:
    # Raw JSON-RPC call
    python rpcjson_client.py raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}'

    # Read a module's parameters (auto-prefixed to CVI_ISP_Get{Module}Attr)
    python rpcjson_client.py get Sharpen

    # Write parameters
    python rpcjson_client.py set Sharpen '{"u32SharpStr": 50}'

    # Batch requests
    python rpcjson_client.py batch \
      '{"method":"CVI_ISP_GetSharpenAttr","params":{"s32ViPipe":0},"id":1}' \
      '{"method":"CVI_ISP_GetCNRAttr","params":{"s32ViPipe":0},"id":2}'
"""

import argparse
import json
import socket
import sys


DEFAULT_HOST = "localhost"
DEFAULT_PORT = 5566
DEFAULT_TIMEOUT = 10.0
BUFFER_SIZE = 65536
ARRAY_COMPACT_THRESHOLD = 15  # Arrays with 16+ items get compact formatting


def _format_value(obj, indent=0):
    """Format JSON value with compact array display for long arrays."""
    prefix = "  " * indent
    child_prefix = "  " * (indent + 1)

    if isinstance(obj, dict):
        if not obj:
            return "{}"
        items = []
        for key, val in obj.items():
            formatted_val = _format_value(val, indent + 1)
            items.append(f'{child_prefix}"{key}": {formatted_val}')
        return "{\n" + ",\n".join(items) + f"\n{prefix}}}"

    if isinstance(obj, list):
        if not obj:
            return "[]"
        # All arrays: 16 per line, <16 on single line, with \t prefix
        return _format_array_compact(obj, prefix)

    if isinstance(obj, str):
        return json.dumps(obj, ensure_ascii=False)
    if isinstance(obj, bool):
        return "true" if obj else "false"
    if obj is None:
        return "null"
    return str(obj)


def _format_array_compact(arr, _prefix):
    """Format a flat array of primitives with 16 items per line."""
    chunk_size = 16
    lines = []
    for i in range(0, len(arr), chunk_size):
        chunk = arr[i:i + chunk_size]
        vals = ", ".join(str(x) for x in chunk)
        lines.append(f"\t{vals}")
    return "[\n" + ",\n".join(lines) + "\n]"


def dump_json(obj, **_kwargs):
    """Format JSON with compact array display."""
    return _format_value(obj, indent=0)


class RpcJsonClient:
    """TCP JSON-RPC 2.0 client for isp-daemon2."""

    def __init__(self, host=DEFAULT_HOST, port=DEFAULT_PORT, timeout=DEFAULT_TIMEOUT):
        self.host = host
        self.port = port
        self.timeout = timeout
        self.sock = None
        self._next_id = 1

    def connect(self):
        """Establish TCP connection to isp-daemon2."""
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.settimeout(self.timeout)
        try:
            self.sock.connect((self.host, self.port))
        except ConnectionRefusedError:
            print(f"Error: Connection refused - is isp-daemon2 running on {self.host}:{self.port}?", file=sys.stderr)
            return False
        except socket.timeout:
            print(f"Error: Connection timed out to {self.host}:{self.port}", file=sys.stderr)
            return False
        except OSError as e:
            print(f"Error: {e}", file=sys.stderr)
            return False
        return True

    def disconnect(self):
        """Close the TCP connection."""
        if self.sock:
            self.sock.close()
            self.sock = None

    def call(self, method, params=None, id=None):
        """Send a single JSON-RPC request and return the parsed response.

        Args:
            method: JSON-RPC method name (e.g., "CVI_ISP_GetSharpenAttr")
            params: Optional dict of parameters
            id: Optional request ID (auto-incremented if None)

        Returns:
            dict with "status" and "params" keys on success

        Raises:
            RuntimeError on JSON-RPC error or communication failure
        """
        if self.sock is None:
            raise RuntimeError("Not connected. Call connect() first.")

        if id is None:
            id = self._next_id
            self._next_id += 1

        request = {
            "jsonrpc": "2.0",
            "method": method,
            "id": id,
        }
        if params is not None:
            request["params"] = params

        raw = json.dumps(request) + "\n"
        self.sock.sendall(raw.encode("utf-8"))

        response = self._recv_json()
        return self._parse_response(response)

    def batch_call(self, requests):
        """Send a batch of JSON-RPC requests and return list of responses.

        Args:
            requests: List of dicts, each with "method", optional "params", optional "id"

        Returns:
            List of response dicts
        """
        if self.sock is None:
            raise RuntimeError("Not connected. Call connect() first.")

        # Assign IDs to requests that don't have one
        for req in requests:
            if "id" not in req or req["id"] is None:
                req["id"] = self._next_id
                self._next_id += 1
            req["jsonrpc"] = "2.0"

        raw = json.dumps(requests) + "\n"
        self.sock.sendall(raw.encode("utf-8"))

        response = self._recv_json()
        if not isinstance(response, list):
            # Single response for batch (shouldn't happen, but handle it)
            return [self._parse_response(response)]

        results = []
        for resp in response:
            results.append(self._parse_response(resp))
        return results

    def get(self, module_method, vi_pipe=0):
        """Convenience: read a module's parameters.

        Auto-builds method name as CVI_ISP_Get{module_method}Attr.

        Args:
            module_method: Module name without prefix (e.g., "Sharpen", "BNR")
            vi_pipe: VI pipe ID (default 0)

        Returns:
            dict with module parameter data
        """
        method = f"CVI_ISP_Get{module_method}Attr"
        return self.call(method, {"s32ViPipe": vi_pipe})

    def set(self, module_method, params, vi_pipe=0):
        """Convenience: write a module's parameters.

        Auto-builds method name as CVI_ISP_Set{module_method}Attr.

        Args:
            module_method: Module name without prefix (e.g., "Sharpen", "BNR")
            params: Dict of parameters to set
            vi_pipe: VI pipe ID (default 0)

        Returns:
            dict with response data
        """
        method = f"CVI_ISP_Set{module_method}Attr"
        full_params = {"s32ViPipe": vi_pipe}
        full_params.update(params)
        return self.call(method, full_params)

    def _recv_json(self):
        """Receive and parse a JSON response from the socket.

        Handles partial reads and returns the parsed JSON object.
        """
        assert self.sock is not None, "_recv_json called before connect()"
        data = b""
        while True:
            try:
                chunk = self.sock.recv(BUFFER_SIZE)
                if not chunk:
                    raise RuntimeError("Connection closed by server")
                data += chunk
                # Try to parse; if incomplete, recv more
                try:
                    return json.loads(data.decode("utf-8"))
                except json.JSONDecodeError:
                    # Might need more data, continue reading
                    continue
            except socket.timeout:
                raise RuntimeError(f"Timeout waiting for response from {self.host}:{self.port}")

    def _parse_response(self, response):
        """Parse a JSON-RPC response and check for errors."""
        if not isinstance(response, dict):
            raise RuntimeError(f"Unexpected response type: {type(response).__name__}")

        # Check for JSON-RPC error
        if "error" in response:
            err = response["error"]
            code = err.get("code", "unknown")
            message = err.get("message", "unknown error")
            raise RuntimeError(f"JSON-RPC error [{code}]: {message}")

        # Check for result
        if "result" not in response:
            raise RuntimeError(f"Response missing 'result': {response}")

        result = response["result"]
        status = result.get("status", -1)
        params = result.get("params", {})

        if status != 0:
            raise RuntimeError(f"ISP daemon returned error status: {status}")

        # For Set operations, params may be empty — return params if non-empty,
        # otherwise return a status indicator so callers know it succeeded
        if params:
            # Daemon sometimes returns params as a JSON string (for complex
            # nested structs) — parse it into a dict
            if isinstance(params, str):
                try:
                    params = json.loads(params)
                except json.JSONDecodeError:
                    pass
            return params
        return {"status": status}

    def __enter__(self):
        if not self.connect():
            raise RuntimeError(f"Failed to connect to {self.host}:{self.port}")
        return self

    def __exit__(self, *_args):
        self.disconnect()


def cmd_get(args, client):
    """Handle 'get' subcommand: read a module's parameters."""
    params = {}
    if args.params_json:
        try:
            params = json.loads(args.params_json)
        except json.JSONDecodeError as e:
            print(f"Error: Invalid JSON for extra params: {e}", file=sys.stderr)
            sys.exit(1)

    # Ensure s32ViPipe is set
    if "s32ViPipe" not in params:
        params["s32ViPipe"] = args.vi_pipe

    method = f"CVI_ISP_Get{args.module}Attr"
    print(f"Calling: {method}")
    try:
        result = client.call(method, params)
        print(dump_json(result))
    except RuntimeError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)


def cmd_set(args, client):
    """Handle 'set' subcommand: write a module's parameters."""
    params = {}
    if args.params_json:
        try:
            params = json.loads(args.params_json)
        except json.JSONDecodeError as e:
            print(f"Error: Invalid JSON for params: {e}", file=sys.stderr)
            sys.exit(1)

    # Ensure s32ViPipe is set
    if "s32ViPipe" not in params:
        params["s32ViPipe"] = args.vi_pipe

    method = f"CVI_ISP_Set{args.module}Attr"
    print(f"Calling: {method}")
    try:
        result = client.call(method, params)
        if result.get("status") == 0:
            print("Set OK")
        else:
            print(dump_json(result))
    except RuntimeError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)


def cmd_raw(args, client):
    """Handle 'raw' subcommand: send a raw JSON-RPC request."""
    try:
        request = json.loads(args.json)
    except json.JSONDecodeError as e:
        print(f"Error: Invalid JSON: {e}", file=sys.stderr)
        sys.exit(1)

    # Auto-assign id if not present
    if "id" not in request:
        request["id"] = client._next_id
        client._next_id += 1

    method = request.get("method", "unknown")
    print(f"Sending: {json.dumps(request, ensure_ascii=False)}")
    try:
        result = client.call(method, request.get("params"), request["id"])
        print(dump_json(result))
    except RuntimeError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)


def cmd_batch(args, client):
    """Handle 'batch' subcommand: send multiple JSON-RPC requests."""
    requests = []
    for i, json_str in enumerate(args.requests):
        try:
            req = json.loads(json_str)
            # Ensure jsonrpc version
            req["jsonrpc"] = "2.0"
            # Auto-assign id if not present
            if "id" not in req or req["id"] is None:
                req["id"] = client._next_id
                client._next_id += 1
            requests.append(req)
        except json.JSONDecodeError as e:
            print(f"Error: Invalid JSON in request {i + 1}: {e}", file=sys.stderr)
            sys.exit(1)

    print(f"Sending {len(requests)} request(s)...")
    try:
        results = client.batch_call(requests)
        print(dump_json(results))
    except RuntimeError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)


def main():
    parser = argparse.ArgumentParser(
        description="JSON-RPC 2.0 client for isp-daemon2 (simulates pqtool behavior)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s get Sharpen
  %(prog)s set Sharpen '{"u32SharpStr": 50}'
  %(prog)s raw '{"jsonrpc":"2.0","method":"CVI_GetVersion","id":1}'
  %(prog)s batch '{"method":"CVI_ISP_GetSharpenAttr","id":1}' '{"method":"CVI_ISP_GetCNRAttr","id":2}'
        """,
    )
    parser.add_argument("--host", default=DEFAULT_HOST, help=f"isp-daemon2 host (default: {DEFAULT_HOST})")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help=f"isp-daemon2 port (default: {DEFAULT_PORT})")
    parser.add_argument("--timeout", type=float, default=DEFAULT_TIMEOUT, help=f"Connection timeout in seconds (default: {DEFAULT_TIMEOUT})")
    parser.add_argument("--vi-pipe", type=int, default=0, help="VI pipe ID (default: 0)")

    subparsers = parser.add_subparsers(dest="command", help="Available commands")

    # get subcommand
    p_get = subparsers.add_parser("get", help="Read a module's parameters")
    p_get.add_argument("module", help="Module name (e.g., Sharpen, BNR, Demosaic)")
    p_get.add_argument("params_json", nargs="?", default=None, help='Extra JSON params (e.g., \'{"s32ViPipe": 0}\')')
    p_get.set_defaults(func=cmd_get)

    # set subcommand
    p_set = subparsers.add_parser("set", help="Write a module's parameters")
    p_set.add_argument("module", help="Module name (e.g., Sharpen, BNR, Demosaic)")
    p_set.add_argument("params_json", help='JSON parameters to set (e.g., \'{"u32SharpStr": 50}\')')
    p_set.set_defaults(func=cmd_set)

    # raw subcommand
    p_raw = subparsers.add_parser("raw", help="Send a raw JSON-RPC request")
    p_raw.add_argument("json", help='Full JSON-RPC request string')
    p_raw.set_defaults(func=cmd_raw)

    # batch subcommand
    p_batch = subparsers.add_parser("batch", help="Send multiple JSON-RPC requests")
    p_batch.add_argument("requests", nargs="+", help='JSON-RPC request strings (space-separated)')
    p_batch.set_defaults(func=cmd_batch)

    args = parser.parse_args()

    if args.command is None:
        parser.print_help()
        sys.exit(1)

    client = RpcJsonClient(host=args.host, port=args.port, timeout=args.timeout)

    try:
        if not client.connect():
            sys.exit(1)
        args.func(args, client)
    except RuntimeError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)
    finally:
        client.disconnect()


if __name__ == "__main__":
    main()

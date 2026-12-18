#!/usr/bin/env python3
"""Validate the Foundation app against its compatibility matrix."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"Foundation compatibility: {message}")


def function_region(source: str, name: str) -> str:
    match = re.search(rf"\b(?:void|int)\s+{re.escape(name)}\s*\([^)]*\)\s*\{{", source)
    if not match:
        fail(f"missing lifecycle function {name}")
    next_function = re.search(
        r"\n(?:void|int)\s+\w+\s*\([^)]*\)\s*\{", source[match.end():])
    end = match.end() + next_function.start() if next_function else len(source)
    return source[match.start():end]


def check_defines(header: str, required: dict[str, object]) -> None:
    for name, expected in required.items():
        match = re.search(
            rf"(?m)^\s*#define\s+{re.escape(name)}(?:\s+(.*?))?\s*$",
            header)
        if not match:
            fail(f"missing required define {name}")
        if expected is True:
            continue
        actual = " ".join((match.group(1) or "").split())
        wanted = " ".join(str(expected).split())
        if actual != wanted:
            fail(f"{name} is {actual!r}, expected {wanted!r}")


def check_lifecycle(source: str, required: dict[str, object]) -> None:
    for name, expected in required.items():
        region = function_region(source, name)
        if expected is True:
            continue
        tokens = expected if isinstance(expected, list) else [expected]
        for token in tokens:
            if token not in region:
                fail(f"{name} is missing required operation {token}")


def check_matrix(matrix: dict) -> None:
    if matrix.get("schema") != 1:
        fail("unsupported matrix schema")
    revision = matrix.get("foundation", {}).get("fm1_base_revision", "")
    if not re.fullmatch(r"[0-9a-f]{40}", revision):
        fail(f"invalid pinned fm1-base revision {revision!r}")
    devices = matrix.get("hardware", {}).get("flash_devices", [])
    ids = [device.get("jedec_id") for device in devices]
    if ids != ["0x856014", "0xB36014"]:
        fail(f"known flash IDs changed unexpectedly: {ids!r}")
    if matrix.get("hardware", {}).get("display") != {
        "width": 240, "height": 240
    }:
        fail("Foundation display contract must remain 240x240")
    validation = matrix.get("validation", {}).get("hardware", {})
    if validation.get("validated_flash_ids") != ["0x856014"]:
        fail("hardware validation record must identify 0x856014")
    if validation.get("pending_flash_ids") != ["0xB36014"]:
        fail("hardware validation record must retain 0xB36014 as pending")


def check(matrix_path: Path, header_path: Path, source_path: Path,
          workflow_path: Path) -> None:
    matrix = json.loads(matrix_path.read_text())
    check_matrix(matrix)
    header = header_path.read_text()
    source = source_path.read_text()
    workflow = workflow_path.read_text()
    contract = matrix["application_contract"]
    check_defines(header, contract["required_defines"])
    check_lifecycle(source, contract["required_lifecycle"])
    if '#include "framework/touch.h"' not in source:
        fail("Foundation source must use framework/touch.h")
    for token in contract.get("required_source_tokens", []):
        if token not in source:
            fail(f"Foundation source is missing required operation {token}")
    framework_dir = header_path.parent.parent / "framework"
    for name in contract["required_framework_headers"]:
        if not (framework_dir / name).exists():
            fail(f"required framework header is missing: {name}")
    revision = matrix["foundation"]["fm1_base_revision"]
    if revision not in workflow:
        fail("workflow does not contain the matrix's pinned fm1-base revision")
    if "--no-ble" not in workflow:
        fail("Foundation workflow must remain explicitly Bluetooth-free")
    print("Foundation compatibility: OK")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--matrix", type=Path, required=True)
    parser.add_argument("--header", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--workflow", type=Path, required=True)
    args = parser.parse_args()
    check(args.matrix, args.header, args.source, args.workflow)


if __name__ == "__main__":
    main()

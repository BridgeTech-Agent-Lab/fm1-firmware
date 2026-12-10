#!/usr/bin/env python3
"""Build a V16-shaped FM-1 package from a stock package and an app package.

The stock package supplies the V16 loader, flash header, directories, and
non-application regions. The source package supplies only its decoded app.bin
payload. No device access is performed.
"""

from __future__ import annotations

import argparse
import binascii
import struct
from pathlib import Path

BLOCKS = 20
BLOCK = 48
KEEP = 47
UFW_HEADER = 0x40
UFW_ENTRY = 0x50
FLASH_ENTRY = 0
FLASH_OFFSET = 0x4000
SFC_KEY = 0x980F


def crc16(data: bytes) -> int:
    return binascii.crc_hqx(data, 0)


def crypt(data: bytes | bytearray, key: int = 0xFFFF) -> bytearray:
    out = bytearray(data)
    for i in range(len(out)):
        out[i] ^= key & 0xFF
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xFFFF
    return out


def sfc(data: bytes | bytearray, key: int = SFC_KEY) -> bytearray:
    out = bytearray(data)
    for offset in range(0, len(out), 32):
        block = out[offset : offset + 32]
        out[offset : offset + len(block)] = crypt(block, key ^ (offset >> 2))
    return out


def logical_image(raw: bytes) -> bytearray:
    if len(raw) < BLOCKS * BLOCK:
        raise ValueError("package is shorter than the FM-1 identity header")
    return bytearray(
        b"".join(raw[i * BLOCK : i * BLOCK + KEEP] for i in range(BLOCKS))
        + raw[BLOCKS * BLOCK :]
    )


def product(raw: bytes) -> str:
    return "".join(
        chr((raw[i * BLOCK + KEEP] - i - 1) & 0xFF)
        for i in range(BLOCKS)
        if raw[i * BLOCK + KEEP] != 0x7D
    )


def package(logical: bytes | bytearray, identity: str) -> bytes:
    if len(identity) > BLOCKS:
        raise ValueError("FM-1 identity is longer than the package header")
    raw = bytearray()
    for i in range(BLOCKS):
        raw += logical[i * KEEP : (i + 1) * KEEP]
        marker = (ord(identity[i]) + i + 1) & 0xFF if i < len(identity) else 0x7D
        if i < len(identity) and marker == 0x7D:
            raise ValueError("identity contains an invalid package marker")
        raw.append(marker)
    raw += logical[BLOCKS * KEEP :]
    return bytes(raw)


def ufw_entries(logical: bytearray) -> tuple[bytearray, list[bytearray]]:
    header = crypt(logical[:UFW_HEADER])
    if struct.unpack_from("<H", header)[0] != crc16(header[2:]):
        raise ValueError("UFW header checksum is invalid")
    count = struct.unpack_from("<H", header, 8)[0]
    entries = []
    for i in range(count):
        start = UFW_HEADER + i * UFW_ENTRY
        entries.append(crypt(logical[start : start + UFW_ENTRY]))
    return header, entries


def ufw_entry(entry: bytes | bytearray) -> tuple[int, int, int, int, int, int, int, str]:
    typ, index, data_crc, reserved, offset, size, padded = struct.unpack_from(
        "<HHHHIII", entry
    )
    name = bytes(entry[0x40:0x50]).rstrip(b"\0").decode("latin1")
    return typ, index, data_crc, reserved, offset, size, padded, name


def write_ufw_entry(logical: bytearray, index: int, entry: bytearray) -> None:
    start = UFW_HEADER + index * UFW_ENTRY
    logical[start : start + UFW_ENTRY] = crypt(entry)


def flash_directory_entry(entry: bytes | bytearray) -> tuple[int, int, int, int, int, int, int, bytes]:
    outer_crc = struct.unpack_from("<H", entry)[0]
    fields = struct.unpack("<HIIBBH16s", entry[2:32])
    return (outer_crc, *fields)


def flash_directory_write(entry: bytearray, data_crc: int) -> None:
    body = bytearray(entry[2:32])
    struct.pack_into("<H", body, 0, data_crc)
    struct.pack_into("<H", entry, 0, crc16(body))
    entry[2:32] = body


def fit_source_app(source_app: bytes, target_size: int) -> bytes:
    """Fit a padded source app into the target entry without dropping data."""
    if len(source_app) <= target_size:
        return source_app
    trimmed = source_app.rstrip(b"\xff")
    if len(trimmed) > target_size:
        raise ValueError(
            f"source app ({len(source_app)} bytes) has non-padding data beyond "
            f"V16 app.bin ({target_size} bytes)"
        )
    return trimmed


def extract_app(raw: bytes) -> bytes:
    logical = logical_image(raw)
    _, entries = ufw_entries(logical)
    flash = next((ufw_entry(e) for e in entries if ufw_entry(e)[-1] == "flash.bin"), None)
    if flash is None:
        raise ValueError("package has no flash.bin entry")
    flash_offset, flash_size = flash[4], flash[5]
    encrypted = logical[flash_offset : flash_offset + flash_size]
    area = sfc(encrypted[FLASH_OFFSET:])
    for offset in range(32, min(0x400, len(area)), 32):
        entry = area[offset : offset + 32]
        parsed = flash_directory_entry(entry)
        if parsed[-1].rstrip(b"\xff\0") == b"app.bin":
            return bytes(area[parsed[2] : parsed[2] + parsed[3]])
    raise ValueError("flash.bin has no app.bin entry")


def replace_app(stock_raw: bytes, source_raw: bytes, identity: str | None = None) -> bytes:
    stock_logical = logical_image(stock_raw)
    source_app = extract_app(source_raw)
    header, entries = ufw_entries(stock_logical)
    flash_index, flash_entry = next(
        (i, e) for i, e in enumerate(entries) if ufw_entry(e)[-1] == "flash.bin"
    )
    _, _, _, _, flash_offset, flash_size, _, _ = ufw_entry(flash_entry)
    encrypted_flash = bytearray(stock_logical[flash_offset : flash_offset + flash_size])
    area = sfc(encrypted_flash[FLASH_OFFSET:])
    app_entry_offset = None
    app_entry = None
    for offset in range(32, min(0x400, len(area)), 32):
        candidate = bytearray(area[offset : offset + 32])
        parsed = flash_directory_entry(candidate)
        if parsed[-1].rstrip(b"\xff\0") == b"app.bin":
            app_entry_offset, app_entry = offset, candidate
            break
    if app_entry is None or app_entry_offset is None:
        raise ValueError("stock flash.bin has no app.bin entry")
    parsed = flash_directory_entry(app_entry)
    app_offset, app_size = parsed[2], parsed[3]
    source_app = fit_source_app(source_app, app_size)
    replacement = source_app + b"\xff" * (app_size - len(source_app))
    area[app_offset : app_offset + app_size] = replacement
    flash_directory_write(app_entry, crc16(replacement))
    area[app_entry_offset : app_entry_offset + 32] = app_entry

    app_head = bytearray(area[:32])
    app_head_parsed = flash_directory_entry(app_head)
    app_head_size = app_head_parsed[3]
    if app_head_size > len(area):
        raise ValueError("stock app-area directory exceeds flash.bin")
    app_head_body = bytearray(app_head[2:32])
    struct.pack_into("<H", app_head_body, 0, crc16(area[32:app_head_size]))
    struct.pack_into("<H", app_head, 0, crc16(app_head_body))
    app_head[2:32] = app_head_body
    area[:32] = app_head
    encrypted_flash[FLASH_OFFSET:] = sfc(area)
    stock_logical[flash_offset : flash_offset + flash_size] = encrypted_flash

    flash_entry = bytearray(flash_entry)
    flash_fields = ufw_entry(flash_entry)
    body_crc = crc16(stock_logical[flash_offset : flash_offset + flash_size])
    struct.pack_into("<H", flash_entry, 4, body_crc)
    write_ufw_entry(stock_logical, flash_index, flash_entry)
    header, entries = ufw_entries(stock_logical)
    encoded_entries = b"".join(crypt(entry) for entry in entries)
    struct.pack_into("<H", header, 2, crc16(encoded_entries))
    struct.pack_into("<H", header, 0, crc16(header[2:]))
    stock_logical[:UFW_HEADER] = crypt(header)
    # The source package is produced by fm1-base and may carry its development
    # identity. The output identity must be an explicit packaging decision;
    # never inherit it accidentally from the development template.
    return package(stock_logical, identity if identity is not None else product(stock_raw))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=Path, help="official V16 .fwsc template")
    parser.add_argument("source", type=Path, help="package containing the source app.bin")
    parser.add_argument("output", type=Path, help="new package path")
    parser.add_argument(
        "--identity",
        default=None,
        help="explicit output package identity (defaults to the stock identity)",
    )
    args = parser.parse_args()
    result = replace_app(args.stock.read_bytes(), args.source.read_bytes(), args.identity)
    args.output.write_bytes(result)
    print(f"wrote {args.output} ({len(result)} bytes), identity {product(result)}")


if __name__ == "__main__":
    main()

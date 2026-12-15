#!/usr/bin/env python3
"""Offline tests for the V16 package adapter."""

from __future__ import annotations

import hashlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from v16_package import extract_app, fit_source_app, logical_image, product, replace_app, ufw_entries, ufw_entry


ROOT = Path(__file__).resolve().parents[2]
STOCK = ROOT / "other_official_firmwares" / "FM-1.fwsc"
BOARO = ROOT / "attempt3-smallest-boaro-oscillator-evidence-11" / "template-usb.fwsc"


def entries(raw: bytes):
    _, decoded = ufw_entries(logical_image(raw))
    return [ufw_entry(e) for e in decoded]


def main() -> None:
    stock = STOCK.read_bytes()
    boaro = BOARO.read_bytes()
    assert product(stock) == "FM-1_016"
    assert len(stock) == 718196
    assert hashlib.sha256(stock).hexdigest() == "d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5"

    stock_app = extract_app(stock)
    boaro_app = extract_app(boaro)
    assert len(stock_app) == 597928
    assert len(boaro_app) == 581564
    assert fit_source_app(b"payload" + b"\xff" * 100, 20) == b"payload"
    try:
        fit_source_app(b"x" * 21 + b"\xff" * 100, 20)
    except ValueError:
        pass
    else:
        raise AssertionError("non-padding bytes beyond the V16 entry were accepted")

    round_trip = replace_app(stock, stock)
    assert round_trip == stock, "stock round-trip changed bytes"

    candidate = replace_app(stock, boaro)
    assert product(candidate) == product(stock)
    explicit = replace_app(stock, boaro, "FM-1_016")
    assert product(explicit) == "FM-1_016"
    assert explicit == candidate
    assert len(candidate) == len(stock)
    assert extract_app(candidate) == boaro_app + b"\xff" * (len(stock_app) - len(boaro_app))
    assert entries(candidate)[0][-1] == "flash.bin"
    assert entries(candidate)[3][-1] == "ota.bin"
    stock_logical = logical_image(stock)
    candidate_logical = logical_image(candidate)
    stock_entries = entries(stock)
    candidate_entries = entries(candidate)
    stock_flash_offset = stock_entries[0][4]
    candidate_flash_offset = candidate_entries[0][4]
    assert stock_flash_offset == candidate_flash_offset
    assert candidate_logical[candidate_flash_offset : candidate_flash_offset + 0x400] == stock_logical[
        stock_flash_offset : stock_flash_offset + 0x400
    ], "V16 flash header changed"
    print("V16 package adapter tests passed")


if __name__ == "__main__":
    main()

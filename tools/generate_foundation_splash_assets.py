#!/usr/bin/env python3
"""Backward-compatible Foundation-specific wrapper for the raster manifest."""

import sys

from generate_raster_assets import main


if __name__ == "__main__":
    main(["--manifest", "docs/ui/raster-assets.json", *sys.argv[1:]])

#!/usr/bin/env python3
"""Create a copyable FM-1 native product starter repository."""

from __future__ import annotations

import argparse
import re
import shutil
from pathlib import Path


PINNED_BASE = "4860f8cd8ae671a8f69cccf279fbc1c2dc475680"
TOKEN_RE = re.compile(r"^[a-z][a-z0-9-]*$")


def replace_tokens(text: str, values: dict[str, str]) -> str:
    for key, value in values.items():
        text = text.replace(f"__{key}__", value)
    return text


def copy_if_missing(source: Path, destination: Path, force: bool) -> None:
    if destination.exists() and not force:
        raise SystemExit(f"refusing to overwrite {destination}; use --force")
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, destination)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--slug", required=True, help="lowercase package slug")
    parser.add_argument("--display-name", required=True)
    parser.add_argument("--id-prefix", required=True)
    parser.add_argument("--repository", required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--license", default="MPL-2.0", dest="license_name")
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()

    if not TOKEN_RE.fullmatch(args.slug):
        raise SystemExit("--slug must match lowercase [a-z][a-z0-9-]*")
    if not re.fullmatch(r"FM-1_[0-9A-Fa-f]{4,}", args.id_prefix):
        raise SystemExit("--id-prefix must look like FM-1_7268")
    if args.license_name != "MPL-2.0":
        raise SystemExit("starter currently supports MPL-2.0 only")

    root = Path(__file__).resolve().parents[1]
    template = root / "templates" / "native-product"
    output = args.output.resolve()
    values = {
        "PRODUCT_SLUG": args.slug,
        "PRODUCT_DIR": args.slug,
        "PRODUCT_DISPLAY_NAME": args.display_name,
        "PRODUCT_ID_PREFIX": args.id_prefix,
        "PRODUCT_REPOSITORY": args.repository,
        "PRODUCT_LICENSE": args.license_name,
        "FM1_BASE_REF": PINNED_BASE,
    }

    product_dir = output / args.slug
    copy_if_missing(template / "app.c", product_dir / "app.c", args.force)
    copy_if_missing(template / "version.h", product_dir / "version.h", args.force)
    app_header = (template / "app.h").read_text()
    app_header = app_header.replace(
        '#define APP_NAME "PRODUCT"',
        f'#define APP_NAME "{args.slug.upper()}"')
    app_header_path = product_dir / "app.h"
    if app_header_path.exists() and not args.force:
        raise SystemExit(f"refusing to overwrite {app_header_path}; use --force")
    app_header_path.parent.mkdir(parents=True, exist_ok=True)
    app_header_path.write_text(app_header)
    copy_if_missing(template / "tests" / "basic.txt",
                    product_dir / "tests" / "basic.txt", args.force)

    workflow = replace_tokens(
        (template / "native-probe.yml").read_text(), values)
    workflow_path = output / ".github" / "workflows" / f"{args.slug}-native-probe.yml"
    if workflow_path.exists() and not args.force:
        raise SystemExit(f"refusing to overwrite {workflow_path}; use --force")
    workflow_path.parent.mkdir(parents=True, exist_ok=True)
    workflow_path.write_text(workflow)

    web_workflow = replace_tokens(
        (template / "web-candidate.yml").read_text(), values)
    web_workflow_path = output / ".github" / "workflows" / \
        f"{args.slug}-web-candidate.yml"
    if web_workflow_path.exists() and not args.force:
        raise SystemExit(f"refusing to overwrite {web_workflow_path}; use --force")
    web_workflow_path.write_text(web_workflow)

    install_page = replace_tokens(
        (template / "install.html").read_text(), values)
    copy_if_missing(template / "install.html", output / "install.html", args.force)
    (output / "install.html").write_text(install_page)

    web_destination = output / "web"
    installer = replace_tokens(
        (template / "web" / "product-installer.js").read_text(), values)
    copy_if_missing(template / "web" / "product-installer.js",
                    web_destination / f"{args.slug}-installer.js", args.force)
    (web_destination / f"{args.slug}-installer.js").write_text(installer)
    for source in (template / "web" / "vendor" / "fm1-base").iterdir():
        copy_if_missing(source, web_destination / "vendor" / "fm1-base" /
                        source.name, args.force)

    readme = replace_tokens((template / "README.md").read_text(), values)
    copy_if_missing(template / "README.md", output / "README.md", args.force)
    (output / "README.md").write_text(
        readme.replace("# FM-1 native product starter",
                       f"# {args.display_name} native product")
    )

    copy_if_missing(template / "LICENSE", output / "LICENSE", args.force)
    notices = replace_tokens(
        (template / "THIRD_PARTY_NOTICES.md").read_text(), values)
    copy_if_missing(template / "THIRD_PARTY_NOTICES.md",
                    output / "THIRD_PARTY_NOTICES.md", args.force)
    (output / "THIRD_PARTY_NOTICES.md").write_text(notices)

    budget = replace_tokens(
        (template / "resource-budget.json").read_text(), values)
    copy_if_missing(template / "resource-budget.json",
                    output / "resource-budget.json", args.force)
    (output / "resource-budget.json").write_text(budget)

    framework_destination = output / "framework"
    framework_destination.mkdir(parents=True, exist_ok=True)
    for source in (root / "framework").iterdir():
        if source.suffix in {".h", ".c"}:
            copy_if_missing(source, framework_destination / source.name, args.force)

    tools_destination = output / "tools"
    copy_if_missing(root / "tools" / "check_touch_contract.py",
                    tools_destination / "check_touch_contract.py", args.force)
    copy_if_missing(root / "tools" / "generate_assets.py",
                    tools_destination / "generate_assets.py", args.force)
    copy_if_missing(root / "tools" / "generate_raster_assets.py",
                    tools_destination / "generate_raster_assets.py", args.force)
    copy_if_missing(root / "tools" / "check_target_arithmetic.py",
                    tools_destination / "check_target_arithmetic.py", args.force)
    copy_if_missing(root / "tools" / "check_target_budget.py",
                    tools_destination / "check_target_budget.py", args.force)
    copy_if_missing(root / "tools" / "check_target_budget_test.py",
                    tools_destination / "check_target_budget_test.py", args.force)
    copy_if_missing(root / "tools" / "release_preflight.py",
                    tools_destination / "release_preflight.py", args.force)
    copy_if_missing(root / "tools" / "deploy-web-assets.sh",
                    tools_destination / "deploy-web-assets.sh", args.force)
    print(f"created {output}")
    print(f"product directory: {product_dir}")
    print(f"workflow: {workflow_path}")
    print(f"web workflow: {web_workflow_path}")
    print(f"fm1-base revision: {PINNED_BASE}")


if __name__ == "__main__":
    main()

"""Generate the GitHub Actions build matrix from the ports' CI configuration."""

import json
from pathlib import Path
import subprocess


def port_variants(ports):
    for config in sorted(ports.glob("*/ci.json")):
        port = config.parent.name
        variants = json.loads(config.read_text(encoding="utf-8"))
        if not variants:
            raise ValueError(f"{port}: ci.json has no build variants")
        for variant in variants:
            yield {
                "platform": port,
                **variant,
                "shared": variant.get("shared", False),
                "libretro": variant.get("libretro", True),
            }


def build_configs(root, row):
    command = ["bash", "scripts/build.sh", "--build-config", row["platform"]]
    variant = row.get("extra") or row.get("arch")
    if variant:
        command.append(variant)
    for linkage in ("static", "shared", "libretro"):
        if linkage == "static" or row[linkage]:
            config = subprocess.check_output([*command, linkage], cwd=root, text=True)
            preset, _, install_dir = config.splitlines()
            yield linkage, preset, install_dir


def build_rows(ports):
    rows = []
    for row in port_variants(ports):
        destinations = dict.fromkeys(("dist_static", "dist_shared", "dist_libretro"), "")
        for linkage, _, install_dir in build_configs(ports.parent, row):
            destinations[f"dist_{linkage}"] = install_dir
        rows.append({**row, **destinations})
    return rows


if __name__ == "__main__":
    ports = Path(__file__).resolve().parents[2]
    print(json.dumps({"include": build_rows(ports)}, separators=(",", ":")))

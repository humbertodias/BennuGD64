"""Generate the GitHub Actions build matrix from the ports' CI configuration."""

import json
from pathlib import Path


def build_rows(ports):
    rows = []
    for config in sorted(ports.glob("*/ci.json")):
        port = config.parent.name
        variants = json.loads(config.read_text(encoding="utf-8"))
        if not variants:
            raise ValueError(f"{port}: ci.json has no build variants")
        for variant in variants:
            shared = variant.get("shared", False)
            libretro = variant.get("libretro", True)
            dist = variant.pop("dist", variant["artifact"])
            rows.append({
                "platform": port,
                **variant,
                "shared": shared,
                "libretro": libretro,
                "dist_static": f"dist/{dist}-static",
                "dist_shared": f"dist/{dist}-shared" if shared else "",
                "dist_libretro": f"dist/{dist}-libretro" if libretro else "",
            })
    return rows


if __name__ == "__main__":
    ports = Path(__file__).resolve().parents[2]
    print(json.dumps({"include": build_rows(ports)}, separators=(",", ":")))

"""Generate the GitHub Actions build matrix from the ports' CI configuration."""

import json
from pathlib import Path


def main():
    ports = Path(__file__).resolve().parents[2]
    rows = []
    for config in sorted(ports.glob("*/ci.json")):
        port = config.parent.name
        for variant in json.loads(config.read_text(encoding="utf-8")):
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
    print(json.dumps({"include": rows}, separators=(",", ":")))


if __name__ == "__main__":
    main()

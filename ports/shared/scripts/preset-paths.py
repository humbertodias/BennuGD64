"""Print the checkout-relative build and install paths for a configure preset."""

import argparse
import json
from pathlib import Path, PurePosixPath


def preset_paths(name):
    root = Path(__file__).resolve().parents[3]
    data = json.loads((root / "CMakePresets.json").read_text(encoding="utf-8"))
    preset = next((preset for preset in data["configurePresets"] if preset["name"] == name), None)
    if preset is None:
        raise ValueError(f"Unknown configure preset: {name}")

    # Package presets declare both paths directly, including when they inherit.
    source_dir = "${sourceDir}/"
    paths = []
    for field in ("binaryDir", "installDir"):
        value = preset.get(field, "")
        if value.startswith(source_dir):
            value = value[len(source_dir):]
        path = PurePosixPath(value)
        if (
            not path.parts or path.is_absolute() or ".." in path.parts
            or "$" in value or "\n" in value or "\r" in value
        ):
            raise ValueError(f"{name}: set {field} to a directory under the checkout")
        paths.append(path.as_posix())
    return paths


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("preset")
    args = parser.parse_args()
    try:
        print(*preset_paths(args.preset), sep="\n")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")

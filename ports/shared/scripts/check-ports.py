"""Check the port configuration without running Docker or downloading SDKs."""

import json
from pathlib import Path
import re
import subprocess
import sys

from ci_matrix import build_configs, port_variants


def check_presets(root):
    presets = json.loads((root / "CMakePresets.json").read_text(encoding="utf-8"))
    configure = {preset["name"]: preset for preset in presets["configurePresets"]}
    build = {preset["name"]: preset for preset in presets["buildPresets"]}
    prefix = "${sourceDir}/"
    for name, preset in configure.items():
        toolchain = preset.get("toolchainFile", "")
        if toolchain.startswith(prefix) and not (root / toolchain.removeprefix(prefix)).is_file():
            raise ValueError(f"{name}: toolchain does not exist: {toolchain}")
    for preset in (*build.values(), *presets["testPresets"]):
        if preset["configurePreset"] not in configure:
            raise ValueError(f"{preset['name']}: missing configure preset {preset['configurePreset']}")
    return build


def check_devcontainers(root):
    for file in (root / ".devcontainer").rglob("devcontainer.json"):
        build = json.loads(file.read_text(encoding="utf-8")).get("build")
        if build is None:
            continue
        if not (file.parent / build["dockerfile"]).is_file():
            raise ValueError(f"{file.relative_to(root)}: missing Dockerfile")
        if not (file.parent / build.get("context", ".")).is_dir():
            raise ValueError(f"{file.relative_to(root)}: missing build context")


def check_matrix(root, ports, build):
    rows = list(port_variants(ports))
    artifacts = set()
    destinations = set()
    for row in rows:
        artifact = row["artifact"]
        port = row["platform"]
        if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", artifact) or artifact in artifacts:
            raise ValueError(f"{port}: invalid or duplicate artifact name {artifact}")
        artifacts.add(artifact)

        for linkage, preset, destination in build_configs(root, row):
            if destination in destinations:
                raise ValueError(f"{artifact}: duplicate output path {destination}")
            destinations.add(destination)
            if preset not in build or build[preset]["configurePreset"] != preset:
                raise ValueError(f"{artifact}: missing {linkage} preset {preset}")
    return len(rows)


def main():
    root = Path(__file__).resolve().parents[3]
    ports = root / "ports"
    docker_ports = {path.parent for path in ports.glob("*/Dockerfile")}
    ci_ports = {path.parent for path in ports.glob("*/ci.json")}
    if docker_ports != ci_ports:
        names = ", ".join(sorted(path.name for path in docker_ports ^ ci_ports))
        raise ValueError(f"Dockerfile and CI configuration must match for ports: {names}")
    for port in sorted(docker_ports):
        subprocess.run(["bash", "scripts/build.sh", port.name, "image-config"],
                       cwd=root, stdout=subprocess.DEVNULL, check=True)

    scripts = sorted((*ports.rglob("*.sh"), *(root / "scripts").glob("*.sh")))
    for script in scripts:
        subprocess.run(["bash", "-n", script.relative_to(root)], cwd=root, check=True)
    check_devcontainers(root)
    build = check_presets(root)
    count = check_matrix(root, ports, build)
    print(f"Checked {len(docker_ports)} Docker ports, {count} CI variants, and {len(scripts)} shell scripts.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(f"check-ports: {error}")

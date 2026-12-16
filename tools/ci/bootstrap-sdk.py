#!/usr/bin/env python3
"""Materialize the pinned public SDK in disposable storage, without sudo."""
from functools import partial
from pathlib import Path
import hashlib, json, shutil, subprocess, sys
from urllib.request import Request, urlopen

OZ = "https://github.com/ouncebrew/"
GLSL = "https://deb.debian.org/debian/pool/main/g/glslang/"
LAYERS = (
    ("layer3.tgz", "da5be4661c9ac4e389f9e5f939e58bff7d32bc60569fa7c14e849d5246881691"),
)
PACKAGES = (
    ("libounce", "20261127", "libounce-20261127-1-any.pkg.tar.zst", "5801b39badad7aa0444af3249dc43f84679c4ac61e9da9dcc9abffaad5b35d81"),
    ("ouncevk", "20261123.1", "ouncevk-20261123.1-1-any.pkg.tar.zst", "c2ee3f72e5d30e745eff5b82efdaeac1ffdcfd590a1cf63bac9ecc6f9507654a"),
    ("kaihen", "20261201.1", "libkaihen-20261201.1-1-any.pkg.tar.zst", "6daf0e3d1930119f7e5d72a5de664e0fdee90d5267bc9feebcc47f8e41147552"),
)
GLSL_PKG = ("glslang-tools_15.1.0+1.4.309.0-1_amd64.deb", "c3025c4af63244296bc9d466746763c809d3f3f126408fc2c7b07070886a7759")

def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def verified(directory, name, sha, url, headers=None):
    target = directory / name
    if not target.is_file():
        temp = directory / (name + ".partial")
        try:
            with urlopen(Request(url, headers=headers or {}), timeout=120) as fd, temp.open("xb") as out:
                shutil.copyfileobj(fd, out, length=1 << 20)
            if digest(temp) != sha:
                raise RuntimeError(f"Hash mismatch for {name}")
            temp.replace(target)
        finally:
            temp.unlink(missing_ok=True)
    if digest(target) != sha:
        raise RuntimeError(f"Corrupt cache file: {target}")
    return target

def main():
    directory = Path(sys.argv[1]).resolve()
    directory.mkdir(parents=True, exist_ok=True)
    root = directory / "root"
    root.mkdir(exist_ok=False)
    fetch = partial(verified, directory)
    token = ""
    if any(not (directory / name).exists() for name, _ in LAYERS):
        with urlopen("https://auth.docker.io/token?service=registry.docker.io&scope=repository:devkitpro/devkita64:pull", timeout=30) as f:
            token = json.load(f)["token"]
    for name, sha in LAYERS:
        uri = "https://registry-1.docker.io/v2/devkitpro/devkita64/blobs/sha256:" + sha
        package = fetch(name, sha, uri, {"Authorization": "Bearer " + token})
        subprocess.run(["tar", "-xzf", str(package), "--no-same-owner", "--wildcards", "-C", str(root), "opt/devkitpro/*"], check=True)
    # Same official packages as the pacman feed; fetch the upstream release
    # assets directly because some hosted CI runners are denied by the feed.
    for source, tag, name, sha in PACKAGES:
        print(f"Verifying {source} {tag}: {name}", flush=True)
        package = fetch(name, sha, f"{OZ}{source}/releases/download/{tag}/{name}")
        subprocess.run(["tar", "--zstd", "-xf", str(package), "--no-same-owner", "--wildcards", "-C", str(root), "opt/devkitpro/*"], check=True)
    name, sha = GLSL_PKG
    package = fetch(name, sha, GLSL + name)
    subprocess.run(["dpkg-deb", "-x", str(package), str(directory / "host")], check=True)

if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build (Re)FACE OFF for FM1-EMU offline. Never run the updater or build a loader.

Run python3 tools/build_face_off.py from a checkout with the JieLi toolchain and AC79
SDK installed. Fresh checkouts need Pillow to generate headers. On macOS the
linux/amd64 debian:bookworm-slim image must already be available locally.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
import build as fw

DIST = fw.SRC / "dist"
VERSION = "0.5.2"
HEADERS = (
    "felucca_drumkits.h", "felucca_fm6.h", "felucca_font.h", "felucca_icons.h",
    "felucca_samples.h", "felucca_tables.h", "felucca_wavetables.h",
)


def check_headers():
    # The shared firmware detects optional private banks by __has_include.
    for folder in (fw.FW, fw.GEN):
        for path in folder.rglob("*.h"):
            if path.name.lower().startswith("kstation") or path.name.lower().endswith("_bank.h"):
                raise SystemExit(f"(Re)FACE OFF cannot use bank headers. Found {path}")
    return [name for name in HEADERS if not (fw.GEN / name).is_file()]


def docker_tool(tool, *args):
    """The upstream build_app calls this for each compiler and binutils step."""
    if tool == "cc":
        tool, args = "pi32v2/bin/clang", ("-target", "pi32v2", *args)
    rel = [str(a.relative_to(fw.SRC)) if isinstance(a, Path) else a for a in args]
    cmd = [
        "docker", "run", "--rm", "--pull=never", "--network=none", "--platform", "linux/amd64",
        "-v", f"{fw.SRC}:/work:ro", "-v", f"{fw.OUT}:/work/build",
        "-v", f"{fw.toolchain()}:/opt/jieli:ro", "-w", "/work",
        fw.DOCKER_IMAGE, f"/opt/jieli/{tool}", *rel,
    ]
    return subprocess.run(cmd, cwd=fw.SRC, check=True, stdout=subprocess.PIPE,
                          text=True, timeout=180).stdout


def configure():
    os.environ.setdefault("JIELI_TOOLCHAIN", str(Path.home() / ".jieli/toolchain"))
    fw.fm1pkg_make.SDK = Path(os.environ.get("AC79_SDK", Path.home() / "fw-AC79_AIoT_SDK"))
    for name, sha in fw.SDK_SHA256.items():
        if hashlib.sha256(fw.fm1pkg_make.sdk_file(name)).hexdigest() != sha:
            raise SystemExit(f"Unexpected AC79 SDK digest for {name}")
    for tool in ("pi32v2/bin/clang", "pi32v2/bin/ld", "common/bin/objcopy", "common/bin/objdump"):
        if not (fw.toolchain() / tool).is_file():
            raise SystemExit(f"Missing JieLi tool {tool}")
    if fw.use_docker():
        if not shutil.which("docker"):
            raise SystemExit("This host needs Docker for the linux/amd64 JieLi toolchain")
        fw.tc = docker_tool
    fw.CFLAGS.extend(["-DEP_ONLY=1", "-DCLIPPER_SYNTH=1"])
    fw.VERSION = f"(Re)FACE OFF {VERSION}"


def diagnostics(symbols):
    addresses = {}
    for name in ("diag_late", "diag_peak"):
        m = re.search(r"^([0-9a-f]+) .*\s" + name + r"$", symbols, re.M)
        if not m:
            raise SystemExit(f"Missing diagnostic symbol {name}")
        addresses[name] = int(m[1], 16)
    start = min(addresses.values())
    return dict(symbols=addresses, dump_address=start,
                dump_words=(max(addresses.values()) - start) // 4 + 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--headers-only", action="store_true",
                      help="regenerate the public headers using local assets, then stop")
    mode.add_argument("--check", action="store_true",
                      help="verify local inputs without writing files or running Docker")
    opts = parser.parse_args()
    # Ignore unrelated build settings and compiler include paths from the shell.
    for key in list(os.environ):
        if key.startswith("FELUCCA_") or key in ("NVOICE", "CPATH", "C_INCLUDE_PATH"):
            del os.environ[key]
    os.environ["FELUCCA_OTA"] = "0"
    missing = check_headers()
    if opts.headers_only or (missing and not opts.check):
        fw.generate()
        missing = check_headers()
    if missing:
        raise SystemExit("Missing headers. Run with --headers-only. " + ", ".join(missing))
    if opts.headers_only:
        return
    configure()
    errors = fw.mmio_check()
    if errors:
        raise SystemExit("\n".join(errors))
    if opts.check:
        print("Local tool files, SDK hashes, headers and register-access checks passed.")
        return

    # build.py's CLI also makes an update loader. Use only its application API.
    img, syms, dis, rt = fw.build_app()
    errors, notes = fw.check(img, syms, dis, rt)
    if errors:
        raise SystemExit("\n".join(errors))
    diag = diagnostics(syms)
    pack = fw.fm1pkg_make
    package = pack.ufw(pack.flash_image(img, pack.KEY), b"", fw.PRODUCT)
    # 1 KiB container header and 20 marker bytes surround a fixed-size flash image.
    if len(package) != 0x400 + pack.FLASH_SIZE + 20:
        raise SystemExit("Unexpected package size for an empty updater payload")
    DIST.mkdir(exist_ok=True)
    path = DIST / f"ReFACE-OFF-{VERSION}-EMU-ONLY.fwsc"
    manifest = dict(
        version=fw.VERSION, target="FM1-EMU only", package=path.name,
        package_sha256=hashlib.sha256(package).hexdigest(), package_bytes=len(package),
        application_sha256=hashlib.sha256(img).hexdigest(), application_bytes=len(img),
        free_application_bytes=fw.APP_SLOT - len(img), checks=notes, sdk_sha256=fw.SDK_SHA256,
        ep_only=True, updater_entry_compiled=False, updater_payload_bytes=0,
    )
    path.write_bytes(package)
    for name, data in (("build-manifest", manifest), ("diagnostic-symbols", diag)):
        (DIST / f"{name}.json").write_text(json.dumps(data, indent=2) + "\n")
    print(*notes, sep="\n")
    print(manifest["package_sha256"], path)


if __name__ == "__main__":
    main()

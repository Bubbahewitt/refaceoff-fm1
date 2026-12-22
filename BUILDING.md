# Building and testing (Re)FACE OFF

Run commands from the repository root. The builds and automated tests do not open a MIDI port or install anything on the FM-1.

## Local tests and demos

Use a C compiler, Python 3.9 or newer, Pillow, and Node.js 22 or newer for the installer tests.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install Pillow==11.3.0
python3 tools/build_face_off.py --headers-only
sh tests/run.sh
sh tests/demos.sh
node --test tests/installer.mjs
```

The host tests cover instrument controls, audio, stereo panning, live recording and effect switching. The five generated WAVs in `dist/` use the firmware's synthesis code. The installer tests use simulated MIDI ports and the checked-in hardware file.

## Cross-compiler and SDK

Use Linux x86-64 or macOS with Docker Desktop and a shared project folder. The compiler targets JieLi pi32v2. These commands download the compiler and the matching SDK.

```sh
sh tools/get_toolchain.sh
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
```

Set `JIELI_TOOLCHAIN` and `AC79_SDK` to use locations other than `~/.jieli/toolchain` and `~/fw-AC79_AIoT_SDK`. On macOS, start Docker and fetch the image once with `docker pull --platform linux/amd64 debian:bookworm-slim`. Subsequent compiler runs use the local image with networking disabled.

## Packages

After generating the headers, run the following commands in order.

```sh
python3 tools/build_face_off.py --check
python3 tools/build_face_off.py
python3 tools/build_reface_hardware.py
sh tests/check-packages.sh
cmp dist/ReFACE-OFF-0.5.2-HARDWARE.fwsc docs/firmware/ReFACE-OFF-0.5.2-HARDWARE.fwsc
```

Each build writes a package and a manifest under `dist/`. The emulator build omits the updater. **Never flash EMU-ONLY.** The hardware build includes the update loader and identifies as `FM-1_952`. To simulate an upgrade and rollback, pass a previous hardware package path to `sh tests/check-packages.sh`.

## Browser installer

GitHub Pages serves `docs/` directly. Run `python3 -m http.server 8080 --bind 127.0.0.1 --directory docs` and open [localhost](http://localhost:8080/) in desktop Chrome for a local preview. The preview buttons only switch screenshots. **Connect FM-1** asks for MIDI permission. Writing requires a separate confirmation.

When releasing a new version, update the hardware file, its exception in `.gitignore`, and the size, ID, filename and SHA-256 in `docs/fm1pkg.js`. Update the version labels and links, rerun the tests and compare the hosted download against the release. Keep emulator files out of the installer.

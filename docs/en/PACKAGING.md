# Packages

What a release of Sillage contains, how each package is built, and how to check a download.

## What is published

| File | For | Built by |
|---|---|---|
| `sillage-<v>-win64-setup.exe` | Windows 10/11, 64 bit: installer (per user by default, no administrator needed) | the CI (`windows-dist`) |
| `sillage-<v>-win64-portable.zip` | Windows: unzip and run | the CI (`windows-dist`) |
| `sillage-<v>-linux-amd64.deb` | Debian, Ubuntu and derivatives, PC | the CI (`linux-deb`) |
| `sillage-<v>-linux-arm64.deb` | Same, on ARM64 (Raspberry Pi 4/5 with a 64 bit system); public repository only | the CI (`linux-arm64-deb`) |
| `sillage-<v>-x86_64.AppImage` and `.zsync` | Any recent Linux, PC: one file, Qt included; the `.zsync` lets AppImageUpdate fetch only what changed | the CI (`linux-appimage`) |
| `SHA256SUMS.txt` | Checksums of every file above | the release script |
| `*.asc` | Detached GPG signatures of the Linux packages and of `SHA256SUMS.txt` | the release script |

Every package holds the application (`sillage`) and the command line (`sillage-cli`). The Windows packages also hold ExifTool (in the `exiftool` folder, found by the program
before the PATH); the `.deb` recommends `libimage-exiftool-perl`, and the AppImage needs ExifTool installed.
The Windows script reads it from `third_party/exiftool-win` (the unzipped Windows Executable of exiftool.org, not in the
repository) or from `-ExifToolDir`.

The packages are never built by hand for a release: the release script downloads the artifacts of the CI run of
the tagged commit, so what is published is what was built and tested there.

## Windows

`scripts/windows/package-win.ps1` builds the program with the `mingw-app` preset (MSYS2 UCRT64), copies the two
programs into a folder and runs `windeployqt6` on it. `windeployqt6` copies Qt and its plugins but not the MinGW
libraries those need in turn (harfbuzz, freetype, ICU, glib, zlib, the C++ runtime...). The script follows the
dependencies of every program, library and plugin of the folder with `objdump` and copies what is found in the
MSYS2 folder, until nothing new turns up. The result is checked on a `PATH` that holds nothing of MSYS2.

The installer (`installer/sillage.iss`, Inno Setup 6) installs per user unless asked otherwise. Optional tasks:
desktop icon, the right-click "Add to Sillage" on folders, and the new-version check (on by default, with or without
beta and release candidates). Unticking the check writes "off" for it; the other unticked tasks write nothing. Uninstalling
removes the files and the registry keys of the installer, and keeps the catalogs and the settings.

The settings live in the registry of the user (`HKEY_CURRENT_USER\Software\sillage`), so the zip is a portable
program, not a portable profile. Catalogs go where the settings say (by default next to the program).

## Linux

`cmake --install` puts the programs, the desktop entry, the AppStream description and the icons under their usual
names (`fr.morfredus.sillage`). Both Linux packages are made from that installation.

- **.deb**: `scripts/linux/package-deb.sh`. The dependencies are the libraries the programs ask for directly,
  resolved on the machine that builds, plus `libxcb-cursor0` (the xcb Qt plugin needs it since Qt 6.5). The
  architecture is the one of the build machine: arm64 is built on an ARM64 machine, not cross compiled.
- **AppImage**: `scripts/linux/package-appimage.sh` (linuxdeploy and its Qt plugin, pinned by version and
  SHA-256, downloaded on the first run). It is built on Ubuntu 22.04 (glibc 2.35) so that it runs on anything newer.

## Checking a download

Checksums (any system with `sha256sum`):

```
sha256sum -c --ignore-missing SHA256SUMS.txt
```

Signature of a Linux package, with the public key of the project (`docs/sillage-public.asc` in the repository):

```
gpg --import sillage-public.asc
gpg --fingerprint 7F7843D7E8A55F5E43C6B7F8EF053994CC6F291A
gpg --verify sillage-<v>-linux-amd64.deb.asc sillage-<v>-linux-amd64.deb
gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt
```

The fingerprint must be `7F78 43D7 E8A5 5F5E 43C6  B7F8 EF05 3994 CC6F 291A`, the key named "morfredus (Sillage release)".

The second command covers the Windows files too, through their checksums. The Windows files are not signed with
a code-signing certificate: SmartScreen may warn on the first run.

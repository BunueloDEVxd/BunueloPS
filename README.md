# BunueloPS 1.2

PlayStation emulator for Nintendo 3DS, focused on Old 3DS, with ARM dynamic recompilation, PICA200 rendering and a built-in game selection menu.

**Status:** 1.2 public release, based on the console-tested 1.1.05 build. Performance and compatibility vary by game. See the [compatibility list](COMPATIBILITY.md).

## Download and install

<!-- DOWNLOAD_START -->
[Download BunueloPS.cia](https://github.com/BunueloDEVxd/BunueloPS/releases/download/v1.2/BunueloPS.cia) · [All releases](https://github.com/BunueloDEVxd/BunueloPS/releases)

![Install BunueloPS via FBI QR code](docs/qr-v1.2.png)

In FBI: **Remote Install → Scan QR Code**. Wi-Fi and compatible custom firmware are required.
<!-- DOWNLOAD_END -->

### Manual installation

1. Download the CIA from the release, copy it to the SD card and install it with FBI on compatible CFW.
2. Provide your own legally obtained PlayStation BIOS and game backups. Neither is included in this repository.
3. Use the following folders on the SD card:

| Folder | Contents |
| --- | --- |
| `/3ds/BunueloPS/bios` | PlayStation BIOS |
| `/3ds/BunueloPS/games` | Game files |
| `/3ds/BunueloPS/covers` | Manually downloaded PNG or JPG covers, with the same base name as the game |
| `/3ds/BunueloPS/saves` | Memory card saves and save states |

Back up your saves before installing an update.

## Features

- Old 3DS-focused emulation with an ARM dynamic recompiler.
- PICA200 renderer and configurable frameskip.
- Stereoscopic 3D game selector with animated cover carousel, cover cache and continuous navigation.
- Save states and memory card persistence.
- Adaptive pitch-preserving AUTO audio mode.
- Improved HOME suspend/resume and application closing.
- Optional touch-screen shoulder buttons and audio output.
- CIA and 3DSX builds.
- Developer mode: press L + R + SELECT in the game selector to view diagnostic information.
- Game-specific Resident Evil 3 item-box/inventory compatibility fix.

For 3DSX installation, copy the `3ds` folder from the release ZIP to the SD card root.


## Compile

Requires devkitPro/devkitARM, libctru, citro3d, citro2d, libpng, libjpeg, zlib and 3DS tools. MakeROM 0.19.0 is required separately for CIA packaging.

```sh
make test
make -f Makefile.pica all
make -f Makefile.pica cia MAKEROM=/path/to/makerom
```

See [release notes](docs/RELEASE-1.2.md) for changes and [publishing guide](docs/PUBLICAR.md) for GitHub releases.

## Licenses and credits

Code derived from [PSX3D](https://github.com/BreadChaser/PSX3D) and [PCSX-ReARMed](https://github.com/notaz/pcsx_rearmed). Their source code, authors and GPL licenses are preserved, along with the licenses of their dependencies. See [LICENSE](LICENSE) and the licenses in `third_party/` and `native_pica/`.

Thank you to the upstream developers and everyone testing BunueloPS! <3

This is an independent homebrew project, not an official Sony or Nintendo product.

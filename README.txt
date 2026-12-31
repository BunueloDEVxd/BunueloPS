# BunueloPS 1.0

PlayStation emulator for Nintendo 3DS, focused on Old 3DS, with ARM dynamic recompiler, PICA200 renderer and game menu.

## Download and install

To install manually: download the CIA, copy it to the SD and install it through FBI with CFW compatible. The games and BIOS must be provided by the user;
They are not distributed in this repository. Save your memory files in /3ds/BunueloPS/saves. The game covers must be downloaded manually (PNG and JPG as safe formats), share the name of the rom and be located in /3ds/BunueloPS/covers.

## Compile

Requires devkitPro/devkitARM, libctru, citro3d, citro2d, libpng, libjpeg,
zlib and 3DS tools. MakeROM 0.19.0 is required separately for CIA.

```sh
make test
make -f Makefile.pica all
make -f Makefile.pica cia MAKEROM=/path/to/makerom
```

## Licenses and credits

Code derived from [PSX3D](https://github.com/BreadChaser/PSX3D) and [PCSX-ReARMed](https://github.com/notaz/pcsx_rearmed). Its source code is preserved,
authors and GPL licenses, along with the licenses of their dependencies. See LICENSE and the licenses within third_party/ and native_pica/. Ty <3

It is not an official Sony or Nintendo product. 
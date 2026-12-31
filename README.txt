# BunueloPS 1.0

Emulador de PlayStation para Nintendo 3DS, enfocado en Old 3DS, con recompilador dinámico ARM, renderizador PICA200 y menú de juegos.

## Descargar e instalar

Para instalar manualmente: descarga el CIA, cópialo a la SD e instálalo mediante FBI con CFW compatible. Los juegos y BIOS deben ser aportados por el usuario; no se distribuyen en este repositorio. Guarda tus archivos de memoria en /3ds/BunueloPS/saves. Las portadas de los juegos deben de descargarse de forma manual (PNG y JPG como formatos seguros), compartir el nombre de la rom y ubicarse en /3ds/BunueloPS/covers.

## Compilar

Requiere devkitPro/devkitARM, libctru, citro3d, citro2d, libpng, libjpeg, zlib y herramientas 3DS. MakeROM 0.19.0 se requiere por separado para CIA.

```sh
make test
make -f Makefile.pica all
make -f Makefile.pica cia MAKEROM=/ruta/a/makerom
```

## Licencias y créditos

Código derivado de [PSX3D](https://github.com/BreadChaser/PSX3D) y [PCSX-ReARMed](https://github.com/notaz/pcsx_rearmed). Se conserva su código fuente, autores y licencias GPL, junto con las licencias de sus dependencias. Consulta LICENSE y las licencias dentro de third_party/ y native_pica/. No es un producto oficial de Sony o Nintendo.

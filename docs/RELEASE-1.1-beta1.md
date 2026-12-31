# BunueloPS 1.1 beta 1 — 31/12/2026

Base: BunueloPS 1.0 HOME (fuentes de BunueloPS-v1.0-GitHub.zip).
Se conserva el núcleo PSX3D, JIT, PICA, ajustes, audio, estados, tarjetas, icono y banner.
Title ID 000400000F5B5000 sin cambio. TMD 1026 (incremental respecto de 1025),
nombre de versión en la aplicación 1.1.0-beta1. Se emplea numeración interna
incremental para esta beta porque makerom 0.19.0 no conservó el componente
menor solicitado en sus pruebas de generación CIA.

## Selector estereoscópico
- Slider físico: dos framebuffers de la pantalla superior, disparidad horizontal
  gradual por tamaño/profundidad de la tarjeta. Fondo y texto sin disparidad.
- Slider abajo: imagen 2D, solo un ojo. Compatible con 2DS.
- Carrusel existente de nueve pasos, profundidad interpolada junto con tamaño.
- Se desactiva el 3D antes de iniciar un juego. No se añade coste estéreo al núcleo
  durante la emulación. No modifica el renderizador PS1 PICA.
- Refresco después de HOME y comprobación APT durante la animación.

## Diagnóstico HOME
En la foto: Data Abort, Translation - Section, escritura.
PC 0x0020D988, LR 0x0020B984, SP 0x08103438 y FAR 0x08103434 (lectura visual).
El desensamblado de la CIA 1.0 publicada contiene e52de004 (push {lr}) en
0x0020D988. Se recompiló la base con devkitARM 16.1.0/libctru 2.7.0:
PC corresponde a syncArbitrateAddress, LR a gspEventThreadMain.
Los bloques de instrucciones contiguos en ambas direcciones coinciden byte
por byte con los de la CIA original, aunque la reconstrucción completa no
es idéntica. La diferencia FAR-SP=-4 concuerda con el push.
La versión 1.0 omitía gfxExit cuando aptShouldClose era verdadero.
Por tanto, el hilo GSP podía seguir vivo durante la liberación del heap;
esta es la explicación respaldada por el código y la excepción.
En libctru 2.7.0, gfxExit verifica gspHasGpuRight antes de esperar VBlank
y llama gspExit, que despierta y une el hilo. La beta restablece gfxExit
en todas las salidas, sin reactivar PICA/DSP al cancelar una partida suspendida.
Se conserva el guardado en la suspensión y se registra home-exit.log antes y
después de gfxExit. Si el cierre falla, enviar ambos logs y el volcado Luma.

Referencias:
- https://github.com/devkitPro/libctru/blob/master/libctru/source/gfx.c
- https://github.com/devkitPro/libctru/blob/master/libctru/source/services/gspgpu.c
- https://github.com/devkitPro/libctru/blob/master/libctru/source/system/ctru_exit.c
- https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/os.h

## Pruebas
- make test: PASS (host).
- make -f Makefile.pica test-menu: PASS (buffers de ambos ojos, guardas, animación,
  slider apagado, cancelación durante animación, carátulas).
- ARM 3DSX, CIA y verificación estructural: PASS.
- Hardware: pendiente. No se asegura mejora de FPS, eliminación del crash ni
  comodidad del 3D hasta probar en Old 3DS física.

## Prueba en consola
1. Respaldar /3ds/BunueloPS/saves y config.ini, conservar CIA v1.0.
2. Sobreinstalar CIA con FBI o sustituir 3DSX.
3. Selector: subir y bajar slider, mover carrusel, verificar ambos ojos y pantalla inferior.
4. Selector: HOME, reanudar; HOME, abrir otra app; volver a abrir BunueloPS.
5. Durante juego: guardar dentro del juego, HOME, reanudar; HOME, abrir otra app.
6. Abrir BunueloPS de nuevo y comprobar tarjeta/estado y juego en 2D.
7. Si falla, guardar volcado Luma con A y enviar /luma/dumps/arm11/ correspondiente,
   /3ds/BunueloPS/home-exit.log y /3ds/BunueloPS/bunuelo.log.

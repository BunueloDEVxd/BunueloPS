# BunueloPS — plan de lanzamiento 1.0 (Old 3DS)
Fecha: 30/12/2026. Base congelada: v0.12.19. Estado: planificación, no candidato 1.0 ni CIA construido.

## 1. Objetivo y línea base
Obtener al menos un 5% de rendimiento adicional **frente a v0.12.19**, sin subir el reloj emulado, aumentar el frameskip, cambiar resolución ni reducir precisión o calidad de audio. El 5% es un criterio de aceptación, no una promesa.

Datos exploratorios de Resident Evil Director's Cut; PICA, JIT, reloj 35, AUTO nivel 2 (50% objetivo), 900–1100 RTPT por fotograma muestreado, seis intervalos en cada log:
 
| Métrica | 0.12.18 | 0.12.19 | Meta provisional |
|---|---:|---:|---:|
| FPS emulación | 55,510 | 56,082 | 58,886 |
| FPS visuales | 13,795 | 13,903 | 14,598 |
| Núcleo sin muestreo (ms/frame) | 16,760 | 16,646 | ≤15,853 |
| GTE bruto (ms/frame muestreado) | 7,699 | 7,321 | Medir |
| RTPT (ms/frame muestreado) | 3,057 | 3,007 | Medir |
| Iluminación (ms/frame muestreado) | 2,121 | 1,930 | Medir |
| GPU comandos (ms/frame) | 4,636 | 4,641 | Medir |
| IRQ inclusivo (ms/frame muestreado) | 4,799 | 4,956 | Medir |

Fuentes: logs del usuario `bunuelo(20261230-200203).log` y `bunuelo(20261230-202027).log`. Selección y cálculos reproducibles con `benchmark_1_0.py`. No son escenas controladas. Los tiempos de las secciones pueden solaparse; no sumarlos para atribuir coste exclusivo. La v0.12.19 terminó la sesión con guardado=1 y JIT confirmado. El objetivo de tiempo es 16,6462/1,05 = 15,8535 ms, no reducir exactamente 5% el tiempo. La mejora de throughput se calcula como (tiempo base / tiempo candidato − 1)×100.

## 2. Ruta de desarrollo
Cada versión contiene un experimento principal, ejecuta make test y se compara en consola contra la base congelada y la versión inmediatamente anterior. Si no demuestra beneficio o provoca regresiones, revertir o repetir la medida; no acumular cambios inútiles.

| Hito | Cambio propuesto | Presupuesto de ahorro (no predicción) |
|---|---|---:|
| 0.12.20 | RTPT: reducir recargas de registros y accesos a la pila de la matriz, conservar cálculos de 64 bits y flags. Comprobar si la tabla de recíprocos de 128 KiB perjudica caché antes de experimentar con ella. | 0,25 ms |
| 0.12.21 | IRQ/RCNT: medir coste exclusivo, especializar el despacho y rescheduling frecuente de contadores sin perder eventos ni alterar ciclos. | 0,20 ms |
| 0.12.22 | PICA: medir coste de búsqueda/memo de texturas y reutilización de estado por primitiva; evitar recomputaciones conservando CLUT, transparencias y coherencia VRAM. | 0,25 ms |
| 0.12.23 (si hace falta) | JIT: reducir guardados/llamadas redundantes en operaciones COP2 mediante liveness; preservar instrumentación equivalente y flags. Si las mediciones muestran otro cuello de botella, adaptar esta fase. | 0,15 ms |
| 1.0.0-rc1 | Integración de mejoras verificadas, regresión completa, paquete 3DSX y primer CIA de prueba. | Validar 5% conjunto |
| 1.0.0 | Publicar solo después de pasar los criterios de rendimiento, compatibilidad y CIA. | ≥5% de throughput |

Los presupuestos son objetivos de diseño y no mediciones; 0,85 ms de ahorro global tendría que verificarse en el tiempo del núcleo, no sumando perfiles inclusivos. El orden puede variar según el log. Si no se llega al objetivo, continuar con candidatos 0.12.x; no etiquetar una 1.0 prematuramente.

## 3. Protocolo de medición definitiva
1. Guardar copia del archivo de partida/savestate y configuración. Usar la misma consola, versión de Luma/firmware, formato de disco y BIOS.
2. Fijar FS1, reloj 35, PICA, JIT, modo de audio VARIABLE, resolución nativa; no cambiar ajustes entre pruebas. Repetir exactamente el mismo recorrido de Resident Evil con dos o más personajes, desde el mismo estado. Alternar base/candidato y hacer tres pares (A-B, B-A, A-B), reiniciando aplicación entre cada uno. Guardar logs al salir al selector. No comparar rutas distintas.
3. Tras 30 s de calentamiento, medir 60 s repetibles (30–90 s del log, o ventana fijada antes de correr). Si no se puede sincronizar esta ventana con la escena, fijar una diferente para ambos antes de la prueba. El modo AUTO solo sirve como diagnóstico complementario, no como criterio principal.
4. Comparar promedio por ejecución y mediana de las tres ejecuciones por versión; conservar todas las ejecuciones. El script resume logs y audio, no demuestra identidad de la escena. Comparar adicionalmente intervalos bajos y tirones; si la variabilidad supera la ganancia, repetir.
5. Criterio: mejora de throughput ≥5% (base_ms/candidato_ms ≥1,05) con FPS visuales sin regresión y objetivo de +5% cuando no estén limitados por el juego. Si la animación permanece igual a pesar del aumento de throughput, reportarlo expresamente y no confundir los FPS de emulación con los visuales. Si los FPS visuales están por debajo del límite del juego, priorizar que también suban. Log sin underruns adicionales durante la ventana, sin drops adicionales ni cortes audibles.
6. Recalcular la meta sobre la base **controlada** FS1; 15,853 ms y 14,598 FPS visuales son referencias provisionales de los logs AUTO, no umbrales definitivos para otra configuración.

Ejemplo:
```bash
python3 docs/benchmark_1_0.py --baseline base1.log base2.log base3.log \
  --candidate rc1.log rc2.log rc3.log --mode FS1 --start-ms 30000 --end-ms 90000
```
Para reproducir los datos exploratorios de este documento:
```bash
python3 docs/benchmark_1_0.py --baseline 'bunuelo(20261230-200203).log' \
  --candidate 'bunuelo(20261230-202027).log' --mode AUTO --level 2 \
  --rtpt-range 900 1100 --start-ms 0 --end-ms 999999
```

## 4. Matriz de regresión física (Old 3DS)
- Resident Evil Director's Cut: escena de varios personajes, transición de habitación, iluminación, polígonos, guardado/carga.
- Castlevania SOTN: textos y FMV, combate, audio, escena 512×240.
- Dino Crisis: inventario, transición de cámara, personajes.
- CTR: carga de pista y dos vueltas, texto, audio.
- Pepsiman: menú, primer nivel y varias transiciones.
- Verificar control táctil L2/R2, ajustes y retorno al selector, dos o más estados por juego y memoria virtual tras cerrar/reabrir. Realizar una sesión continua de 30 min como mínimo sin bloqueo y sin regresiones frente a la base. No declarar compatibilidad universal por esta matriz.
- Ejecutar make test y compilar ARM en cada candidato. Archivar códigos de salida y checksums. La prueba host no sustituye hardware.

## 5. CIA — plan técnico y documentación
Estado confirmado a fecha de este plan: el proyecto genera ELF, SMDH y 3DSX con Makefile.pica; la caché del SDK contiene 3dsx.specs, pero **no contiene makerom, ctrtool, bannertool ni un RSF del proyecto**. Por ello no hay CIA compilado. No renombrar 3DSX a CIA.

Recursos ya presentes:
- native_pica/assets/BPS_icon.png: icono BPS 48×48.
- native_pica/assets/BPS_banner.cgfx: CGFX original del usuario.
- native_pica/assets/BPS_jingle.wav y BPS_banner_audio.wav: audio aportado y conversión.
- native_pica/assets/BPS_banner.bin: CBMD/CWAV elaborado por build_banner.py; estructura comprobada, reproducción en HOME pendiente.
- build-pica/BunueloPS.elf y build-pica/BunueloPS.smdh: resultado de la compilación de la base.

### 5.1 Preparación del candidato CIA
1. Obtener MakeROM y CTRTool desde la distribución pública de Project_CTR, fijar sus versiones/commits y SHA-256 en el manifiesto. No utilizar claves retail ni firmar como juego comercial.
2. Crear `packaging/BunueloPS.rsf` propio con Title ID de homebrew estable y no colisionante. Reservar ID solo tras comprobar instalación de prueba; conservarlo para actualizaciones. Configurar compatibilidad Old 3DS, servicios, memoria, stack y permisos mínimos requeridos por los servicios de libctru y el preflight JIT. No copiar sin revisar permisos de juegos/otros homebrew. Probar la entrada ELF y layout de memoria del título instalado: no asumir que una ELF enlazada para 3DSX arranca igual como CIA.
3. Añadir objetivo `make -f Makefile.pica cia` que dependa del ELF apto para CIA, SMDH, banner, RSF y herramientas, falle claramente si falta alguno; no permitir que un fallo invalide el 3DSX. Regenerar banner desde los recursos propios con el script existente, documentar versiones y hashes.
4. El comando orientativo del empaquetador (a ejecutar después de crear/validar el RSF y confirmar el ELF apto, no un comando probado con este proyecto):
```bash
make -f Makefile.pica -j4
python3 native_pica/assets/build_banner.py
makerom -f cia -target t -o build-pica/BunueloPS.cia \
  -elf build-pica/BunueloPS.elf -rsf packaging/BunueloPS.rsf \
  -icon build-pica/BunueloPS.smdh -banner native_pica/assets/BPS_banner.bin
ctrtool build-pica/BunueloPS.cia
sha256sum build-pica/BunueloPS.cia build-pica/BunueloPS.3dsx
```
5. Inspeccionar metadatos/Title ID, contenido NCCH y ExeFS, icono/banner, tamaño y hashes. Verificar que ningún BIOS, firmware DSP propietario, ROM o guardado del usuario se distribuye.
6. Instalar el CIA candidato en Old 3DS con CFW compatible mediante FBI. Antes, respaldar sdmc:/3ds/BunueloPS/saves y configuración. Confirmar icono, título, banner, jingle, arranque, permisos SD, preflight JIT=1, pruebas de ejecución/caché, memoria y DSP. Si preflight falla no aceptar una compilación que silenciosamente quede en INT como equivalente. Mantener la misma raíz SD: juegos, bios, covers y saves deben compartirse con 3DSX. Probar cierre, reinstalación/actualización y conservación de datos. Dejar 3DSX como vía de recuperación.
7. Repetir benchmark y matriz de regresión en CIA; no aceptar degradación respecto de 3DSX por cambios de memoria o arranque. Documentar instalación, actualización, desinstalación y respaldo, requisitos, limitaciones, licencias y resultados.

### 5.2 Entrega 1.0.0
- BunueloPS-v1.0.0.zip: 3DSX y SMDH, CIA final verificado, carpetas vacías, LEEME de instalación y hashes; sin ROM/BIOS/DSP/saves privados.
- BunueloPS-v1.0.0-source.zip: fuente completa incremental y licencias de terceros, RSF, Makefile, recursos, scripts de diagnóstico y build reproducible.
- CHANGELOG, resultados controlados base vs 1.0, guía CIA y limitaciones por consola/juego. Etiqueta de release solamente al cumplirse los criterios.

Fuentes externas para empaquetado:
- Project_CTR: https://github.com/3DSGuy/Project_CTR y https://github.com/3DSGuy/Project_CTR/releases (MakeROM crea y CTRTool inspecciona los formatos).
- Documentación MakeROM: https://3dbrew.org/wiki/Makerom (RSF y sintaxis del target test para homebrew).
- devkitPro hbmenu: https://github.com/devkitPro/3ds-hbmenu (diferencia de lanzamiento 3DSX frente a CIA).
Fuentes internas: Makefile.pica, native_pica/assets/README.md, native_pica/main.c, third_party/psx3d_core/libpcsxcore/new_dynarec/new_dynarec.c y logs citados.

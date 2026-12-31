# BuñueloPS 0.11.9 — Native PICA (experimental)

## 1.0.1 — CIA, HOME y banner animado

- ExHeader: retirar 0x92/0x94; verificar ambas listas de SVC en el CIA. Mantener núcleo y preflight JIT.
- Hook APT de juego: drenar GPU, limpiar cola DSP antes de suspender; reanudar tras aptMainLoop con estado PICA invalidado, audio y temporización reiniciados.
- BNR regenerado con rutinas de bannertool, CGFX original con animación CANM y WAV estéreo. Verificación exacta de datos; visualización no confirmada.
- Ver docs/FIX_1.0.1.md. Pendiente de validación en Old 3DS.


## 1.0.0 — primer lanzamiento (CIA experimental)

- Base incremental 0.12.23, sin cambios al núcleo emulado, PICA, audio ni al planificador.
- Se fija la versión de la aplicación y se añade un objetivo CIA con MakeROM, RSF propio y verificación estructural/integridad independiente.
- 3DSX y CIA comparten archivos SD. El CIA incorpora icono, banner y jingle existentes y debe probarse en consola con Luma. Title ID provisional: 000400000F5B5000. Verificar que no colisiona antes de instalar.
- La meta del 5% no se confirmó: los dos logs de 0.12.23 arrojan +1,85% y -0,83% de throughput del núcleo respecto de 0.12.19 en comparación exploratoria. El lanzamiento se realiza por solicitud del usuario; las pruebas controladas y regresiones físicas permanecen pendientes.
- Guía y datos: docs/GUIA_CIA_1.0.md. Plan anterior: docs/PLAN_BunueloPS_1.0.md.


## v0.12.23 — PICA + JIT (hitos .22 y .23 combinados)

- Log físico .21: `bunuelo(20261230-204013).log`. Comparación exploratoria de seis intervalos AUTO nivel 2, RTPT 900–1100 por fotograma muestreado, frente a .19: núcleo 16.646 -> 16.848 ms (-1.20% throughput), FPS emu 56.082 -> 55.342, FPS visuales 13.903 -> 13.760 (-1.03%), IRQ 4.956 -> 4.829 ms. Cero drops/underruns en ambos grupos. Las escenas no son controladas; no atribuir causalidad ni confirmar regresión definitiva.
- Motivo PICA: 62 reportes del log .21 acumulan 1,227,057 hits de vía 0, 1,051,522 hits de vía 1 y 1,402,799 misses (38.1%). No todos son evitables; incluyen invalidaciones, regiones y cambios reales de textura. Se alinea la clave rápida con la identidad del camino lento: página, profundidad (3 -> 2), CLUT solo en texturas indexadas y ventana solo cuando hay máscara. El índice del conjunto deriva de esa identidad, no de bits de mezcla ni CLUT irrelevante. Se mantienen los controles de generación/época y límites de tiles. No modifica CLUT, transparencias, decodificación ni sincronización.
- JIT ARM11: NCLIP sin flags se emite inline con las 9 instrucciones del helper existente; evita preparar el opcode, la llamada y el retorno, sin eliminar stalls, guardados/restauraciones o instrumentación. El caso con flags permanece igual. Aumenta el tamaño del código JIT por instrucción NCLIP (~7 palabras más); puede afectar I-cache, medir. En .21 el grupo NCLIP tiene hasta ~1.35 ms en los intervalos del final del log; no todo ese tiempo es evitable.
- Modelos PC: canonización 200,000 casos, memo 100,000 iteraciones, NCLIP 1,531,441 triángulos; comparación del modelo de emisión de 9 palabras con el helper ARM enlazado (idénticas salvo el retorno omitido). No es ejecución del JIT en consola.
- Mantiene .20/.21 incrementalmente aunque no demuestran beneficio; dos nuevos cambios juntos por petición del usuario. Si la regresión se confirma en prueba controlada, separar y revertir cambios improductivos. No modifica frameskip, audio, reloj, calidad, resolución ni guardados. Objetivo 5% y CIA pendientes.


## v0.12.21 — RTPT + planificación de eventos (hitos .20 y .21)

- RTPT ARM: reutiliza el registro de la segunda fila de la matriz a través de los tres vértices, evitando tres accesos a pila. La ruta sin flags evita dos saturaciones IR3 intermedias no usadas; conserva el resultado final.
- IRQ: cálculo directo del mínimo de los eventos periódicos RCNT y SPU_UPDATE y despacho directo cuando son los únicos pendientes. Se conserva el orden, los plazos, las mutaciones durante callbacks y la ruta general. No se alteran frecuencias de timers, reloj emulado ni audio.
- Sin cambios al renderer PICA, frameskip, resolución, controles o guardados.
- Referencia preliminar: log físico de v0.12.19 (bunuelo(20261230-202027).log), seis intervalos nivel 2: 56.082 FPS emulados, 13.903 FPS visuales, 16.646 ms por frame no muestreado; GTE 7.321 ms, RTPT 3.007 ms, IRQ 4.956 ms y GPU 4.641 ms según sus respectivas categorías. Las categorías pueden solaparse; no sumar como tiempos exclusivos.
- Meta provisional: +5% en rendimiento equivale a 58.89 FPS emulados, 14.60 visuales o 15.853 ms (inverso de 1.05), según la métrica. Se requiere comparación controlada a FS1, misma escena, tres repeticiones por versión.
- Pruebas de modelos en PC: 1.8 millones de comparaciones RTPT (matriz/fila/vértice), 32768 máscaras y 100000 planificaciones aleatorias IRQ, 100000 escenarios con mutación durante despacho. No prueban directamente el ensamblador en hardware.
- Los dos hitos se combinan por petición del usuario. No se puede atribuir una mejora individual sin A/B separado. La mejora de rendimiento en consola no está confirmada. La CIA y la versión 1.0 quedan pendientes de validación.
- Plan y analizador: docs/PLAN_BunueloPS_1.0.md y docs/benchmark_1_0.py.


Un núcleo separado, basado en el renderer GPL de PSX3D por BreadChaser.
Se conservan los ejecutables de BunueloPS 0.10.8 byte por byte como respaldo.
No es un duplicado de PSX3D: la interfaz, selector, controles, audio, temporización
y manejo de tarjetas provienen de BunueloPS, y el nuevo núcleo es una integración.

## v0.11.9 — Pantalla inferior, carrusel animado y carátulas
- Corrección RGB565: consoleInit de libctru configura la pantalla inferior
  en formato de 2 bytes/píxel (verificado en la implementación ARM del SDK).
  La versión anterior escribía y limpiaba como BGR8, 3 bytes/píxel.
  Ambas pantallas del menú ahora usan RGB565 y se limpian/vuelcan con su
  tamaño correcto; se mantiene BGR8 para el render de juego superior.
- Transición de carrusel de nueve pasos, con interpolación smoothstep de
  posición y tamaño; ~150 ms si alcanza 60 Hz. Durante la transición no
  se lee la SD. Se mantienen hasta diez carátulas en la transición y solo
  cinco en reposo; todas se liberan antes de iniciar partida.
- Carátulas opcionales: /3ds/BunueloPS/covers/<nombre sin extensión>.bin
  (128x128 RGB565) o .png (máximo 1024x1024, archivo de hasta 2 MiB).
  Precedencia BIN, PNG, ICON0.PNG embebido en PBP. En PBP se lee solo
  esa sección y se validan todos los offsets; no se modifica el juego.
  Las imágenes se ajustan a 128x128 respetando proporciones.
  BIN/CUE, ISO y CHD no ofrecen un campo estándar de carátula;
  todavía no hay captura automática de pantalla como alternativa.
- Pruebas host: límites de framebuffer RGB565 (canarios), nueve pasos
  y fotograma final idéntico al selector fijo; PNG sintético y PBP
  sintético decodificados, validación de sus límites. make test y build
  de ARM11 correctos. No hay prueba física de esta versión.
- Núcleo, audio y frameskip iguales a 0.11.8. La animación es solo menú.

## v0.11.8 — Interfaz nativa, fase 1
Implementación incremental del selector y el inicio de la especificación
Bunuelo-interfaces suministrada por el usuario (la versión obsoleta
0.9.7 del documento no sustituye el núcleo 0.11.7).
- Pantalla superior: carrusel de carátulas, fondo integrado RGB565 con
  bandas, fuente monoespaciada con ñ y tildes, contador y nombre.
- Pantalla inferior: Ajustes táctil; inicio según diseño. Ajustes
  provisional permite cambiar AUTO/FS0/FS1 y modo de audio existente.
  Los valores se conservan durante la sesión, aún no en config.ini.
- Flechas izquierda/derecha: un juego; L/R: cinco; A: iniciar.
  Arriba/abajo y SELECT/Y se mantienen como atajos anteriores.
- Carátulas opcionales en /3ds/BunueloPS/covers/<nombre sin extensión>.bin:
  exactamente 32768 bytes, 128x128 RGB565 little-endian, filas arriba-abajo.
  No se incluyen carátulas de juegos. Si faltan o no son válidas, recuadro.
  Se guardan hasta cinco visibles en memoria y se liberan antes de jugar.
- Dibujo CPU directo sobre framebuffer rotado solo ante un cambio.
  El fondo se incorpora al ejecutable. No se usa HTML en consola.
- Interfaz en partida sin cambios: L+R+START para volver; siguen los mismos
  controles y manejo de memory cards. Guardar/cargar estados, pausa,
  remapeo, idiomas, volumen y ajustes persistentes quedan para fases siguientes.
- El núcleo PICA, JIT, gestión de audio, protección de inventario y AUTO
  permanecen iguales a 0.11.7. No se afirma aumento de rendimiento.
- Simulación de framebuffer y compilación ARM11 verificadas; falta validar
  pantalla táctil, swap y arranque en la consola física.

## v0.11.7 — AUTO y diagnóstico en RAM
- Consola v0.11.6: inventario de Dino Crisis confirmado correcto por el usuario.
  Se mantiene toda la protección de cambios de modo/interlace del renderer.
- AUTO predeterminado: inicia en FS1; si 10 ventanas de 24 vblanks
  consecutivas tienen coste medio inferior al 60% del presupuesto, prueba FS0.
  Si una ventana supera 90% vuelve a FS1. Nunca omite más de un flip consecutivo.
  No se modifica reloj, resolución, audio ni lógica de PS1. SELECT permite
  FS0 y FS1 fijos como comparación/diagnóstico. AUTO es experimental.
- Captura del log en RAM de 256 KiB desde el cuadro 180; no hay escritura
  periódica a SD ni volcado automático al llenar el buffer. Se retienen los
  datos recientes, descartando líneas antiguas al rotar. El arranque queda
  persistido; los errores explícitos del core y la salida normal sí vuelcan.
  Un reinicio/crash puede perder los datos de juego que no se hayan volcado.
- La salida puede tardar más en guardar el log; conservar L+R+START.
- Justificación: los flush de v0.11.6 duraron hasta 511 ms y cinco de seis
  intervalos posteriores en Dino Crisis cayeron a 53.79–57.46 FPS.
  En ambas sesiones JIT activo y guardado=1; Castlevania 58.29 EMU,
  Dino Crisis 59.19 EMU con numerosos intervalos de solo ~15 VID.
- No hay medición física de esta compilación.

## v0.11.6 — Cambios de modo y lectura VRAM
- Reloj fijo 35%; se elimina 30% por el fallo START reportado por el usuario.
  Los dos logs recibidos son al 35%, no permiten confirmar la causa a 30%.
- Dino Crisis v0.11.5 cambia a 320x480 y vuelve a 320x240. Se protege
  del frameskip RGB24, display deshabilitado, doble altura e interlace.
  Todo cambio de modo GP1 o de habilitación reinicia la cadencia y protege
  dos flips; no se reutiliza un snapshot antiguo durante la protección.
  No modifica interlace, resolución, mask ni reglas de rasterizado de PS1.
  Hipótesis de compatibilidad: aún no confirma que el inventario se vea.
  SELECT sigue permitiendo FS0 como prueba de aislamiento.
- Lectura de VRAM por tile: dirección base y orientación calculadas una vez,
  conversión exacta RGBA5551 a PS1 manteniendo máscara. No se reduce precisión.
- Menor frecuencia de flush del log (60 s en vez de 30 s); se mantienen
  muestras de 5 s y checkpoints. El flush individual podría aumentar de
  duración; un crash puede perder hasta aproximadamente 60 s de informes.
- Se conserva el perfil de audio, JIT, calidad nativa, memoria y FMV.
- Se agrega protected al reporte de frameskip. No hay cache persistente.
  No hay comparación física de rendimiento de esta nueva versión.

## v0.11.5 — Reducir mezcla PICA y medir SD
- El log v0.11.4 de Pepsiman registra 44.37 FPS emulados, 20.78 ms
  de execute y 7.25 ms de GPU (promedio de ocho intervalos de 45–80 s).
- Para texturas indexadas de 4/8 bits, si toda la CLUT carece del bit STP,
  se puede usar la mezcla opaca incluso si la primitiva pide semitransparencia.
  Se conserva el texel cero transparente; se excluye color directo, máscaras
  y reutilización de caché no clasificada. Se mide palette_opaque (aceptadas/candidatas).
- B alterna el reloj emulado 35% (predeterminado) / 30% (experimental).
  El subclock puede ralentizar la lógica interna del juego o causar bloqueos.
  Si ocurre, regresar a 35%. SELECT alterna FS0/FS1; FS1 predeterminado.
- Se registran estadísticas cada 5 s y se sincroniza el log cada 30 s,
  además de los hitos iniciales y la salida normal. log_flush_ms mide el coste.
  Si hay un cierre abrupto pueden perderse los últimos ~30 s de diagnóstico.
- Se conserva calidad nativa, sin dithering, interlacing adicional ni mejoras
  de resolución; audio, FMV, JIT y protecciones anteriores intactos.
- No hay caché persistente ni una mejora de FPS o textos confirmada en consola.

## v0.11.4 — Compatibilidad de textos / calidad nativa
FS1 sigue como predeterminado. SELECT en selector alterna FS0/FS1
temporalmente para aislar el problema de textos (A inicia el juego).
GP0 80-9F se devuelve al dispatcher real durante FS1 para que las
copias VRAM-VRAM no se descarten; antes de transferencias VRAM se
sincronizan registros y borrado pendiente. Se conserva el borrado
pendiente entre fragmentos de listas mientras FS1 está activo.
Esto corrige una omisión comprobada en el código, pero no confirma
que explique todos los fallos de texto ni que desaparezcan en consola.
En frontend PICA se fijan dithering=0, allow_interlace=0,
enhancement_enable=0, enhancement_no_main=0, enhancement_tex_adj=0 y
scale_hires=0. No se alteran bits de estado PS1; no se fuerza una
resolución diferente a la del juego. PICA ya no incrementaba
resolución de rasterizado ni implementaba renderer_set_interlace.
Caché de texturas en RAM y shader precompilado conservados. No hay
caché persistente en SD; no se ha demostrado ventaja en los logs.
Se conserva JIT, audio, guardia y ruta FMV.
## v0.11.3 — Frameskip 1
FS1 fijo: selecciona un salto por cada dos flips del juego, máximo uno
consecutivo. No alterna vblanks del host ni omite solo la presentación.
Utiliza el mecanismo real de gpulib/PSX3D y conserva la última imagen
dibujada mediante la textura de scanout del renderer. Los límites de
solapamiento de VRAM y los períodos sin flips conservan su protección.
El modo RGB24 queda excluido: se restablece la cadencia al entrar/salir
de dicho modo y GPUupdateLace sigue atendiendo su salida.
El log añade frameskip_stats, con flips seleccionados y palabras GP0
realmente omitidas: no todo flip marcado es necesariamente omitido.
Se conserva el reloj 35%, JIT, audio VARIABLE por defecto, perfilado,
guardia PICA y transferencia FMV de la versión anterior.
La pérdida de FPS visuales es esperada; la mejora de velocidad de
emulación todavía no ha sido medida en consola.
## v0.11.2 — medición por fases
Los dos logs de v0.11.1 terminan con guardado exitoso: Castlevania 9464
cuadros, Pepsiman 4250. En Pepsiman, intervalos de 45 a 100 s:
33.60 FPS emulados, 16.77 presentaciones/s; execute 28.74 ms, GPU 14.07 ms,
SPU 0.59 ms y present 0.19 ms por cuadro. Hay 27775 a 31482 cambios
de blend/modo por intervalo de 5 s en esa fase.
Se activa PICA_DEBUG_PHASE_TIMING del núcleo para localizar el coste.
La línea pica_phase_ms registra cmdlist, prim, texture, decode, state,
submit, readback, vertex y guard_wait (= fin de lista + espera/reinicio).
Son tiempos inclusivos (NO sumarlos); lista, readback y guardia son
mediciones directas, demás estimaciones por muestreo pseudoaleatorio 1/16.
Se conserva guardia, FMV, reloj, audio y calidad de la v0.11.1.
La instrumentación puede añadir coste; no es una optimización de FPS.
No se ha probado esta versión en consola.

## Instalar
Copiar SD/3ds/BunueloPS-PICA a /3ds/ de la tarjeta SD. Ejecutar BunueloPS-PICA
en Homebrew Launcher. No mover ni reemplazar los juegos, BIOS ni ejecutables
existentes. El programa lee /3ds/BunueloPS/games y /3ds/BunueloPS/bios,
también las rutas antiguas OldPSX si existen. No incluye juegos ni BIOS.

A inicia un juego con JIT automático si la comprobación pasa, o intérprete
si no pasa. X+A fuerza el intérprete para diagnosticar un problema con JIT.
Y alterna el modo de audio. Reloj fijo al 35%. SELECT recorre AUTO, FS0 y FS1.
L+R+START vuelve al selector.
Las tarjetas de memoria experimentales se guardan en /3ds/BunueloPS-PICA/saves;
si no existe una tarjeta experimental ni su backup, se carga como semilla la
tarjeta estable correspondiente. Nunca se escribe la tarjeta estable.
El log nuevo se escribe en /3ds/BunueloPS-PICA/bunuelo.log y el de la sesión
anterior en bunuelo-prev.log. Se persiste el arranque y checkpoints de 1, 60 y 180
cuadros. Después se retiene el diagnóstico en RAM, salvo errores explícitos,
y se vuelca al salir. Un bloqueo puede perder el log de juego sin persistir.

## Arquitectura
- PS1 GP0 y VRAM se ejecutan con gpu_pica, no con UNAI ni un blit de su framebuffer.
- VRAM emulada 1024x512 RGBA5551, atlas 1024x1024 RGBA8 y caché de texturas del núcleo.
- Presentación directa del render target con alpha sin mezclar; ruta RGB24 de
  películas sigue pasando por CPU, convertida a RGB565 y subida mediante
  GX_DisplayTransfer a textura tiled; se valida RGB24, pitch y filas.
- API pública citro3d/citro2d, sin wrappers de ABI privada ni cola asíncrona PSX3D.
- Guardia de cola en todos los splits del renderer: envío temprano a los
  8 splits o si quedan menos del 35% de palabras de comandos; espera de
  finalización mediante C3D_FrameBegin antes de seguir grabando.
- Diagnóstico: early_submits, checkpoint, primer callback RGB24 y primera
  muestra RGB24 no negra. La causa exacta de los crasheos sigue sin confirmar.
- CPU a 35% fijo (igual a 0.10.8), JIT con preflight adaptado de BunueloPS.
  AUTO FS0/FS1 (v0.11.7), SELECT permite FS0 y FS1 fijos; sin degradación de líneas/resolución.
- GPU, SPU y CD síncronos; sin cambios de hardware ni uso experimental del segundo núcleo.
- No se copia la interfaz, iconos, música, imágenes, ROMs, BIOS ni assets de PSX3D.

## Prueba en consola
1. Iniciar Castlevania, comprobar imagen, textos y audio. Jugar la misma zona
   ligera y pesada durante ~60 s cada una. Salir L+R+START.
2. Probar Pepsiman hasta entrar a gameplay; salir normalmente.
3. Probar CTR hasta cargar y jugar una pista.
4. Compartir ambos logs de cada sesión relevante y observaciones gráficas/sonoras.
   Si falla al arrancar, probar X+A y reportar cualquier excepción.
El indicador EMU mide vblanks emulados/segundo, VID cuenta presentaciones
del contenido, no FPS internos del motor del juego. El clip RGB24 y la
resolución se conservan, no equivale a una medición de fluidez subjetiva.
PICA selftest/imagecheck son comprobaciones de memoria de salida, no prueba
de que el LCD muestre correctamente. No todos los cuadros negros son fallos.
No se ha validado en consola; no afirmamos mejoras de rendimiento.

## Licencias y procedencia
- https://github.com/BreadChaser/PSX3D/tree/16778d97e2d56c500adf9f2e9838401ff5dffb3d
- core: third_party/psx3d_core. Basado en PCSX-ReARMed c8816799b50388e61cfe237fe2cdbb7d8175f20a.
- shader: native_pica/pica.v.pica, de PSX3D.
- LICENSE-PSX3D, COPYING, AUTHORS y licencias de dependencias conservadas.
- Cambios locales: diagnóstico de libretro, guardia/permisos JIT y coherencia
  de caché de BunueloPS, y adaptación del frontend con native_video.c.

## Compilar
Con devkitARM, libctru, citro3d, citro2d, picasso y 3dsxtool:
    make -f Makefile.pica DEVKITPRO=/opt/devkitpro
Se usó el toolchain disponible de BunueloPS (GCC 16.1.0). Los hashes de
libctru, citro2d y citro3d coinciden con el lock de PSX3D. No se utiliza
su cola privada; la guardia se adaptó a la API pública.
    make test
Ejecuta la suite de regresión host del núcleo estable, no una validación
del rasterizador PICA físico. El nuevo núcleo sí se compiló y enlazó para 3DS.

Prueba host de la política de cola (no ejecuta la GPU real):
    cc -std=c11 -Wall -Wextra -Werror native_pica/test_queue_guard.c -o /tmp/test_queue_guard
    /tmp/test_queue_guard

## v0.12.5: diagnóstico del núcleo
Muestreo de 1 de cada 7 frames (no siempre la misma paridad). Nuevo core_profile_ms: ejecución muestreada y no muestreada, compilación JIT, invalidación, sincronización de caché, IRQ, latencia de lectura CD (incluye CDDA) y grupos de eventos. Los tiempos se expresan por frame muestreado; las secciones pueden solaparse y no se suman. La instrumentación añade coste, no es una optimización. Se mantiene AUTO 100/75/50 de v0.12.4 y la configuración, PICA, audio y guardados.

## v0.12.6: caché de lectura CD
Único experimento: caché síncrona por archivo/base para sectores RAW de 2352 bytes; dos bloques de hasta ocho sectores (~37 KiB de datos). Una lectura aleatoria solicita sólo un sector; si la siguiente es secuencial puede anticipar ocho. Conserva la entrega por sector al CD emulado, sus tiempos, XA/CDDA y subcanales. Los formatos ISO 2048, PBP, CHD y RAW con subcanal mixto siguen su ruta anterior. Se invalida al cerrar el disco; un fallo de lectura múltiple reintenta el sector solicitado. El log cd_cache_total indica contadores acumulados hits, misses, bulk e io. El perfilador 1/7 de v0.12.5 sigue activo. La prueba sintética native_pica/test_cd_cache.c comprueba lecturas secuenciales/aleatorias, archivos/bases independientes, EOF y recuperación de error. No valida SD ni rendimiento real.

## v0.12.7: despacho de interrupciones
Único experimento: recorrer los bits activos de las interrupciones mediante ctz (ARMv6: clz) en psxevents.c, incluyendo cálculo del siguiente evento y despacho. Mantiene la instantánea original, orden ascendente, comparación de ciclos y callbacks. No elimina eventos ni altera su calendario. irq_profile reporta tiempo inclusivo de handlers y número de llamadas muestreadas; no sumar con irq ni interpretar diferencias como tiempo exclusivo si hay anidación. Se conservan caché CD, perfiles, reloj, PICA, JIT, audio y guardados de v0.12.6. Prueba host native_pica/test_irq_scan.c: comparación de 32.768 máscaras y 100.000 combinaciones aleatorias de ciclos/eventos, orden y wrap. No valida rendimiento real.

## v0.12.8: SPU con paso de tono unitario
Experimento único: ruta especializada de generación de muestras sin interpolación y paso de fase exactamente 0x10000; copia segmentos de muestras de cada bloque con fase fraccionaria constante. Mantiene las llamadas al decodificador, su orden, el índice de finalización y el estado del canal. Otras frecuencias, interpolaciones y modulación conservan el algoritmo anterior. No altera audio, frecuencia de salida, SPU IRQ, reloj, frameskip, PICA, JIT, caché CD ni guardados. spu_fast_stats muestra muestras de la ruta unitaria y muestras sin interpolación por intervalo. En host, native_pica/test_spu_unit.c compara 20.000 casos aleatorios contra el bucle anterior (salida, estado, callbacks, límites y fase). No valida rendimiento físico.

### v0.12.9 — SPU: fase Q16 combinada

Ruta sin interpolación y sin modulación para pitches constantes válidos; conserva ruta 1:1 y fallback original. Nueva métrica phase_samples. Pruebas de equivalencia de salida, fase, bloque y callbacks. Rendimiento pendiente de comprobar en Old 3DS.

### v0.12.10 — Temporizadores PS1

Conserva la ruta SPU v0.12.9. Reescribe el cálculo del siguiente contador con mínimo explícito de cuatro deltas y el reset usando un puntero directo, constantes locales y actualización equivalente de I_STAT. Conserva ciclos, orden, modo, flags e IRQ, sin alterar el layout de Rcnt ni saltar eventos. Prueba host dedicada de equivalencia. Rendimiento pendiente de medición en Old 3DS.

### v0.12.10 — actualización visual BPS

Sin cambios en el motor. El SMDH incorpora el icono BPS aportado por el usuario, convertido a PNG RGB de 48×48 con proporción original; smdhtool genera los iconos 48×48 y 24×24. El CGFX original se conserva en native_pica/assets/BPS_banner.cgfx para una futura compilación CIA (el formato 3DSX solo admite SMDH y RomFS, no banner HOME). El recurso no está validado en consola.

### v0.12.11 — memo de texturas PICA de dos vías

Conserva la identidad BPS y los cambios anteriores. Único experimento: dos entradas en cada uno de los 32 conjuntos del memo de consultas PICA, permitiendo regiones/claves en colisión; mismas comprobaciones de generación VRAM, época, clave, ventana y límites. Reemplazo preferente de entrada inválida y alternancia si ambas están vigentes. Métrica memo=hit_way0/hit_way1/miss por intervalo. No cambia decodificación, resolución, mezcla ni reloj. Rendimiento pendiente de consola.

### v0.12.12 — diagnóstico GTE en JIT

Único cambio: perfilado de operaciones COP2 emitidas por el Dynarec ARM en las mismas fronteras de registros salvados que PCNT. Cuenta operaciones en 1/7 de frames y cronometra pseudoaleatoriamente ~1/32 de esas operaciones; los frames no muestreados omiten las llamadas C usando guardas runtime. Reporta gte_profile y gte_group para RTPS, RTPT, MVMVA, NCLIP, iluminación y otros. Estimación por grupo bruta e inclusiva de coste de instrumentación y excluye transferencias COP2/ejecución software de juego; no es medición exacta de todo GTE. No cambia algoritmos, reloj, audio, PICA, caché, icono ni guardados. Requiere validar JIT en consola; no es una optimización.


### v0.12.13 — saturación exacta ARM11 en GTE

En el log v0.12.12 de Resident Evil, el tramo 45–55 s promedió 19.47 ms en execute sin muestreo, 4.80 ms GPU y 9.42 ms GTE estimado bruto (3.51 RTPT, 2.99 iluminación). Experimento único: usar SSAT #16, USAT #15 y USAT #8 para limB/limC en ARMv6 3DS, con comparación del valor original para preservar bits FLAG; no se usa Q como flag emulado. Los caminos con y sin flags conservan los límites originales. Las proyecciones asm RTPT y el resto de PICA, audio, JIT, reloj, frameskip y guardados no cambian. El perfilador permanece activo para comparación A/B. Compilación ARM y make test de escritorio superados; no valida la ejecución ARM ni la mejora en consola.


### v0.12.14 — recíprocos RTPT precalculados

En Resident Evil, comparando intervalos de 900 a 1100 operaciones RTPT por frame muestreado, v0.12.12 frente a v0.12.13: 55.06/55.82 FPS de emulación, 16.33/16.39 FPS visuales y 16.97/16.67 ms de núcleo en frames no muestreados. Costo estimado por operación RTPT: 3.39/3.00 us; iluminación: 6.32/5.45 us. Son estimaciones brutas, no escenas controladas.

Experimento único: precalcular la aproximación de recíproco original del GTE para los 32768 denominadores normalizados (128 KiB BSS). En las dos rutas ARMv6 de RTPT se sustituyen los pasos Newton-Raphson por tres lecturas de tabla, conservando normalización, multiplicación, redondeo, saturación y flags. La ruta inválida sigue saturando al mismo cociente. La tabla se inicializa antes de ejecutar el Dynarec. No cambia RTPS, fallback C, reloj, PICA, audio, frameskip ni guardados. Prueba host de las 32768 entradas y 2589824 casos de cociente (modelos previo/nuevo), integrada en make test. El coste de caché de CPU puede compensar la ganancia: pendiente medir en consola. No valida ejecución ARM.
### v0.12.15 — producto matricial GTE sin flags con ARM11

En los intervalos del último log de Resident Evil (v0.12.14) con 900–1100 RTPT por fotograma muestreado, el promedio bruto GTE fue 7,396 ms, RTPT 2,765 ms, iluminación 2,265 ms, GPU 5,041 ms; 55,58 FPS de emulación y 17,05 FPS visuales. No representan una escena controlada ni tiempos exclusivos.

Experimento único: sustituir MAC1–3 matricial en la ruta GTE flagless por multiplicaciones acumuladas ARMv6 de 16 bits (SMLALD/SMLALBB/SMLALTB), manteniendo el resultado de 32 bits y las dos escalas originales. El Dynarec selecciona flagless solo cuando no necesita los flags; la ruta con flags intacta. No cambia el reloj, el renderizado PICA, audio, estados ni frameskip. El modelo host compara 6.000.000 resultados por fila/escala con el algoritmo anterior. Compilación y enlace ARM11 verificados; la mejora y la ejecución del código ARM en consola requieren una prueba real. Compare el mismo escenario de Resident Evil y compruebe gráficos y controles en Dino Crisis. Se conservan los recursos del banner y jingle para CIA futura; 3DSX no reproduce ese jingle.

### v0.12.16 — primera matriz de iluminación GTE con productos dobles

Log Resident Evil Director's Cut, misma configuración de reloj 35 y PICA AUTO. 900–1100 RTPT/frame muestreado y auto_level=2 (objetivo 50% dibujo), 7 intervalos v0.12.14 frente a 5 v0.12.15: FPS emulación 54,32/53,74; visuales 13,92/13,37; execute no muestreado 17,255/17,519 ms; GTE bruto 7,602/7,843 ms; iluminación 2,380/2,546 ms (448/447 operaciones por frame muestreado); GPU 4,683/4,646 ms; IRQ 5,148/4,972 ms; SPU 1,503/1,449 ms. No son escenas controladas ni tiempos exclusivos. No se ha demostrado mejora de v0.12.15; el log concluye con guardado correcto.

Experimento único: optimizar el primer producto matriz-vector de runColor1 (NCS/NCT/NCCS/NCCT/NCDS/NCDT) usando SMULBB/SMLALD, con y sin flags, manteniendo suma de 64 bits, escala y saturación/FLAG posteriores originales. No se cambia la segunda matriz, audio, PICA, reloj o frameskip. El modelo compara 6.000.000 resultados adicionales por fila/escala, y el binario ARM contiene las instrucciones esperadas. make test pasa en PC, compilación ARM correcta. Pendiente validar en consola y medir con escena y nivel comparables.

### v0.12.17 — omitir flags MAC cuando el desbordamiento es imposible

Log Resident Evil, 900–1100 RTPT por frame muestreado, auto_level=2 (50% dibujo), 5 intervalos v0.12.15 frente a 7 v0.12.16: FPS emulación 53,736/55,600; visuales 13,366/13,721; execute no muestreado 17,519/16,481 ms; GTE bruto 7,843/7,810 ms; iluminación 2,546/2,152 ms (447,365/434,592 operaciones/frame); RTPT 2,789/3,080 ms; GPU 4,646/4,497 ms; IRQ 4,972/4,662 ms. Misma configuración, no escenas controladas; el guardado final del log fue correcto.

Experimento único: la ruta ARM con flags de gteMAC123f detecta si las tres traslaciones CV están estrictamente entre -0x7f000000 y +0x7f000000. El margen hasta los límites signed 44-bit supera 2^36; tres productos signed16 no pueden sumar más de 3*2^30 en magnitud. Por tanto, en ese caso las comprobaciones de overflow intermedio no pueden activar flags y se usa la rutina MAC exacta v0.12.15. Para CV cercanos a los límites se ejecuta sin cambios la ruta original. Saturaciones, demás flags, PICA, audio, frameskip y reloj conservados. El modelo host verifica 976529 casos admitidos y 29303 derivados a la ruta original (incluye extremos), además de los modelos previos de resultados MAC e iluminación. Compilación ARM11 y make test de escritorio correctos; no hay medición todavía en consola.

### v0.12.18 — NCLIP con productos cruzados empaquetados

Resident Evil, 900–1100 RTPT/frame muestreado, auto_level=2 (50% dibujo), 7 intervalos v0.12.16 frente a 6 v0.12.17: FPS emulación 55,600/54,863; FPS visuales 13,721/13,857; execute no muestreado 16,481/17,083 ms; GTE bruto 7,810/7,945 ms; iluminación 2,152/2,189 ms; RTPT 3,080/3,120 ms; NCLIP 1,351/1,356 ms; GPU 4,497/4,707 ms; IRQ 4,662/4,847 ms. El log termina con guardado correcto. Misma configuración, no escenas controladas; no confirma una mejora general de v0.12.17.

Experimento único: NCLIP (determinante de orientación de tres vértices): acumulación de productos cruzados signed16 mediante SMLSLDX en la variante con flags (64 bits), y SMLSDX en la variante sin flags (módulo 2^32). Conserva MAC0 y flags de desbordamiento positivo/negativo, sin cambiar geometría, reloj, PICA, audio, frameskip ni guardados. La variante genérica de otras plataformas queda intacta. El modelo host compara 1.531.441 triángulos incluyendo 28.599 desbordamientos positivos y 28.408 negativos; se verifica que las instrucciones esperadas están en el ELF ARM11. Compilación ARM y make test correctos; pendiente verificar ejecución ARM, imagen y rendimiento en consola.

### v0.12.19 — especialización de iluminación triple SF=1

Resident Evil, 900–1100 RTPT/frame muestreado y auto_level=2 (50% dibujo), 6 intervalos v0.12.17 frente a 6 v0.12.18: FPS emulación 54,863/55,510; visuales 13,857/13,795; execute no muestreado 17,083/16,760 ms; GTE bruto 7,945/7,699 ms; iluminación 2,189/2,121 ms; RTPT 3,120/3,057 ms; NCLIP 1,356/1,295 ms (981/975 llamadas por frame muestreado aproximadamente); GPU 4,707/4,636 ms; IRQ 4,847/4,799 ms. Guardado final correcto. No son escenas controladas y no hay mejora visual demostrada.

Experimento único: para NCCT, NCDT y NCT, especializar los handlers ARM11 del modo SF=1 con LM=0 o LM=1 mediante flatten. Los parámetros constantes evitan instrucciones de control y saltos redundantes, se conserva runColor1, la ruta SF=0 y todos los flags y saturaciones existentes. No se cambia el reloj, PICA, frameskip, audio ni guardados. Se verifican los símbolos especializados en el ELF; el 3DSX crece 11.504 bytes, posible coste de I-cache. El modelo de escritorio ejecuta las funciones C genéricas y especializadas, comparando todos los registros CP2 en 600.000 casos por cada modo de flags (1.200.000 comparaciones). La prueba no ejecuta el código ARM. Compilación ARM y make test correctos; pendiente rendimiento y compatibilidad en consola. El perfil actual agrupa iluminación, no identifica qué proporción usa estos opcodes.

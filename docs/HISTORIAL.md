# BunueloPS v0.10.8 (compatibilidad) — Old Nintendo 3DS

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


Actualización incremental sobre v0.9.15. Selector simplificado: los ajustes
técnicos quedan fijos con el perfil DINAM probado. Se conservan controles,
guardados y los mecanismos de diagnóstico. Las rutas experimentales siguen
en el código fuente y pruebas, pero ya no se activan desde el menú de usuario.

## Diferir reportes a SD (v0.10.8)
- 0.10.7 físico: Pepsiman 2 underruns en ~62 s y Castlevania 3 en
  ~165 s; 0.10.6 respectivamente 11 en ~49 s y 16 en ~74 s.
  No son escenas controladas idénticas. Escritura explícita de
  reportes 0.10.7: 20–72 ms en Pepsiman y hasta 305 ms en Castlevania.
- Buffer stdio de 256 KiB; no hay fflush explícito por reporte durante
  el juego. Se conserva la muestra cada 5 s en memoria. El arranque,
  los errores del núcleo y el regreso al menú mantienen flush.
  Si la capacidad se llena, stdio puede escribir durante la partida.
  Un cierre abrupto puede perder los reportes pendientes (hasta 256 KiB).
- log_stats mide la preparación del reporte anterior, incluyendo
  cualquier escritura implícita. log_exit_flush_ms mide el flush al
  salir. No cambia audio, reloj, frameskip, calidad, GPU ni PICA.
- La mejora de FPS de esta versión no se ha demostrado en consola.
  Ver VERIFICACION-v0.10.8.txt.

## Escrituras a SD (v0.10.7)
- Pepsiman confirmado jugable en 0.10.6; PICA sigue desactivado.
- Los logs de Castlevania 0.10.5 y 0.10.6 presentan incrementos
  periódicos de underruns cada cinco segundos, coincidiendo con
  los reportes. No se ha demostrado causalidad.
- Buffer de 16 KiB para el log durante el juego y un fflush explícito
  por reporte; los errores del núcleo, arranque y cierre conservan
  el vaciado inmediato. Si el buffer se llena, stdio puede escribir antes.
- log_stats informa el coste del reporte y flush anteriores en ms.
  En un cierre abrupto pueden perderse registros pendientes de hasta 5 s.
  No se modifica audio, reloj, GPU, calidad ni frameskip.
  Ver VERIFICACION-v0.10.7.txt.

## Aislamiento de regresión (v0.10.6)
- Los logs físicos de 0.10.5 (Pepsiman y Castlevania) muestran
  PICA raster selftest exact=1, PICA sprite selftest exact=0 y cero
  operaciones de ambos tipos. Pepsiman no alcanza el menú según el usuario.
- No se inicializa PICA raster ni se instalan sus callbacks. La
  presentación permanece CPU. El código PICA se conserva para pruebas.
- Reloj 35%, frameskip automático, calidad adaptativa, audio VARIABLE,
  resolución nativa, JIT, guardados y controles permanecen intactos.
  No se afirma que PICA sea la causa ni que el bloqueo esté corregido.
- Ver VERIFICACION-v0.10.6.txt.

## PICA sprites indexados (v0.10.5)
- Primera ruta experimental PICA para sprites raw de 4/8 bits y quads
  que UNAI ya simplifica a sprites. Limitada a 128x128, área >=256,
  sin mezcla, máscara, iluminación, entrelazado, ventana o solapamiento
  con textura/CLUT. Otros polígonos continúan en UNAI.
- Decodifica la CLUT y carga una textura RGB5A1 de 128x128. Caché de una
  textura, comparación exacta de texels y dimensiones. Verifica el
  readback antes de modificar VRAM; conserva transparencia y STP.
- Autoprueba independiente de sprites, reutilización e invalidación.
  Si falla o tres operaciones superan 2x el tiempo de decodificación CPU
  (no representa un benchmark justo), desactiva esa ruta.
- Los logs físicos de v0.10.4 confirman la autoprueba de rectángulos
  exacta en ambos juegos, pero cero operaciones elegibles. Pepsiman y
  Castlevania tienen carga importante de polígonos 4bpp; no se promete
  acelerar esos polígonos con esta prueba de sprites.
- Conserva perfil, audio, video CPU, JIT y controles. Carpeta games vacía.
  Ver VERIFICACION-v0.10.5.txt.

## PICA raster (v0.10.4)
- Primera etapa de backend híbrido, únicamente BunueloPS-JIT. PICA
  rasteriza rectángulos opacos GP0 60/61, sin máscara ni entrelazado,
  con recorte exacto, en lotes de hasta 32 y área total >=4096 píxeles
  dentro de una región 256x256. El renderer UNAI mantiene todas las
  demás primitivas (polígonos, sprites texturizados, blending, etc.).
- Destino offscreen RGB5A1; inversión R/B y transferencia a memoria
  lineal; prueba de 65536 píxeles asimétricos para determinar orientación.
  Si la prueba falla, se conserva UNAI síncrono.
- Cada lote de prueba se coteja píxel a píxel con una referencia CPU
  antes de escribir en VRAM. Si no coincide, se cancela la ruta y
  UNAI procesa el lote sin modificación previa de VRAM.
- Si tres lotes resultan lentos respecto al llenado CPU de referencia
  (umbral 2x, incluye coste de verificar y copiar), desactiva PICA
  por el resto de la sesión del juego. Esto es una prueba conservadora
  de viabilidad, NO un benchmark de aceleración neta.
- Mantiene salida de video CPU (PICA requested=0 active=0 corresponde
  a la presentación anterior, no al backend nuevo). Ver en log
  PICA raster selftest y PICA raster enabled/attempts/accepted/rejected.
- No incluye juegos; games permanece vacía. Se conserva JIT, reloj,
  configuración de audio y controles.
  Ver VERIFICACION-v0.10.4.txt.

## Corrección de regresión DUAL (v0.10.3)
- GPU UNAI síncrona en ambas compilaciones. JIT permanece activo
  en BunueloPS-JIT. Se conserva código y pruebas de async GPU, pero
  no se compila en esta distribución. PICA permanece desactivado.
- El reloj virtual 35%, frameskip automático, calidad adaptativa,
  audio VARIABLE y resolución nativa quedan iguales a v0.10.1.
- El ZIP contiene la carpeta games vacía; los programas de prueba
  se pueden generar con make test desde los fuentes. No hay borrado
  automático de juegos existentes en la tarjeta SD.
- La corrección de textos y la recuperación de rendimiento requieren
  verificación en consola. Véase VERIFICACION-v0.10.3.txt.

## DUAL experimental (v0.10.2)
- BunueloPS-JIT: GPU UNAI asíncrona, hilo de render en núcleo 1 de Old3DS
  (sin fallback al núcleo principal si el hilo no se puede crear).
  La CPU PS1/JIT, SPU, CD y salida de pantalla permanecen en núcleo 0.
  Se solicita cuota APT 35% para el núcleo de sistema durante la aplicación.
  No se llama a restaurar cuota 0, que falló en la v0.10.1.
- BunueloPS (sin JIT) conserva GPU síncrona como alternativa de arranque.
  Para comparar rendimiento, conservar JIT v0.10.1 y usar misma escena.
- GPU:DUAL en la pantalla inferior y gpu_thread_active=1 en log confirman
  el modo; gpu_worker batches>0 verifica que el trabajador ejecutó comandos.
  Si no hay hilo, GPU vuelve a síncrono automáticamente.
- Barreras de sincronización antes de cambiar calidad, caché y leer los
  contadores; no fuerzan flip pendiente. Se desactiva el perfilador de
  primitivas asociado a frames al usar modo asíncrono.
- No modifica reloj PS1 35%, frameskip, resolución, audio ni PICA.
  Ver VERIFICACION-v0.10.2.txt.

## TURBO experimental (v0.10.1)
- Base incremental v0.10.0. Reloj PS1 explícito 35% (antes 45%);
  puede alterar el ritmo interno y causar bloqueos. Volver a v0.10.0
  si la experiencia empeora, o a v0.9.15 si hay regresiones previas.
- Solicitar frameskip GPU sólo cuando la carga suavizada supera 110%
  del presupuesto de cuadro; dejar de solicitarlo por debajo de 90%.
  Antes se utilizaba 92%/80%. La decisión final sigue en el núcleo.
- Diagnóstico temporal core1_probe: solicitar 35% del tiempo de CPU
  del núcleo de sistema, ejecutar un trabajo sintético limitado en
  paralelo y restaurar el límite anterior. No activa GPU/SPU/CD
  asíncronos. Puede añadir hasta aproximadamente un segundo al primer
  arranque de un juego por sesión. No requiere permisos elevados.
- Audio VARIABLE, resolución nativa, PICA=0, skipline=0, JIT y controles
  se conservan. Ver VERIFICACION-v0.10.1.txt.

## TURBO experimental (v0.10.0)
- Reloj PS1 explícito 45% (auto=175 multiplicador, aprox. 57%).
  Puede alterar temporización interna y compatibilidad.
- Frameskip GPU automático según presión, intervalo máximo configurado
  en 1. El núcleo decide cuándo se permite omitir; se registra el número
  de primitivas efectivamente descartadas (skipped_primitives).
- Audio VARIABLE: límite inferior 25% en lugar de 45%; TONO no cambia.
  Menos riesgo de vaciar el buffer en velocidades muy bajas, pero tono
  más grave cuando baja la velocidad. No se promete audio sin cortes.
- Se conservan JIT, calidad adaptativa, resolución nativa, PICA=0,
  skipline=0, controles y guardados. Si hay regresión volver a v0.9.15.
  Véase VERIFICACION-v0.10.0.txt.

## Texturas 4bpp sin iluminación (v0.9.15)
- Cambio único: driver opaque raw 4bpp (0x20) con lectura directa de byte
  y selección de nibble. Mantiene el muestreo UV, ventana de textura,
  CLUT, transparencia de color cero y bit STP. No se cambian otras rutas.
- Evidencia física Pepsiman Q2 320x240, 12 intervalos 45..101 s:
  GPU=21,097 ms, raw 4bpp=14,516 ms estimados por fotograma; el perfil
  incluye geometría y agrupa variantes de mezcla/máscara, por lo que
  aún no se conoce cuánto es elegible para este cambio.
- Sin cambios de audio, reloj, resolución, PICA ni skipline.
  Véase VERIFICACION-v0.9.15.txt.

## Diagnóstico de formatos de textura (v0.9.14)
- Cambio único: desglosar polígonos texturizados por profundidad 4/8/16bpp
  y ruta raw, flat, flat con dithering, Gouraud, Gouraud con dithering o
  quad simplificado a sprite. Se registra gpu_texture con comandos/muestras/ms
  estimados; se utiliza el mismo temporizador y muestreo ya existentes.
- Evidencia física Pepsiman v0.9.13, 33 intervalos Q2 a 320x240:
  22,72 FPS de emulación, 11,32 imágenes/s, GPU 23,076 ms, flat_tex
  estimado 16,645 ms. Falta determinar la profundidad y el driver.
- No se modifica audio, reloj, calidad, resolución, PICA ni el renderizado.
  Esta versión es de medición, no promete mejorar FPS.
  Véase VERIFICACION-v0.9.14.txt.

## Relleno opaco de polígonos (v0.9.13)
- Único cambio funcional: escritura de dos píxeles por palabra de 32 bits,
  en bloques de ocho píxeles, sólo en polígonos UNAI sin textura, sin Gouraud,
  sin mezcla y sin comprobación de máscara. Se conserva la escritura del bit
  de máscara y el tratamiento de extremos de tramo.
- En CTR PAL, v0.9.12, 13 ventanas Q2 de 512x240: 10,618 ms de GPU por
  fotograma; 5,780 ms estimados para polígonos sin textura (no todos cumplen
  los criterios). La mejora en consola aún no se ha comprobado.
- Sin cambios de audio, calidad, resolución, reloj, PICA ni salto de líneas.
  Véase VERIFICACION-v0.9.13.txt.

## Paletas preiluminadas para semitransparencia (v0.9.12)
- Único cambio funcional: extender el camino exacto de paletas de polígonos
  texturizados 4/8bpp a modos de mezcla 1, 2 y 3 (antes sólo 0 y opaco).
  Se conserva la mezcla original, máscara STP, transparencia y todos
  los filtros de elegibilidad; no cambia iluminación Gouraud variable.
- Evidencia física: en el tramo Q2 pesado de v0.9.11, Gouraud texturizado
  sigue siendo dominante (17.488 ms estimados), pese a tasa de aciertos
  de paleta ~96%. Falta medir cuántos polígonos usan los nuevos modos.
- Sin salto de líneas, cambios de resolución, reloj, audio ni PICA.
  Véase VERIFICACION-v0.9.12.txt.

## Caché de paletas ampliada (v0.9.11)
- Base v0.9.9, sin salto de líneas. La v0.9.10 queda como experimento:
  el usuario reportó líneas y glitches a pesar de mayor rendimiento.
- Único cambio funcional respecto de v0.9.9: caché de paletas del perfil
  normal de 32 a 128 entradas. Se conserva la comparación completa de
  CLUT antes de reutilizarla, clave, invalidación y caminos de fallback.
  No cambia el número de entradas de sprite ni modos explícitos de prueba.
- Evidencia v0.9.9 en el tramo Q2 de ~28 FPS: 41055 hits y 9236 misses,
  cero invalidaciones. Algunos misses pueden corresponder a colisiones
  o primeras apariciones; aún no se conoce el beneficio real.
- Comparar v0.9.11 con v0.9.9 (ambas skipline=0), no v0.9.10.
  Véase VERIFICACION-v0.9.11.txt para protocolo y limitaciones.

## Perfil de primitivas UNAI (v0.9.9)
- Único cambio funcional: diagnóstico de tiempo por familia de comandos
  GP0 en UNAI. Mantiene muestreo de fotogramas cada 7 de v0.9.8 y toma
  aproximadamente 1 de cada 16 comandos elegibles mediante xorshift.
- Nuevo registro por intervalo: gpu_primitive sampled_frames=N y cada
  familia como comandos/muestras/ms_estimados_por_frame. -1 indica que
  hubo comandos pero ninguna muestra cronometrada.
- La estimación es media temporal por comando muestreado multiplicada
  por comandos de esa categoría y dividida por fotogramas muestreados.
  No mide directamente transferencias VRAM de gpulib ni toda la gestión
  GPU; no sumar este desglose a gpu_cmd o execute. Puede añadir carga.
- Sin cambiar rasterizado, resolución, reloj, calidad, SPU, audio ni PICA.
  Véase VERIFICACION-v0.9.9.txt para evidencia, pruebas y protocolo.

## Muestreo del perfilador (v0.9.8)
- Único cambio funcional: muestrear cada 7 fotogramas en vez de cada 8,
  alternando la paridad de los índices muestreados. No garantiza eliminar
  todos los sesgos periódicos y aumenta la frecuencia de muestreo.
- No se modifican calidad, reloj, GPU, SPU, audio, resolución ni PICA.
- Comparar v0.9.7 y v0.9.8 en la misma escena, BIOS, JIT y modo de audio.
  Verificar quality_stats, profile_ms, interval_ms, audio_stats y FPS.
  No sumar los componentes de profile_ms a execute; son parte de execute.
- Véase VERIFICACION-v0.9.8.txt para el protocolo y las pruebas.

## Presentación con márgenes retenidos (v0.9.7)
- Se inicializan los bordes negros de cada página física de framebuffer
  una sola vez por sesión válida. Los siguientes cuadros copian la región
  completa de imagen y no reescriben las 80 columnas de margen.
- La región central ocupa 153600 bytes de los 192000 del framebuffer RGB565.
  Se sincroniza únicamente esa región después de la primera escritura
  completa de cada página. Si falla la sincronización parcial se intenta
  la completa; si falla la completa se invalidan las páginas conocidas.
- La caché de dos páginas se reinicia en el inicio/fin de juego, fallos
  de presentación PICA y notificaciones APT (incluyendo suspensión/retorno).
  Se conserva el método stateless para otros consumidores.
- El log surface_flush full/partial mide sincronizaciones por intervalo.
  La prueba física gpu_stress.exe v0.9.6 alcanza 53.4–53.6 FPS, con 2.63–2.64
  ms de blit por iteración. La ganancia real sigue pendiente de medición.

## Transferencia de video (v0.9.6)
- RGB565 256x240 y 320x240 alineado a 32 bits: lecturas de dos píxeles
  contiguos por palabra, transposición por bloques de 2x8, escritura
  empaquetada y duplicación exacta de columnas en 256->320.
- Sin reducción de resolución, filtros ni cambios de color. Se conservan
  las rutas previas para entradas a 16 bits, pitches impares y otros tamaños
  o formatos. El menú de v0.9.5 sigue intacto.
- Diagnóstico automático: blit_stats paired/other cuenta las presentaciones
  atendidas por ambas rutas desde el último intervalo.
- Las pruebas físicas de v0.9.5 confirman perfil fijo, BIOS real y JIT.
  La ejecución adjunta es breve (1482 frames), por lo que no valida zonas
  complejas. El benchmark de copia en Linux x86-64 no predice por sí solo
  rendimiento en ARM11; falta medirlo en consola.

## Configuración automática (v0.9.5)
- JIT en BunueloPS-JIT si supera la verificación; INT automático si no.
  BunueloPS normal permanece como aplicación de respaldo.
- BIOS automática / arranque directo, UNAI actual, reloj auto, SPU rápido,
  DINAM Q0/Q1/Q2, salto 0, HD RAW y presentación CPU.
- PAL (32 paletas, caché de sprites desactivada) y división RAP fijas.
- Audio activo, VARIABLE por defecto. Y alterna VARIABLE y TONO únicamente
  en el selector, ya que el audio bajo carga sigue siendo un tema pendiente.
- Cruceta ARR/ABA selecciona; A inicia; START cierra. En juego, los controles
  no cambian, L+R+START guarda y vuelve al selector.
- Los logs se generan automáticamente. Las secciones de versiones anteriores
  describen su evolución técnica, no controles activos en esta versión.

## Rasterizado: división exacta acelerada (v0.9.4)
- DIV RAP (predeterminado) sustituye divisiones enteras del rasterizador
  actual UNAI con denominador positivo de 2 a 511 por una multiplicación
  de 32 x 32 bits, desplazamiento y corrección exacta del resto.
  La tabla de recíprocos ocupa 2 KiB. La división por 1 retorna el numerador.
  Los restantes denominadores conservan la división original.
  No cambia coordenadas, UV, interpolación ni precisión; no es el antiguo
  modo aproximado GPU_UNAI_USE_INT_DIV_MULTINV.
- En v0.9.4 se permitía alternar DIV RAP/NOR y la caché para experimentar.
  En v0.9.5 se fijan RAP y PAL; los controles L2/R2 en juego no cambian.
  El log registra gpu_exact_div=1.
- En ambos registros físicos v0.9.3 suministrados se usó PAL, no OFF.
  Los 43–45 FPS en la escena compleja con ~293 sprites/frame y >100
  Gouraud/frame indican que la carga restante sigue en el núcleo.
  No se asume que las divisiones sean el cuello de botella completo.

## Render Cache v0.9.3
- Caché de texturas/sprites indexados de 4/8bpp decodificados a 16 bits.
  Elegibles: sprites sin iluminación, transparencia semitransparente,
  máscaras, salto de líneas ni ventana de textura con envoltura; ancho
  8..32, alto 4..32, área al menos 64 píxeles. Los texels transparentes
  de valor cero se conservan y no escriben el destino.
- Primer uso de una clave: rasterizador normal. Al repetirla se
  decodifica y se guarda la región. Antes de cualquier reutilización
  se comparan los bytes de la textura y de su CLUT con la VRAM actual;
  una diferencia invalida y recalcula. La clave incluye dirección de
  textura, CLUT, dimensiones, profundidad y fase de nibble. Se evita
  todo solapamiento con la región de destino, accesos fuera de los
  límites y ventanas no admitidas. Los demás comandos usan el
  rasterizador normal.
- Caché de paletas iluminadas: reutiliza los resultados de v0.9.1 para
  polígonos elegibles y la ruta existente de sprites ARM con modulación
  de 5 bits. Clave separada por precisión, dirección, tamaño e iluminación;
  validación por bytes de CLUT antes de reutilizar. También se recuerdan
  resultados no aptos por transparencia. No se reutiliza un framebuffer
  terminado ni se guardan resultados que dependan del píxel de destino.
- Históricamente se podía cambiar PAL > OFF > S16 > S32 > S64. Desde v0.9.5 se fija PAL.
  PAL (por defecto): 32 entradas de paleta, sin llamadas a la caché de sprites.
  OFF: sin reutilización de ninguna caché (se conservan las rutas de v0.9.1).
  S16/S32/S64: modo experimental con sprites y paletas, 16/32/64 entradas
  de sprites y hasta 32 de paletas. Se limpia al cambiar de juego o valor.
  Reserva estática igual a v0.9.2 (~259 KiB).
- Diagnóstico cada 5s: cache_stats con sprite_hit/miss/invalid/bypass y
  palette_hit/miss/invalid/reject. Miss cuenta intentos sin entrada
  reutilizable, invalid indica cambios de contenido en una clave igual,
  bypass significa ruta no apta. Los conteos de comandos y tiempo de
  GPU existentes se mantienen. La caché no es persistente en SD, porque
  estos datos de video dependen del estado dinámico de cada partida.
- Las pruebas A/B históricas usaron BunueloPS-JIT, DINAM, CPU, salto 0, audio SI.
  Los modos S16/S32/S64 permanecen sólo en el código/pruebas. La v0.9.2 obtuvo ~34% de aciertos de sprites
  y ~84% de paletas en los dos logs de Castlevania; aumentar 32 a 64 no
  mostró ventajas claras. La ganancia de PAL necesita validación física.
  No se reduce la resolución para este cambio.

## Optimización del rasterizador (v0.9.1)
- La salida CPU mantiene el muestreo normal 320x240 (vista 4:3), en todos
  los niveles. No se usa blit_psx_half durante el juego.
- Paletas CLUT de 4/8 bits: precálculo de iluminación plana por triángulo
  grande cuando no hay dithering, máscaras ni modo de mezcla distinto
  de opaco o modo 0. La ruta se evita si la paleta puede solaparse con
  el destino o si un texel visible se convertiría en cero transparente.
  Se restaura el puntero CLUT al finalizar el triángulo; la VRAM no se
  altera fuera del dibujo normal. Disponible también en FLUIDO.
- Las texturas de color 808080 exacto y sin dithering evitan el cálculo
  de iluminación redundante.
- DINAM Q0: calidad base; Q1: iluminación rápida y sin dithering; Q2:
  además sustituye la interpolación Gouraud de polígonos texturizados
  por el promedio RGB de sus vértices. Es una aproximación, puede cambiar
  gradientes y sombras. No omite primitivas, líneas ni cuadros, y
  conserva sus texturas, UV, geometría y resolución de salida.
- La adaptación mantiene los umbrales con histéresis de v0.9.0
  (97%/108% de presupuesto al degradar, 72% al recuperar).
- En versiones anteriores B permitía alternar perfiles. Desde v0.9.5
  DINAM es el único perfil del selector.
- El registro raster_stats muestra conteos por intervalo de polígonos
  texturizados planos/Gouraud, sprites, polígonos sin textura/rectángulos,
  cambios de sombreado, paletas optimizadas/rechazadas y otros comandos.
  No es un conteo de píxeles ni desglose de tiempo por primitiva.
- Medición previa: Castlevania v0.9.0 en Q2 registró 27.8-29 FPS en estas
  ventanas (220-230 s) con GPU 19.54-21.43 ms y blit ~2.05 ms.
  CTR registró 31.0 FPS EMU y 15.5 VID a 35 s, GPU 31.92 ms muestreados.
  Ambos logs reportan BIOS real y JIT. No hay comparación controlada
  física de v0.9.1; los resultados nativos no predicen FPS del ARM11.

## Cambios conservados de versiones anteriores
- FLUIDO/LIMPIO/TURBO usan audio VARIABLE para adaptar el consumo a las
  muestras producidas por el núcleo. Puede sonar grave cuando caen los FPS;
  el modo TONO mantiene frecuencia nominal mediante expansión temporal,
  a costa de CPU. FIJO sigue disponible.
- Históricamente B conservaba la salida CPU/PICA seleccionada.
  Desde v0.9.5 la salida CPU y HD RAW quedan fijas en el selector.
  La prueba con una línea de 512 píxeles no uniformes verifica que el
  escalador normal 512→320 usa ambos extremos y no escribe fuera del
  destino. No valida todos los modos, offsets ni interlazados comerciales.
- La deuda de temporización se limita a cuatro periodos (antes uno).
  Puede recuperar picos breves, no aumenta la capacidad de cómputo.
- PICA inv de 0.8.0 ya no existe desde 0.8.1: se usan TILE y DMA, ambas en
  Y=0, con autoprueba de salida. Bordes azules temporales y la línea
  PICA first draw OK (submitted) ayudan a diagnosticar; la línea por sí
  sola no significa que se vea en el LCD.
- Nuevo muestreo del núcleo en 1 de cada 8 frames: profile_ms registra
  execute, gpu_cmd (procesamiento de comandos/VRAM), spu_mix (do_samples),
  vout (conversión PS1), jit_cache (sincronización de la caché JIT) y
  other (residuo, incluye CPU y otros trabajos no medidos). Las cifras
  están en ms por frame muestreado; no son una medición exhaustiva ni
  separan perfectamente todos los subsistemas. El muestreo añade cierto
  coste. No altera la semántica de emulación ni los permisos JIT.

## Novedades
- Dos aplicaciones 3DSX independientes: BunueloPS (intérprete) y BunueloPS-JIT
  (experimental), ambas con el mismo selector, BIOS, juegos y tarjetas.
- Blit RGB565 especializado para 256x240 y 320x240, agrupa ocho filas y reutiliza píxeles duplicados en escalado 256→320. Para otras geometrías conserva los bloques de cuatro filas: empaqueta dos píxeles por escritura de 32 bits y evita un búfer intermedio. Conserva la ruta anterior para datos no alineados.
- Se reserva la caché JIT estática de BSS, alineada a 4096 bytes y con rango de salto comprobado. Ambas consultas deben retornar éxito, reportar el mismo estado (código o privado) y cubrir cada dirección. La consulta local debe confirmar RW y la consulta explícita del propio proceso debe confirmar RWX. También se registran las direcciones y tamaños de ambas consultas y el progreso de las dos funciones de prueba. Si la verificación falla, se mantiene INT.
- Sincronización de caché por proceso y registro separado de D-cache, I-cache y ejecución de cada prueba. Si la SVC de datos falla durante la prueba, se vuelve al intérprete (código -8). Durante ejecución, un fallo de la operación por proceso usa sincronización completa sin pasar direcciones virtuales a la SVC global.
- EMU y VID son tasas de los últimos ~1 s: frames de emulación y actualizaciones enviadas al framebuffer (no conteo de contenido único ni medición física de pantalla). El log registra también el promedio acumulado cada 5 s.
- Temporización con deuda limitada a cuatro fotogramas: no se intenta recuperar toda la pérdida cuando una escena lenta termina.
- Audio: ring FIFO de 16384 frames PCM estéreo, ocho bloques NDSP de 1024 frames, precarga de 6144 frames (~139 ms a 44.1 kHz). La cola agrega bloques pequeños, no bloquea la CPU, y registra desbordamientos y cortes.
- Audio TONO (perfiles EQUI/CALIDAD): salida NDSP nominal (44.100 Hz en los títulos probados), expansión temporal de muestras existentes usando ventanas solapadas de 512 frames, saltos de 256 y búsqueda de similitud. Ajusta consumo de fuente entre 45% y 106%; reduce el efecto grave pero puede introducir repeticiones/artefactos sonoros y consumir CPU. No garantiza audio continuo ante caídas extremas. Se conservan FIJO (nominal sin expansión) y VARIABLE (antiguo ajuste de frecuencia).
- AUTO usa solo una media móvil del trabajo por fotograma (92%/80% del presupuesto); la cola de audio por sí sola ya no solicita saltos. Funciona con audio apagado. En modo GPU el máximo sigue siendo dos saltos consecutivos; PRES no salta comandos GPU.
- GPU líneas ALT opcional: omite líneas de rasterizado usando la opción del núcleo. Reduce calidad gráfica, puede producir artefactos; activado solamente en TURBO. Se conserva el renderizado normal.
- FLUIDO, LIMPIO y TURBO desactivan reverberación e interpolación SPU y usan audio VARIABLE (sin SOLA); TURBO usa iluminación rápida UNAI constante; DINAM la activa adaptativamente. Puede reducir calidad sonora y gráfica o bajar el tono si cae la velocidad. EQUI y CALIDAD recuperan los efectos completos.
- El log interval_ms separa tiempo de núcleo (incluye callbacks de audio internos), blit, presentación, audio_pump, trabajo total, sleep y presión por ventana.
- Conversión de video reutiliza mapas de escalado mientras geometría y pitch no cambian.
- Conserva los botones L2/R2 grandes y L+R+START para guardar y volver al menú.
- La variante JIT intenta verificar firmware Luma (versión principal >=10),
  memoria de heap disponible, permisos RWX en su propia caché BSS y
  ejecución de dos funciones ARM triviales. Si una verificación devuelve
  error, utiliza intérprete. No modifica firmware ni instala parches.
- JIT es experimental: aunque supere las verificaciones, puede bloquearse,
  provocar errores o no funcionar en hardware. El fallback no puede recuperar
  una excepción de CPU o un cuelgue. No es necesario actualizar firmware para
  usar la variante normal. Probar primero los demos antes de un juego.
  La pantalla inferior muestra CPU:JIT o CPU:INT; el nombre de la aplicación
  no implica que el JIT esté efectivamente activo.
- En caso de bloqueo usa el método normal de salida/reinicio de tu consola
  y vuelve a la variante normal. Conserva una copia de tus tarjetas de memoria.
  Ambas variantes escriben el mismo log; guarda una copia después de cada prueba.

## Instalar sin perder lo anterior
1. Apaga la 3DS y copia la carpeta `3ds` que está dentro de `SD` a la raíz
   de la tarjeta SD. No borres la carpeta `/3ds/OldPSX`.
2. Abre BunueloPS en Homebrew Launcher. Para probar JIT, abre BunueloPS-JIT como aplicación independiente; no es necesario duplicar juegos ni BIOS.
3. Los juegos que ya están en `/3ds/OldPSX/games` aparecen marcados con *
   y conservan su ruta de guardado anterior. Si el mismo nombre está en
   ambas carpetas, aparece la copia nueva. Los juegos nuevos se pueden
   colocar en `/3ds/BunueloPS/games`.
4. Selecciona tu CUE (con su BIN en la misma carpeta) y pulsa A.
   No se incluye ninguna BIOS comercial ni imágenes de juegos comerciales.
5. Los demos originales `demo.cue` (rectángulo rojo) y `motion.cue`
   (rectángulo rojo y verde alternado cada 30 VBlanks emulados) sirven
   para distinguir arranque de actualización continua de video.

## Uso del menú
- Cruceta arriba/abajo: seleccionar juego.
- A: iniciar juego.
- Y: modo de audio VARIABLE (predeterminado) o TONO. TONO puede consumir
  más CPU; si el audio se vuelve grave, comparar en el mismo escenario.
- START: salir del homebrew.
- En juego: L+R+START guarda y regresa al selector.

Las opciones de CPU, GPU, reloj, BIOS, resolución, caché, división, salto,
PICA y perfiles ya no se modifican manualmente. Los logs permiten evaluar
rendimiento sin intervención del usuario. EMU son iteraciones emuladas,
VID son presentaciones y FUENTE las imágenes nuevas recibidas del núcleo;
no equivalen necesariamente a la frecuencia de refresco físico.
No se garantizan 60 FPS sostenidos. Si NDSP no se inicializa, el emulador
continúa sin audio y muestra ERROR. No se incluye firmware DSP.

## BIOS
La detección preliminar busca candidatos por tamaño y encabezado, no garantiza
que la imagen sea auténtica ni correcta. La selección real es del núcleo:
la pantalla en juego y el log muestran HLE o REAL. Si tienes una BIOS obtenida
de tu propia PS1, coloca el archivo (por ejemplo scph5501.bin NTSC-U o
scph5502.bin PAL) en `/3ds/BunueloPS/bios`. Si el directorio nuevo no tiene
candidatos y el viejo sí, se usa `/3ds/OldPSX/bios`. La BIOS real puede
mejorar compatibilidad, pero no garantiza mejora de FPS.

## Controles en juego
| 3DS | PS1 |
|---|---|
| Cruceta/Circle Pad | Cruceta digital |
| B/A/Y/X | cruz/círculo/cuadrado/triángulo |
| L/R | L1/R1 |
| Pantalla táctil: cuadrado inferior izquierdo | L2 |
| Pantalla táctil: cuadrado inferior derecho | R2 |
| START/SELECT | START/SELECT |
| L+R+START | Guardar y volver al selector |
Los dos objetivos táctiles miden 112x112 px, con espacio libre entre ellos.
La pantalla inferior muestra los cuadros y el estado de emulación.

## Diagnóstico
Si un título se atasca o queda en negro, espera unos 30-60 segundos si puedes
y vuelve al menú con L+R+START. Envía `/3ds/BunueloPS/bunuelo.log`. El archivo registra
inicio y retorno de retro_init, retro_load_game y primera retro_run, BIOS,
contador de frames, PC y ciclos del procesador, tiempos de carga y por frame, frecuencia, formato y
dimensiones de video, cantidad de imágenes recibidas y rechazadas y muestra
de píxeles iluminados. El archivo `bunuelo-prev.log` conserva la ejecución
anterior para comparar. Si no responde al combo de salida, las líneas
previas al bloqueo ya se envían al archivo con fflush.
El programa no implementa recuperación de un bloqueo interno del núcleo.

## Compilar
En Linux/MSYS2 con devkitPro, devkitARM, libctru, 3ds-tools, make y Python 3:
```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
make
```
Resultado: `build/BunueloPS.3dsx`. Para la variante experimental: `make jit` (resultado en `build-jit/BunueloPS-JIT.3dsx`). El núcleo completo está incluido.
Pruebas nativas Linux (sin SDK de 3DS): `make test`.

## Cambios técnicos
- Caché JIT estática de aproximadamente 4 MiB, alineada a página y dentro del rango de saltos ARMv6; jamás se pasa a free(). Se abre un handle del propio proceso con svcGetProcessId/svcOpenProcess y se usa svcControlProcessMemory, conservando una alternativa de duplicación. No requiere cambios de firmware. Se valida la intersección de regiones de svcQueryMemory y svcQueryProcessMemory; se exige permiso RWX explícito de la segunda consulta y RW en la primera. Referencia: https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/svc.h.
- Build normal: ARMv6K e intérprete MIPS. Build experimental: recompilador dinámico ARM32 (ari64), cuando la verificación de memoria ejecutable lo permite.
- Conversión de video con offsets de escalado precalculados y bucles
  separados por formato de píxel; RGB565 se copia por bloques 8x8.
- Ring PCM y búferes NDSP estéreo no bloqueantes; descarta exceso de audio sólo al desbordarse la cola, no detiene
  la emulación. Se conserva la emulación SPU incluso con salida desactivada.
- Rutas históricas de renderizado, BIOS y reloj conservadas en código;
  el selector aplica exclusivamente el perfil automático de v0.9.5.
- No se han implementado CIA, guardados rápidos o cambio de disco.
- Se puede cambiar de juego desde el menú sin cerrar el homebrew.
- Diagnósticos de sólo lectura en el núcleo; no requiere permisos elevados.
- No se pierde el selector, guardados de memoria, controles, geometría 4:3
  ni el demo original de v0.1.0.

## Verificación de v0.9.7

- Véase VERIFICACION-v0.9.7.txt para las pruebas y los datos físicos de referencia.

## Verificación histórica de v0.9.6

- Véase VERIFICACION-v0.9.6.txt para la verificación del blit por pares.

## Verificación histórica de v0.9.5

- Véase VERIFICACION-v0.9.5.txt para la prueba del perfil fijo y compilaciones.

## Verificación histórica de v0.9.4

- Véase VERIFICACION-v0.9.4.txt para pruebas aritméticas y gráficas.

## Verificación histórica de v0.9.3

- Verificación de la ruta PAL frente a OFF: véase VERIFICACION-v0.9.3.txt.
- Verificación histórica de v0.9.2:

- Pruebas nativas de caché activada/desactivada con texturas sintéticas
  4/8bpp y 16/32/64 entradas; hashes de la secuencia y framebuffer final
  idénticos, con cambios de texturas/CLUT y solapamientos.
- Para ambos formatos: 636 reutilizaciones de sprite, 274 misses, 272
  invalidaciones y 182 bypass en cada ejecución sintética registrada.
- No se ha ejecutado la v0.9.2 en consola física.

Verificación previa conservada (v0.9.1):
Compilación ARM normal/JIT y make test nativo completados. En los demos
originales gpu_stress y gpu_stress8 se validó la ruta de CLUT con la salida
final comparada píxel por píxel contra la misma ejecución sin la
optimización; cada caso registró 91 usos y 91 rechazos por transparencia.
Se comprobaron 35 simplificaciones Gouraud durante las transiciones Q2
del demo de 4bpp. Se conservan los tests de geometría, audio, JIT y blit.
No se ha probado la nueva versión en hardware real.

Resultados anteriores conservados:
Ambas variantes compilaron para ARM con devkitARM GCC 16.1.0. Se ejecutaron
las pruebas nativas de PCM, SOLA, permisos y alcance JIT, 132 casos de blit, 7 modos de textura Morton con comparación exacta
píxel por píxel y demos HLE con carga/descarga repetida. También se prueba la
combinación GPU actual, ALT, GPU y efectos rápidos, y PRES sin salto del núcleo. El demo de 512x240 verifica salida RAW de 512 y reducción a 320, conservando los dos colores. La prueba de línea no uniforme verifica ambos bordes y todos los índices de muestreo. Se prueban los límites de deuda de cuatro fotogramas. El perfilador fue enlazado en ARM; las mediciones físicas están pendientes. No se ha ejecutado esta
versión en consola física, incluida la ruta PICA; la presentación GPU y su autoprueba solo fueron compiladas y enlazadas para ARM. El enlazador conserva la advertencia previa de
pila ejecutable en el objeto del núcleo; no se ha validado su impacto.

## Licencia
GPL-2.0-or-later. Núcleo PCSX-ReARMed (commit
e18c57469424764a191275868fa292da5899cb42, con cambios de diagnóstico, limpieza de estado, configuración 3DS y preflight de JIT). Se incluyen código
completo y las licencias originales de terceros. Véase COPYING.
https://github.com/libretro/pcsx_rearmed
https://github.com/devkitPro/libctru
https://docs.libretro.com/library/pcsx_rearmed/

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

### v0.12.14 — recursos del banner con jingle
Se añaden el WAV original, adaptación PCM16 estéreo a 22050 Hz, el empaquetador reproducible CBMD/CWAV y el banner resultante sin modificar el motor ni el 3DSX. Preparado para una futura edición CIA; pendiente prueba de HOME.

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

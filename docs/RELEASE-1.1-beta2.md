# BunueloPS 1.1 beta 2
Base beta 1 — Title ID 000400000F5B5000 y versión CIA 1027.
La CIA/3DSX mantienen el núcleo PlayStation, PICA, JIT, HOME, cards, estados,
configuración de frameskip, banner y jingle de beta 1.

## Selector
Se indexan una vez los seis directorios tradicionales de carátulas por visita
al selector (máximo 2048 entradas; fallback al buscador previo si falta memoria
o supera el límite). Se preserva coincidencia exacta y normalizada, así como
PNG/JPEG/BIN y portada embebida PBP. Una caché LRU de 24 portadas y búsquedas
negativas evita reabrir imágenes recientemente visitadas. Máximo de píxeles
de carátulas en caché: 24 × 32 KiB = 768 KiB. El índice, la caché y el fondo
rotado se liberan al entrar al juego. Fondo rotado preparado una vez; se evitan
divisiones por píxel innecesarias y se recortan rectángulos antes de dibujar.
Mantener pulsada una dirección permite recorrer el carrusel; L/R saltan cinco.
Se conserva la animación de nueve pasos y el selector estereoscópico.
Aún se decodifican imágenes nuevas en el hilo del menú, de manera síncrona;
no se garantiza que una imagen grande o una SD lenta no causen pausas.

## Audio
Nuevo modo AUTO, seleccionado inicialmente y al cargar un archivo de
configuración versión 1 con modo VARIABLE (era el valor predeterminado).
TONO, FIJO y VARIABLE siguen disponibles manualmente. Una vez guardada
la configuración v2 se conserva el modo elegido. AUTO usa la frecuencia
nominal del DSP y solapamiento de PCM para adaptar la duración sin bajar
deliberadamente la frecuencia de reproducción: razón 0,25–1,06. Por
debajo de 25% de velocidad de emulación, no se garantiza continuidad.
Entrada progresiva de 64 muestras tras iniciar/rellenar. Bombeo anticipado
si la cola tiene menos de dos bloques. Nuevo dato stretch_ms_per_block
en audio_stats: coste promedio de procesamiento de 1024 muestras de salida,
incluyendo llamadas que ocurren dentro del núcleo.
Puede oírse repetición/distorsión al ir muy lento. No acelera la emulación ni
corrige automáticamente ruido del SPU (p.ej. Mortal Kombat Trilogy).

## Validación en PC
- Selector: 64 carátulas BIN, ida y vuelta, seis exploraciones de directorios
  en total; retención de portada reciente y pruebas estéreo/guardas.
- Configuración: migración del formato v1 y conservación de elección v2.
- Prueba PCM sintética: tonos a 100%, 50%, 25%, conservación de duración,
  canales e insuficiencia de muestras.
- Simulación NDSP con audio.c real y consumo ideal a 44,1 kHz: 60, 58, 55,
  45, 34, 23, 17, 15 y regreso a 60 FPS equivalentes de emulación,
  diez segundos por escalón, sin underruns ni muestras descartadas.
  No representa el DSP real ni cargas de CPU/SD. No confundir con FPS visuales.
- Compilación 3DSX/CIA y validación estructural.
- Hardware: pendiente.

## Lista de partidas beta 1 (reporte del usuario)
Fuente: https://docs.google.com/spreadsheets/d/1a4spGl04Ifa7b6z-9ViKsW8Kles3BkYQWuWRbdsg8Oo/edit
| Juego | FPS visuales | Audio | Gráficos | Clasificación |
|---|---|---|---|---|
| Dino Crisis | 24–30, cinemáticas lentas | Grave en escenas exigentes | Bien | Inestable |
| Resident Evil 2 | 13–30 | Grave en escenas exigentes | Bien | Inestable |
| Resident Evil 3 Nemesis | 11–30 | Grave en escenas exigentes | Baúl congela juego e interfaz ausente | Injugable |
| Crash Team Racing | 7–20 | Lento | Bien | Inestable |
| Pepsiman | 15 | Lento | Bien | Injugable |
| Silent Hill | 11–23 | Grave en escenas exigentes | Bien | Inestable |
| Mortal Kombat Trilogy | 60 | Ruido en menús | Bien | Estable |
| Tomb Raider | 30 | Bien | Bien | PERFECTO |
Todos AUTO frameskip; guardado reportado funcional en todos. Hoja sin cambios.

## Prueba prioritaria
Sobreinstalar CIA o sustituir 3DSX; respaldar saves/config.ini.
Probar selector con 3D apagado y encendido, mantener D-Pad y recorrer carátulas.
En Dino Crisis y RE2 seleccionar Audio AUTO; comparar misma escena de beta 1.
Verificar Tomb Raider y MKT para evitar regresiones. Revisar baúl RE3 sin
prometer corrección. Si se congela, enviar bunuelo.log y volcado Luma si aparece.

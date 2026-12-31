# BunueloPS 1.0.1 — corrección CIA / HOME / banner

## Diagnóstico
El usuario reportó ErrDisp genérico, proceso menu, ID 0004003000008f02. En particular reportó fallo cuando se pulsa HOME durante el juego y ausencia del banner. No contamos con el volcado completo ni el código Result. No se puede atribuir unívocamente el fallo a la lista de SVC o a la deserialización del banner.

### CIA
- Se retiraron 0x92 y 0x94 de SystemCallAccess del RSF: son extensiones de Luma, no permisos de llamadas estándar. El código JIT de la 1.0 no se modifica y mantiene la comprobación del CFW. Se comprobó el bitmap real de SVC en ambas listas de capacidades ARM11 del NCCH. No se puede confirmar que el JIT del CIA funcione hasta probarlo.
- Se mantiene el Title ID 000400000F5B5000; versión de título 1025 (1.0.1). Sobreinstalación posible, no eliminar guardados ni otros títulos.
- Ninguna modificación de reloj, frameskip o rendimiento del núcleo.

### HOME
- El hook APT de la partida se registra después de inicializar Citro3D/audio. Libctru invoca los hooks en orden inverso de registro. Antes de ceder GSP, termina el frame abierto si existe, espera GPU, limpia la cola de audio y detiene el envío de muestras.
- No se destruyen recursos GPU/DSP dentro del hook, ni se manipula el renderer antes de que aptMainLoop termine el proceso de reactivación.
- Después de volver de HOME, se invalida únicamente el estado de renderizado PICA (no VRAM PS1), se fuerza una presentación al siguiente frame, se reinicia el audio si no estaba pausado y se restablecen entrada y temporización. Se conserva la pausa del usuario y se guarda la tarjeta si hay cambios. Se retira el hook antes de liberar recursos.
- Logs: APT HOME suspend / restore notification / resumed. Pendiente de comprobar tanto 3DSX como CIA en consola.

### Banner
- Se reemplazó el generador BNR manual por el formato de bannertool (cabecera CBMD 0x88, LZ11 real, alineación 16 del CWAV y PCM16 estéreo). Se usaron las rutinas CBMD/CWAV/LZ11 de https://github.com/carstene1ns/3ds-bannertool y un pequeño adaptador de entrada CGFX + PCM. Se conserva íntegramente el CGFX del usuario, 16.760 bytes; contiene marcadores CMDL y CANM. No se sustituye por PNG ni se elimina su animación.
- Audio: WAV derivado de BPS_jingle.wav, estéreo 22050 Hz, 2,16 s, sin loop. El verificador independiente recupera exactamente el CGFX y ambas pistas PCM del WAV convertido. El CIA contiene exactamente el BNR resultante.
- Aún no está demostrada la compatibilidad del propio CGFX con el renderer HOME. Si no aparece, solicitar captura y comprobar si el recurso tiene una escena/cámara compatible con banner de 3DS. No inventar que se reproduce.

## Cómo probar
1. Respaldar /3ds/BunueloPS, especialmente saves y config.ini.
2. Instalar CIA 1.0.1 mediante FBI sobre BunueloPS (verificar Title ID). Si HOME se cae al arrancar la consola, no borrar datos de otras apps; usar 3DSX y eliminar exclusivamente el título de BunueloPS desde FBI cuando sea posible.
3. Seleccionar icono y esperar el banner animado/sonido. Abrir el juego, pulsar HOME, esperar 5–10 segundos y reanudar; repetir dos veces. Probar también cerrar la aplicación desde HOME y verificar guardados.
4. Repetir con el 3DSX. Si un fallo persiste, indicar si ocurre al enfocar icono, al arrancar, al pulsar HOME o al reanudar y adjuntar ErrDisp completo (Result code) y log si existe.

Fuentes técnicas: https://github.com/devkitPro/libctru/blob/master/libctru/source/services/apt.c (apt hook/orden, transición), https://github.com/devkitPro/citro3d/blob/master/source/base.c (hook GSP), https://www.3dbrew.org/wiki/CBMD (formato), https://github.com/carstene1ns/3ds-bannertool (rutinas BNR), código local packaging/verify_cia.py y native_pica/assets/build_banner.py.

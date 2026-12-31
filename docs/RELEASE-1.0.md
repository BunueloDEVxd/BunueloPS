# BunueloPS 1.0 — prueba de cierre desde HOME
Mismo identificador 000400000F5B5000 y versión interna 1025 (1.0.1), sin incremento.
Se conserva el núcleo, configuración de rendimiento, banner del modelo original y jingle.
Cambios: al suspender mediante HOME se guarda la tarjeta, se detiene NDSP y se drena el GPU antes de entregar los recursos al sistema. Si HOME cancela la aplicación suspendida, se evita enviar más comandos GPU/DSP o descargar el plugin mientras no se dispone de ellos. El cierre normal al selector conserva su limpieza. Si el cierre de sistema ocurre desde el selector tampoco se espera VBlank en gfxExit; libctru gestiona el cierre de aplicación. Se registran hitos de suspensión, guardado y cierre en bunuelo.log.
Compilación 3DSX y CIA: correcta. make test en PC: correcto. Verificación estructural CIA: correcta. No se ha probado todavía en hardware físico.
## Prueba
1. Guarda copia de /3ds/BunueloPS/saves y config.ini.
2. Sobreinstala CIA/BunueloPS.cia mediante FBI.
3. Inicia juego, guarda dentro del juego, pulsa HOME y reanuda. Repite y elige cerrar desde HOME. Prueba también desde el selector.
4. Si se bloquea, comparte bunuelo.log y especifica si se cerró durante una partida o desde el selector.

# BunueloPS 1.0 — modelo original del usuario

El GLB BPS_banneranimatedglb.glb aporta la geometría real, 36 vértices,
18 triángulos, 36 UVs, 5 huesos de skin y 15 canales de animación (2,542 s).
No se reconstruye la geometría. Los datos originales de todos los accessors
se preservan byte a byte en el GLB preparado. En CGFX se comprobó la presencia
exacta de posiciones, normales, UV y pesos; los índices de hueso se ajustan
al formato CGFX. El convertidor representa las rotaciones en curvas Euler,
por lo que la interpolación puede diferir ligeramente entre claves.
Se sustituye el JPEG embebido por el WebP original decodificado sin pérdidas
adicionales a PNG y se utiliza RGB8 (256x256). Se añade al nodo raíz una
transformación estática de escala/rotación/posición para encuadrar toda la
animación en la cámara del menú HOME. Se preserva el CWAV anterior byte a byte.
El archivo BPS.blend usa formato Blender 5.0; Blender 4.3.2 no lo abre.
La malla, textura y animación se importaron y visualizaron desde el GLB.
No se ha probado el renderer CGFX del HOME en una consola física.

## Regenerar
Python 3.12+, numpy, scipy, Pillow, gltflib:
1. python prepare_user_banner.py
2. python pycgfx/main.py BPS_banner_exact.glb BPS_banner.cgfx
3. python replace_banner_model.py (requiere BPS_banner.bin anterior con CWAV)
4. python build_banner.py --verify-only

Se conserva pycgfx (https://github.com/skyfloogle/pycgfx, MIT), con el ajuste
RGB8 para textura RGB sin alpha. Los archivos en banner_user_model son los
originales aportados por el usuario. El antiguo modelo reconstruido solo se
conserva como referencia histórica, no forma parte de la CIA.

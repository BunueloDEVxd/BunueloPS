# Actualizar y publicar BunueloPS en GitHub
No crear otro repositorio. Usar el repositorio existente y conservar la rama main.

Desde PowerShell, en una carpeta nueva:
```powershell
git clone https://github.com/BunueloDEVxd/BunueloPS.git
cd BunueloPS
git status
```

Extraer el ZIP de actualización GitHub sobre esta carpeta conservando las rutas.
Revisar los cambios antes de publicar:
```powershell
git status
git diff --stat
git add .
git diff --cached --stat
git commit -m "Release BunueloPS 1.1"
git push origin main
```

No subir juegos, BIOS, saves, archivos privados, directorios build ni debug.
El ZIP de actualización contiene el QR de v1.1. Si se requiere regenerarlo:
```powershell
py -m pip install "qrcode[pil]"
py tools/generar_qr.py --repo BunueloDEVxd/BunueloPS --tag v1.1
```

En GitHub ir a Releases > Draft a new release, crear tag v1.1 con target main,
título BunueloPS 1.1. Adjuntar BunueloPS.cia, BunueloPS.3dsx y el ZIP de SD
de la release. Los binarios están fuera del repo (en assets de la Release).
Usar las notas RELEASE-1.1.md, marcar como latest, no prerelease y publicar.
No reemplazar ni borrar v1.0.
Verificar sin iniciar sesión la descarga:
https://github.com/BunueloDEVxd/BunueloPS/releases/download/v1.1/BunueloPS.cia
El QR únicamente funcionará después de publicar ese asset con nombre exacto.

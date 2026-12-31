# Publicar BunueloPS en GitHub

Instala Git, GitHub CLI (gh) y Python en tu PC. Abre PowerShell en la carpeta extraída. Verifica que no haya BIOS, juegos, claves, guardados ni logs privados.

1. Verifica el cierre en la consola antes de publicar como estable. El paquete es candidato.
2. Autentícate y crea el repositorio público (si ya existe, no ejecutes gh repo create).
   
   ```powershell
   gh auth login
   git init -b main
   git add .
   git add -f third_party
   git commit -m "BunueloPS 1.0"
   gh repo create BunueloPS --public --source=. --remote=origin --push
   ```

3. Genera el QR sustituyendo TU_USUARIO por tu usuario real. El QR contiene la URL binaria de la CIA, no un ZIP ni una página HTML.

   ```powershell
   py -m pip install "qrcode[pil]"
   py tools/generar_qr.py --repo TU_USUARIO/BunueloPS
   git add README.md docs/qr.png
   git commit -m "Agregar descarga CIA y QR"
   git push
   ```

4. Publica los binarios de la carpeta release (esta carpeta está excluida de Git). Si v1.0 ya existe, revisa sus activos antes de sustituirlos; no se sobrescriben automáticamente.

   ```powershell
   gh release create v1.0 release/BunueloPS.cia release/BunueloPS.3dsx release/BunueloPS-v1.0-HOME.zip docs/qr.png --target main --title "BunueloPS 1.0" --notes-file docs/RELEASE-1.0.md
   ```

5. En incógnito, comprueba que la URL de descarga funcione sin iniciar sesión. En FBI, Remote Install > Scan QR Code. Si el cliente de la consola no negocia HTTPS o sigue la redirección de GitHub, utiliza el método por SD. No hay QR funcional hasta que la CIA esté publicada.

Referencias:
- https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository
- https://cli.github.com/manual/gh_repo_create
- https://cli.github.com/manual/gh_release_create
- https://github.com/Steveice10/FBI

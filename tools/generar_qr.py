"""Generate QR for direct public GitHub release download."""
import argparse,re
from pathlib import Path
import qrcode
p=argparse.ArgumentParser()
p.add_argument("--repo",required=True,help="GitHub OWNER/REPO")
args=p.parse_args()
if not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+",args.repo):
 p.error("Use OWNER/REPO, without URL or spaces")
root=Path(__file__).resolve().parents[1]
url=f"https://github.com/{args.repo}/releases/download/v1.0/BunueloPS.cia"
qr=qrcode.QRCode(error_correction=qrcode.constants.ERROR_CORRECT_M,box_size=9,border=4)
qr.add_data(url);qr.make(fit=True);qr.make_image(fill_color="black",back_color="white").save(root/"docs/qr.png")
readme=root/"README.md";s=readme.read_text(encoding="utf8")
block=f"<!-- DOWNLOAD_START -->\n[Descargar CIA]({url}) | [Todas las descargas](https://github.com/{args.repo}/releases/tag/v1.0)\n\n![QR para FBI](docs/qr.png)\n\nEn FBI: Remote Install → Scan QR Code. Requiere conexión Wi-Fi.\n<!-- DOWNLOAD_END -->"
s2,n=re.subn(r"<!-- DOWNLOAD_START -->.*?<!-- DOWNLOAD_END -->",lambda _:block,s,flags=re.S)
if n!=1:raise RuntimeError("README sin bloque de descarga único")
readme.write_text(s2,encoding="utf8");print(url);print("QR: docs/qr.png (la URL debe ser pública y existir)")

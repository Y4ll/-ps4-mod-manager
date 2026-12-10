#!/usr/bin/env python3
"""CI: baja los mods que vienen comprimidos (zip/rar/7z), extrae el .sprx/.prx y lo sube a la release
'mods-cache' de ESTE repo para que la PS4 lo descargue directo. Modifica catalog.json solo en el workspace de CI."""
import json, os, subprocess, tempfile, pathlib, urllib.request, shutil
root = pathlib.Path(__file__).resolve().parents[2]
repo = os.environ["GITHUB_REPOSITORY"]
cat = json.load(open(root / "catalog.json", encoding="utf-8"))
subprocess.run(["gh", "release", "create", "mods-cache", "--prerelease", "--title", "Mods cache",
                "--notes", "Archivos extraidos automaticamente por el CI"], capture_output=True)
done = {}
for g in cat["juegos"]:
    for rd in g["regiones"].values():
        for m in rd["mods"]:
            src = m.get("archive_url")
            if not src or m.get("url"):
                continue
            if src not in done:
                done[src] = None
                try:
                    tmp = pathlib.Path(tempfile.mkdtemp())
                    arc = tmp / "a.bin"
                    if "mediafire.com/file" in src:
                        import re
                        html = urllib.request.urlopen(urllib.request.Request(src, headers={"User-Agent": "Mozilla/5.0"}), timeout=30).read().decode("utf-8", "ignore")
                        direct = re.search(r'https://download[^"\']+mediafire\.com[^"\']+', html)
                        if not direct: raise RuntimeError("mediafire sin enlace directo")
                        src_dl = direct.group(0)
                    else:
                        src_dl = src
                    urllib.request.urlretrieve(src_dl, arc)
                    out = tmp / "x"; out.mkdir()
                    subprocess.run(["7z", "x", "-y", f"-o{out}", str(arc)], check=True, capture_output=True)
                    files = [p for p in out.rglob("*") if p.suffix.lower() in (".sprx", ".prx")]
                    if not files: raise RuntimeError("sin .sprx/.prx dentro")
                    f = max(files, key=lambda p: p.stat().st_size)
                    name = f"{m['id'].rsplit('_', 1)[0]}{f.suffix.lower()}" if False else f"{g['id']}_{m['nombre'].split()[0].lower()}{f.suffix.lower()}"
                    shutil.copy(f, tmp / name)
                    subprocess.run(["gh", "release", "upload", "mods-cache", str(tmp / name), "--clobber"], check=True, capture_output=True)
                    done[src] = name
                except Exception as e:
                    print("aviso: no pude procesar", src, e)
            if done[src]:
                m["url"] = f"https://github.com/{repo}/releases/download/mods-cache/{done[src]}"
                m["archivo"] = done[src]
json.dump(cat, open(root / "catalog.json", "w", encoding="utf-8"), ensure_ascii=False)
print("archivos extraidos:", sum(1 for v in done.values() if v), "de", len(done))

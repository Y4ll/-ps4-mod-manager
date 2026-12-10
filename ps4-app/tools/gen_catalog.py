#!/usr/bin/env python3
"""Genera PS4ModManager/catalog_data.h a partir de catalog.json (solo ASCII)."""
import json, sys, unicodedata, pathlib, os, re, urllib.request
root = pathlib.Path(__file__).resolve().parents[2]
cat = json.load(open(root / "catalog.json", encoding="utf-8"))

def a(s, n=None):
    s = unicodedata.normalize("NFKD", s or "").encode("ascii", "ignore").decode()
    s = s.replace("\\", "/").replace('"', "'").replace("\n", " ").strip()
    return s[:n] if n else s

_cache = {}
def resolve(m, cusa):
    """Si la fuente es una pagina de release de GitHub, busca el asset directo (se ejecuta en CI con internet)."""
    if m.get("url"):
        return m["url"], m["archivo"]
    mt = re.match(r"https://github\.com/([^/]+)/([^/]+)/releases/tag/([^/?#]+)", m.get("fuente", ""))
    if not mt:
        return "", m["archivo"]
    o, r, tag = mt.groups()
    if (o, r, tag) not in _cache:
        try:
            req = urllib.request.Request(f"https://api.github.com/repos/{o}/{r}/releases/tags/{tag}",
                headers={"User-Agent": "ps4mm", **({"Authorization": "Bearer " + os.environ["GITHUB_TOKEN"]} if os.environ.get("GITHUB_TOKEN") else {})})
            _cache[(o, r, tag)] = json.load(urllib.request.urlopen(req, timeout=20)).get("assets", [])
        except Exception as e:
            print("aviso: no pude consultar", o, r, tag, e); _cache[(o, r, tag)] = []
    assets = [x for x in _cache[(o, r, tag)] if x["name"].lower().endswith((".pkg", ".sprx", ".prx"))]
    hit = [x for x in assets if cusa and cusa in x["name"]] or (assets if len(assets) == 1 else [])
    if hit:
        return hit[0]["browser_download_url"], hit[0]["name"]
    return "", m["archivo"]

out = ['// AUTO-GENERADO por tools/gen_catalog.py -- no editar a mano',
       '#pragma once',
       'struct Mod { const char *name, *ver, *type, *cusa, *activate, *desc, *url, *file; };',
       'struct Game { const char *name; const char *region; const char *cusa; int first; int count; };']
mods, games = [], []
for g in cat["juegos"]:
    for reg, rd in g["regiones"].items():
        first = len(mods)
        for m in rd["mods"]:
            m = dict(m); m["url"], m["archivo"] = resolve(m, m.get("plugin_cusa") or rd["cusa"])
            if not m["url"]: print("omitido (sin descarga automatica):", m["nombre"], reg); continue
            mods.append('  {"%s","%s","%s","%s","%s","%s","%s","%s"},' % (
                a(m["nombre"]), a(m["version"]), a(m["tipo"]), a(m.get("plugin_cusa") or rd["cusa"]),
                a(m.get("activar_con")), a(m["descripcion"], 230), a(m["url"]), a(m["archivo"])))
        if len(mods) > first:
            games.append('  {"%s","%s","%s",%d,%d},' % (a(g["nombre"]), reg, a(rd["cusa"]), first, len(mods) - first))
out += ['static const Mod MODS[] = {'] + mods + ['};', 'static const Game GAMES[] = {'] + games + ['};',
        'static const int N_GAMES = %d;' % len(games)]
dst = root / "ps4-app" / "PS4ModManager" / "catalog_data.h"
dst.write_text("\n".join(out) + "\n")
print("mods con descarga automatica:", sum(1 for x in mods if not x.split('","')[6]==''), "de", len(mods))
print("OK:", len(games), "juegos/regiones,", len(mods), "mods ->", dst)

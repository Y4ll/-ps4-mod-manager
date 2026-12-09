#!/usr/bin/env python3
"""Genera PS4ModManager/catalog_data.h a partir de catalog.json (solo ASCII)."""
import json, sys, unicodedata, pathlib
root = pathlib.Path(__file__).resolve().parents[2]
cat = json.load(open(root / "catalog.json", encoding="utf-8"))

def a(s, n=None):
    s = unicodedata.normalize("NFKD", s or "").encode("ascii", "ignore").decode()
    s = s.replace("\\", "/").replace('"', "'").replace("\n", " ").strip()
    return s[:n] if n else s

out = ['// AUTO-GENERADO por tools/gen_catalog.py -- no editar a mano',
       '#pragma once',
       'struct Mod { const char *name, *ver, *type, *cusa, *activate, *desc, *url, *file; };',
       'struct Game { const char *name; const char *region; const char *cusa; int first; int count; };']
mods, games = [], []
for g in cat["juegos"]:
    for reg, rd in g["regiones"].items():
        first = len(mods)
        for m in rd["mods"]:
            mods.append('  {"%s","%s","%s","%s","%s","%s","%s","%s"},' % (
                a(m["nombre"]), a(m["version"]), a(m["tipo"]), a(m.get("plugin_cusa") or rd["cusa"]),
                a(m.get("activar_con")), a(m["descripcion"], 230), a(m["url"]), a(m["archivo"])))
        if len(mods) > first:
            games.append('  {"%s","%s","%s",%d,%d},' % (a(g["nombre"]), reg, a(rd["cusa"]), first, len(mods) - first))
out += ['static const Mod MODS[] = {'] + mods + ['};', 'static const Game GAMES[] = {'] + games + ['};',
        'static const int N_GAMES = %d;' % len(games)]
dst = root / "ps4-app" / "PS4ModManager" / "catalog_data.h"
dst.write_text("\n".join(out) + "\n")
print("OK:", len(games), "juegos/regiones,", len(mods), "mods ->", dst)

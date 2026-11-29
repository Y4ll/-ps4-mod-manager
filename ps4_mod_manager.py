#!/usr/bin/env python3
"""
PS4 Mod Manager — GoldenHEN Edition v2.0
Gestor universal de mods para PS4 jailbreak
Soporta multiples juegos, regiones (USA/EUR/JPN) y tipos SPRX/PRX/PKG
"""

import tkinter as tk
from tkinter import ttk, messagebox, simpledialog, filedialog
import json, os, threading, ftplib, requests, io, shutil, webbrowser
from pathlib import Path

# ─── Rutas ────────────────────────────────────────────────────────────────────
CONFIG_PATH  = Path("config.json")
CATALOG_PATH = Path("catalog.json")
DOWNLOADS    = Path("downloads")
DOWNLOADS.mkdir(exist_ok=True)

DEFAULT_CONFIG = {
    "ps4_ip":      "192.168.1.100",
    "ftp_port":    1337,
    "plugins_dir": "/data/GoldHEN/plugins/",
    "plugins_ini": "/data/GoldHEN/plugins.ini",
    "pkg_dir":     "/usb0/"
}

# ─── Paleta ───────────────────────────────────────────────────────────────────
C = {
    "bg":      "#0a0a18",
    "panel":   "#11112a",
    "card":    "#181835",
    "accent":  "#1c1c42",
    "red":     "#e94560",
    "green":   "#00d4aa",
    "yellow":  "#f5c518",
    "blue":    "#4a9eff",
    "purple":  "#9b59b6",
    "text":    "#eaeaea",
    "sub":     "#6a6a8a",
    "border":  "#252550",
    "usa":     "#3a6ea8",
    "eur":     "#1a7a4a",
    "jpn":     "#a83a3a",
}
TIPO_COLOR = {"sprx": "#1a5a9a", "prx": "#1a4a8a", "pkg": "#7a4a00"}


class PS4ModManager:
    def __init__(self, root):
        self.root = root
        self.root.title("PS4 Mod Manager — GoldenHEN")
        self.root.geometry("980x620")
        self.root.configure(bg=C["bg"])
        self.root.resizable(True, True)
        self.root.minsize(800, 500)

        self.config  = self._load(CONFIG_PATH, DEFAULT_CONFIG)
        self.catalog = self._load(CATALOG_PATH, {"version": "2.0", "juegos": []})

        self.juego_actual  = None
        self.region_actual = None
        self.mod_actual    = None

        self._ttk_style()
        self._build()

    # ── JSON ──────────────────────────────────────────────────────────────────
    def _load(self, path, default):
        if path.exists():
            try:
                with open(path, encoding="utf-8") as f:
                    return json.load(f)
            except Exception:
                pass
        self._save(path, default)
        return default

    def _save(self, path, data):
        with open(path, "w", encoding="utf-8") as f:
            json.dump(data, f, indent=2, ensure_ascii=False)

    def save_catalog(self): self._save(CATALOG_PATH, self.catalog)
    def save_config(self):  self._save(CONFIG_PATH,  self.config)

    # ── Estilo TTK ────────────────────────────────────────────────────────────
    def _ttk_style(self):
        s = ttk.Style()
        s.theme_use("clam")
        s.configure("TScrollbar", background=C["accent"],
                    troughcolor=C["panel"], bordercolor=C["panel"],
                    arrowcolor=C["sub"])
        s.configure("Bar.Horizontal.TProgressbar",
                    troughcolor=C["card"], background=C["blue"],
                    bordercolor=C["card"])
        s.configure("TNotebook", background=C["panel"], borderwidth=0)
        s.configure("TNotebook.Tab", background=C["accent"], foreground=C["sub"],
                    padding=[12, 6], font=("Helvetica", 10, "bold"))
        s.map("TNotebook.Tab",
              background=[("selected", C["red"])],
              foreground=[("selected", "white")])

    # ── Layout ────────────────────────────────────────────────────────────────
    def _build(self):
        # Header
        hdr = tk.Frame(self.root, bg=C["red"], height=52)
        hdr.pack(fill="x")
        hdr.pack_propagate(False)
        tk.Label(hdr, text="🎮  PS4 Mod Manager",
                 font=("Consolas", 15, "bold"),
                 bg=C["red"], fg="white").pack(side="left", padx=16)
        tk.Label(hdr, text="GoldenHEN Edition",
                 font=("Helvetica", 9), bg=C["red"],
                 fg="#ffbbbb").pack(side="left", pady=18)
        for txt, cmd, bg in [
            ("⚙  PS4",    self.open_settings, "#c73350"),
            ("+ Juego",   self.add_game,       "#005577"),
            ("+ Mod",     self.add_mod,        "#007755"),
        ]:
            tk.Button(hdr, text=txt, command=cmd, bg=bg, fg="white",
                      relief="flat", font=("Helvetica", 10, "bold"),
                      cursor="hand2", padx=10, pady=4).pack(
                          side="right", padx=4, pady=10)

        # Cuerpo
        body = tk.Frame(self.root, bg=C["bg"])
        body.pack(fill="both", expand=True)

        # Columna izquierda: juegos
        self.left_games = tk.Frame(body, bg=C["panel"], width=160)
        self.left_games.pack(side="left", fill="y")
        self.left_games.pack_propagate(False)
        tk.Label(self.left_games, text="JUEGOS",
                 font=("Consolas", 9, "bold"),
                 bg=C["panel"], fg=C["sub"]).pack(pady=(12,4), padx=10, anchor="w")
        self.game_frame = tk.Frame(self.left_games, bg=C["panel"])
        self.game_frame.pack(fill="both", expand=True, padx=6)

        # Columna centro: mods por región
        self.center = tk.Frame(body, bg=C["bg"], width=240)
        self.center.pack(side="left", fill="y")
        self.center.pack_propagate(False)

        # Panel derecho: detalle
        self.right = tk.Frame(body, bg=C["card"])
        self.right.pack(side="left", fill="both", expand=True)

        self._render_games()
        self._render_placeholder("← Selecciona un juego")

    # ── Juegos (columna izquierda) ────────────────────────────────────────────
    def _render_games(self):
        for w in self.game_frame.winfo_children():
            w.destroy()
        juegos = self.catalog.get("juegos", [])
        if not juegos:
            tk.Label(self.game_frame, text="Sin juegos.\n+ Juego para agregar.",
                     bg=C["panel"], fg=C["sub"],
                     font=("Helvetica", 9), wraplength=140,
                     justify="center").pack(pady=20)
            return
        for j in juegos:
            selected = (self.juego_actual and self.juego_actual["id"] == j["id"])
            bg  = C["red"]    if selected else C["accent"]
            fg  = "white"     if selected else C["text"]
            tk.Button(self.game_frame,
                      text=f"{j.get('icon','🎮')}  {j['nombre']}",
                      command=lambda jj=j: self._select_game(jj),
                      bg=bg, fg=fg, relief="flat",
                      font=("Helvetica", 10, "bold" if selected else "normal"),
                      cursor="hand2", anchor="w", padx=8, pady=10,
                      wraplength=130, justify="left").pack(fill="x", pady=2)

    def _select_game(self, juego):
        self.juego_actual  = juego
        self.region_actual = None
        self.mod_actual    = None
        self._render_games()
        self._render_region_panel()
        self._render_placeholder("← Selecciona un mod")

    # ── Panel central: región + lista de mods ─────────────────────────────────
    def _render_region_panel(self):
        for w in self.center.winfo_children():
            w.destroy()
        if not self.juego_actual:
            return

        juego = self.juego_actual
        regiones = juego.get("regiones", {})
        region_colors = {"USA": C["usa"], "EUR": C["eur"], "JPN": C["jpn"]}

        # Tabs de región
        tab_row = tk.Frame(self.center, bg=C["bg"])
        tab_row.pack(fill="x", padx=6, pady=(10,0))
        tk.Label(tab_row, text="REGIÓN",
                 font=("Consolas", 8, "bold"),
                 bg=C["bg"], fg=C["sub"]).pack(anchor="w", padx=4)

        btn_row = tk.Frame(self.center, bg=C["bg"])
        btn_row.pack(fill="x", padx=6, pady=(4,8))

        first = self.region_actual or (list(regiones.keys())[0] if regiones else None)
        for reg in regiones:
            selected = (reg == first)
            clr = region_colors.get(reg, C["accent"])
            tk.Button(btn_row, text=reg,
                      command=lambda r=reg: self._select_region(r),
                      bg=clr if selected else C["accent"],
                      fg="white", relief="flat",
                      font=("Helvetica", 10, "bold"),
                      cursor="hand2", padx=10, pady=5).pack(
                          side="left", padx=(0,4))

        if first and not self.region_actual:
            self.region_actual = first

        # Lista de mods
        tk.Label(self.center, text="MODS DISPONIBLES",
                 font=("Consolas", 8, "bold"),
                 bg=C["bg"], fg=C["sub"]).pack(anchor="w", padx=10, pady=(4,2))

        lf = tk.Frame(self.center, bg=C["bg"])
        lf.pack(fill="both", expand=True, padx=6, pady=(0,6))

        self.mod_listbox = tk.Listbox(
            lf, bg=C["accent"], fg=C["text"],
            selectbackground=C["red"], selectforeground="white",
            font=("Helvetica", 11), relief="flat", bd=0,
            activestyle="none", cursor="hand2", highlightthickness=0)
        sb = ttk.Scrollbar(lf, orient="vertical", command=self.mod_listbox.yview)
        self.mod_listbox.configure(yscrollcommand=sb.set)
        self.mod_listbox.pack(side="left", fill="both", expand=True)
        sb.pack(side="right", fill="y")
        self.mod_listbox.bind("<<ListboxSelect>>", self._on_mod_select)

        self._fill_mod_list()

    def _select_region(self, region):
        self.region_actual = region
        self.mod_actual    = None
        self._render_region_panel()
        self._render_placeholder("← Selecciona un mod")

    def _fill_mod_list(self):
        if not hasattr(self, "mod_listbox"):
            return
        self.mod_listbox.delete(0, "end")
        mods = self._get_mods()
        for mod in mods:
            arch = mod.get("archivo", "")
            if mod.get("instalado"):
                icon = "✅"
            elif arch and (DOWNLOADS / arch).exists():
                icon = "📥"
            else:
                icon = "  "
            tipo = mod.get("tipo", "?").upper()
            self.mod_listbox.insert("end", f" {icon} [{tipo}] {mod['nombre']}")

    def _get_mods(self):
        if not self.juego_actual or not self.region_actual:
            return []
        reg = self.juego_actual.get("regiones", {}).get(self.region_actual, {})
        return reg.get("mods", [])

    def _on_mod_select(self, _=None):
        sel = self.mod_listbox.curselection()
        if not sel:
            return
        mods = self._get_mods()
        if sel[0] < len(mods):
            self.mod_actual = mods[sel[0]]
            self._render_detail()

    # ── Panel derecho: detalle del mod ────────────────────────────────────────
    def _render_placeholder(self, msg):
        for w in self.right.winfo_children():
            w.destroy()
        tk.Label(self.right, text=msg,
                 font=("Helvetica", 13), bg=C["card"],
                 fg=C["sub"]).pack(expand=True)

    def _render_detail(self):
        for w in self.right.winfo_children():
            w.destroy()
        mod = self.mod_actual
        if not mod:
            return

        tipo      = mod.get("tipo", "?")
        archivo   = mod.get("archivo", "")
        pkg_path  = DOWNLOADS / archivo if archivo else None
        downloaded = pkg_path.exists() if pkg_path else False
        installed  = mod.get("instalado", False)
        tipo_color = TIPO_COLOR.get(tipo, C["sub"])

        # Scroll container
        canvas = tk.Canvas(self.right, bg=C["card"], highlightthickness=0)
        scrollbar = ttk.Scrollbar(self.right, orient="vertical", command=canvas.yview)
        canvas.configure(yscrollcommand=scrollbar.set)
        scrollbar.pack(side="right", fill="y")
        canvas.pack(side="left", fill="both", expand=True)
        inner = tk.Frame(canvas, bg=C["card"])
        inner_id = canvas.create_window((0, 0), window=inner, anchor="nw")
        inner.bind("<Configure>", lambda e: canvas.configure(
            scrollregion=canvas.bbox("all")))
        canvas.bind("<Configure>", lambda e: canvas.itemconfig(
            inner_id, width=e.width))

        pad = {"padx": 20}

        # Nombre + badge tipo
        top = tk.Frame(inner, bg=C["card"])
        top.pack(fill="x", pady=(20,4), **pad)
        tk.Label(top, text=mod["nombre"],
                 font=("Consolas", 18, "bold"),
                 bg=C["card"], fg=C["text"]).pack(side="left")
        tk.Label(top, text=f" {tipo.upper()} ",
                 font=("Consolas", 10, "bold"),
                 bg=tipo_color, fg="white").pack(
                     side="left", padx=(10,0), pady=6)
        reg_col = {"USA": C["usa"], "EUR": C["eur"], "JPN": C["jpn"]}.get(
            self.region_actual, C["sub"])
        tk.Label(top, text=f" {self.region_actual} ",
                 font=("Consolas", 10, "bold"),
                 bg=reg_col, fg="white").pack(
                     side="left", padx=(6,0), pady=6)

        # Versión / GTA version / botón activar
        info = tk.Frame(inner, bg=C["card"])
        info.pack(fill="x", **pad)
        gv = mod.get("gta_version", "")
        if gv:
            tk.Label(info, text=f"🎮 {gv}",
                     font=("Helvetica", 9), bg=C["card"],
                     fg=C["blue"]).pack(side="left", padx=(0,14))
        combo = mod.get("activar_con", "")
        if combo:
            tk.Label(info, text=f"🕹 {combo}",
                     font=("Helvetica", 9, "bold"), bg=C["card"],
                     fg=C["yellow"]).pack(side="left")

        # Estado
        if installed:
            estado, col = "● INSTALADO EN PS4", C["green"]
        elif downloaded:
            estado, col = "● Descargado — pendiente de instalar", C["yellow"]
        else:
            estado, col = "○ Sin descargar", C["sub"]
        tk.Label(inner, text=estado,
                 font=("Helvetica", 10, "bold"),
                 bg=C["card"], fg=col).pack(anchor="w", pady=(8,2), **pad)

        # Descripción
        desc = mod.get("descripcion", "")
        if desc:
            tk.Label(inner, text=desc,
                     font=("Helvetica", 10), bg=C["card"], fg=C["sub"],
                     wraplength=440, justify="left").pack(
                         anchor="w", pady=(2,10), **pad)

        # Separador
        tk.Frame(inner, bg=C["border"], height=1).pack(
            fill="x", padx=20, pady=(0,10))

        # Campo URL
        url_card = tk.Frame(inner, bg=C["accent"], padx=14, pady=10)
        url_card.pack(fill="x", **pad)
        tk.Label(url_card, text="URL de descarga directa:",
                 font=("Helvetica", 9, "bold"),
                 bg=C["accent"], fg=C["sub"]).pack(anchor="w")
        url_row = tk.Frame(url_card, bg=C["accent"])
        url_row.pack(fill="x", pady=(4,0))
        self.url_var = tk.StringVar(value=mod.get("url", ""))
        tk.Entry(url_row, textvariable=self.url_var,
                 bg=C["card"], fg=C["text"],
                 insertbackground="white", relief="flat",
                 font=("Helvetica", 10), highlightthickness=1,
                 highlightbackground=C["border"]).pack(
                     side="left", fill="x", expand=True, ipady=5)
        self._btn(url_row, "💾", self.save_url, C["card"], w=3).pack(
            side="left", padx=(6,0))
        fuente = mod.get("fuente", "")
        if fuente:
            self._btn(url_row, "🌐",
                      lambda u=fuente: webbrowser.open(u),
                      C["card"], w=3).pack(side="left", padx=(4,0))

        # Botones acción
        btn_row = tk.Frame(inner, bg=C["card"])
        btn_row.pack(anchor="w", pady=14, **pad)

        if not downloaded:
            if mod.get("url"):
                self._btn(btn_row, "⬇  Descargar",
                          self.download_mod, C["red"]).pack(side="left", padx=(0,8))
            else:
                self._btn(btn_row, "📂 Buscar en PC",
                          self.browse_file, C["blue"]).pack(side="left", padx=(0,8))
        else:
            lbl = "📦 Instalar PKG" if tipo == "pkg" else "🔌 Instalar Plugin"
            if installed:
                lbl = "🔄 Reinstalar"
            col = C["yellow"] if installed else C["green"]
            fg  = "black"
            self._btn(btn_row, lbl, self.install_mod, col, fg=fg).pack(
                side="left", padx=(0,8))
            self._btn(btn_row, "🗑 Borrar",
                      self.delete_file, "#3a3a5a").pack(side="left", padx=(0,8))

        # Info plugins.ini para SPRX/PRX
        if tipo in ("sprx", "prx") and mod.get("plugin_cusa"):
            info2 = tk.Frame(inner, bg=C["accent"], padx=14, pady=8)
            info2.pack(fill="x", pady=(4,0), **pad)
            tk.Label(info2,
                     text=(f"📋 Auto-editará plugins.ini\n"
                           f"   Sección: [{mod['plugin_cusa']}]"),
                     font=("Helvetica", 9), bg=C["accent"],
                     fg=C["blue"], justify="left").pack(anchor="w")

        # Estado / progreso
        self.status_var = tk.StringVar(value="")
        self.status_lbl = tk.Label(inner, textvariable=self.status_var,
                                   font=("Helvetica", 10), bg=C["card"],
                                   fg=C["yellow"])
        self.status_lbl.pack(anchor="w", padx=20, pady=(12,0))
        self.prog = ttk.Progressbar(inner, mode="determinate",
                                    style="Bar.Horizontal.TProgressbar")
        self.prog_var = tk.DoubleVar()
        self.prog.configure(variable=self.prog_var)

    def _btn(self, parent, text, cmd, bg, fg="white", w=None):
        kw = dict(text=text, command=cmd, bg=bg, fg=fg,
                  relief="flat", font=("Helvetica", 10, "bold"),
                  cursor="hand2", padx=10, pady=6)
        if w: kw["width"] = w
        return tk.Button(parent, **kw)

    # ── Guardar URL ───────────────────────────────────────────────────────────
    def save_url(self):
        if self.mod_actual:
            self.mod_actual["url"] = self.url_var.get().strip()
            self.save_catalog()
            self.set_status("URL guardada ✓", C["green"])

    # ── Buscar archivo local ──────────────────────────────────────────────────
    def browse_file(self):
        mod = self.mod_actual
        path = filedialog.askopenfilename(
            title="Selecciona el archivo del mod",
            filetypes=[("Mod files", "*.sprx *.prx *.pkg"), ("All", "*.*")])
        if not path:
            return
        src = Path(path)
        ext = src.suffix.lower().lstrip(".")
        if ext in ("sprx", "prx", "pkg"):
            mod["tipo"] = ext
        dest_name = mod.get("archivo") or src.name
        dest = DOWNLOADS / dest_name
        shutil.copy2(src, dest)
        mod["archivo"] = dest_name
        self.save_catalog()
        self._fill_mod_list()
        self._render_detail()
        self.set_status(f"Copiado: {dest_name} ✓", C["green"])

    # ── Descargar ─────────────────────────────────────────────────────────────
    def download_mod(self):
        url = self.url_var.get().strip()
        if not url:
            messagebox.showwarning("URL vacía", "Escribe la URL del archivo primero.")
            return
        self.mod_actual["url"] = url
        self.save_catalog()
        self.set_status("Descargando...", C["yellow"])
        self.prog_var.set(0)
        self.prog.pack(fill="x", padx=20, pady=4)
        threading.Thread(target=self._dl_thread,
                         args=(self.mod_actual, url), daemon=True).start()

    def _dl_thread(self, mod, url):
        dest = DOWNLOADS / mod["archivo"]
        try:
            with requests.get(url, stream=True, timeout=60,
                              headers={"User-Agent": "PS4ModManager/2.0"}) as r:
                r.raise_for_status()
                total = int(r.headers.get("content-length", 0))
                got = 0
                with open(dest, "wb") as f:
                    for chunk in r.iter_content(65536):
                        f.write(chunk)
                        got += len(chunk)
                        if total:
                            p = got / total * 100
                            m = got / 1_048_576
                            self.root.after(0, lambda p=p, m=m:
                                (self.prog_var.set(p),
                                 self.set_status(f"Descargando… {m:.1f} MB ({p:.0f}%)",
                                                 C["yellow"])))
            self.root.after(0, self._dl_done)
        except Exception as e:
            if dest.exists(): dest.unlink()
            self.root.after(0, self.set_status, f"Error: {e}", C["red"])
            self.root.after(0, self.prog.pack_forget)

    def _dl_done(self):
        self.prog.pack_forget()
        self.set_status("¡Descarga completa! ✓", C["green"])
        self._fill_mod_list()
        self._render_detail()

    # ── Instalar via FTP ──────────────────────────────────────────────────────
    def install_mod(self):
        mod   = self.mod_actual
        arch  = mod.get("archivo", "")
        if not arch:
            messagebox.showerror("Sin archivo", "No hay archivo configurado.")
            return
        path = DOWNLOADS / arch
        if not path.exists():
            messagebox.showerror("No descargado", "Descarga el archivo primero.")
            return
        ip   = self.config.get("ps4_ip", "").strip()
        port = int(self.config.get("ftp_port", 1337))
        tipo = mod.get("tipo", "")
        if not ip or ip == "192.168.1.100":
            messagebox.showwarning("IP no configurada",
                "Ve a ⚙ PS4 y configura la IP de tu consola.")
            return
        dest_dir = (self.config.get("plugins_dir", "/data/GoldHEN/plugins/")
                    if tipo in ("sprx", "prx")
                    else self.config.get("pkg_dir", "/usb0/"))
        self.set_status(f"Conectando a {ip}...", C["yellow"])
        self.prog_var.set(0)
        self.prog.pack(fill="x", padx=20, pady=4)
        threading.Thread(target=self._ftp_thread,
                         args=(mod, path, ip, port, dest_dir),
                         daemon=True).start()

    def _ftp_thread(self, mod, pkg_path, ip, port, dest_dir):
        tipo = mod.get("tipo", "")
        try:
            ftp = ftplib.FTP()
            ftp.connect(ip, port, timeout=30)
            ftp.login()
            self._ftp_mkcd(ftp, dest_dir)

            size = os.path.getsize(pkg_path)
            sent = [0]

            def cb(block):
                sent[0] += len(block)
                p = sent[0] / size * 100
                m = sent[0] / 1_048_576
                self.root.after(0, lambda p=p, m=m:
                    (self.prog_var.set(p),
                     self.set_status(f"Enviando… {m:.1f} MB ({p:.0f}%)", C["yellow"])))

            with open(pkg_path, "rb") as f:
                ftp.storbinary(f"STOR {pkg_path.name}", f,
                               blocksize=65536, callback=cb)

            if tipo in ("sprx", "prx"):
                self._update_plugins_ini(ftp, mod)

            ftp.quit()
            mod["instalado"] = True
            self.save_catalog()

            if tipo in ("sprx", "prx"):
                combo = mod.get("activar_con", "???")
                msg = (f"¡Plugin instalado!\n\n"
                       f"→ {dest_dir}{pkg_path.name}\n"
                       f"→ plugins.ini actualizado\n\n"
                       f"Abre el juego y presiona\n{combo} para abrir el menu.")
            else:
                msg = (f"¡PKG enviado!\n\n"
                       f"→ {dest_dir}{pkg_path.name}\n\n"
                       f"Instala desde Package Installer en tu PS4.")

            self.root.after(0, self.prog.pack_forget)
            self.root.after(0, self.set_status, "¡Instalado! ✅", C["green"])
            self.root.after(0, self._fill_mod_list)
            self.root.after(0, self._render_detail)
            self.root.after(0, messagebox.showinfo, "¡Listo!", msg)
        except Exception as e:
            self.root.after(0, self.set_status, f"Error FTP: {e}", C["red"])
            self.root.after(0, self.prog.pack_forget)

    def _ftp_mkcd(self, ftp, path):
        ftp.cwd("/")
        for part in [p for p in path.strip("/").split("/") if p]:
            try:
                ftp.cwd(part)
            except ftplib.error_perm:
                try:
                    ftp.mkd(part)
                    ftp.cwd(part)
                except Exception:
                    pass

    def _update_plugins_ini(self, ftp, mod):
        ini_path   = self.config.get("plugins_ini", "/data/GoldHEN/plugins.ini")
        ini_dir    = "/".join(ini_path.rsplit("/", 1)[:-1]) or "/"
        ini_name   = ini_path.rsplit("/", 1)[-1]
        plug_dir   = self.config.get("plugins_dir", "/data/GoldHEN/plugins/").rstrip("/")
        entry_line = f"{plug_dir}/{mod['archivo']}=true"
        cusa       = mod.get("plugin_cusa", "")
        section    = f"[{cusa}]" if cusa else "[CUSA00000]"

        buf = io.BytesIO()
        try:
            self._ftp_mkcd(ftp, ini_dir)
            ftp.retrbinary(f"RETR {ini_name}", buf.write)
            content = buf.getvalue().decode("utf-8", errors="ignore")
        except Exception:
            content = ""

        if entry_line in content:
            return

        lines = content.splitlines(keepends=True)
        new_lines, inserted, in_sec = [], False, False
        for line in lines:
            s = line.strip()
            if s == section:
                in_sec = True
                new_lines.append(line)
                continue
            if in_sec and s.startswith("[") and s != section:
                new_lines.append(entry_line + "\n")
                inserted = True
                in_sec = False
            new_lines.append(line)
        if in_sec and not inserted:
            new_lines.append(entry_line + "\n")
            inserted = True
        if not inserted:
            if new_lines and not new_lines[-1].endswith("\n"):
                new_lines.append("\n")
            new_lines.append(f"\n{section}\n{entry_line}\n")

        self._ftp_mkcd(ftp, ini_dir)
        ftp.storbinary(f"STOR {ini_name}",
                       io.BytesIO("".join(new_lines).encode("utf-8")))

    # ── Borrar archivo ────────────────────────────────────────────────────────
    def delete_file(self):
        mod = self.mod_actual
        if not messagebox.askyesno("Confirmar", f"¿Borrar '{mod['nombre']}' del PC?"):
            return
        arch = mod.get("archivo", "")
        if arch:
            p = DOWNLOADS / arch
            if p.exists(): p.unlink()
        mod["instalado"] = False
        self.save_catalog()
        self._fill_mod_list()
        self._render_detail()

    # ── Agregar juego ─────────────────────────────────────────────────────────
    def add_game(self):
        nombre = simpledialog.askstring("Nuevo juego", "Nombre del juego:", parent=self.root)
        if not nombre: return
        icon = simpledialog.askstring("Icono", "Emoji del juego (ej: 🎮):", parent=self.root) or "🎮"
        nuevo = {
            "id":      nombre.lower().replace(" ", "_"),
            "nombre":  nombre,
            "icon":    icon,
            "regiones": {
                "USA": {"cusa": "", "mods": []},
                "EUR": {"cusa": "", "mods": []},
                "JPN": {"cusa": "", "mods": []}
            }
        }
        self.catalog["juegos"].append(nuevo)
        self.save_catalog()
        self._render_games()

    # ── Agregar mod ───────────────────────────────────────────────────────────
    def add_mod(self):
        if not self.juego_actual or not self.region_actual:
            messagebox.showinfo("Info", "Selecciona un juego y una región primero.")
            return
        nombre = simpledialog.askstring("Nuevo mod", "Nombre del mod:", parent=self.root)
        if not nombre: return
        slug = nombre.lower().replace(" ", "_")
        nuevo = {
            "id": slug, "nombre": nombre, "version": "1.0",
            "gta_version": "", "tipo": "sprx",
            "plugin_cusa": self.juego_actual.get("regiones", {}).get(
                self.region_actual, {}).get("cusa", ""),
            "activar_con": "", "descripcion": "",
            "url": "", "fuente": "", "instalado": False,
            "archivo": f"{slug}.sprx"
        }
        reg = self.juego_actual["regiones"].setdefault(
            self.region_actual, {"cusa": "", "mods": []})
        reg["mods"].append(nuevo)
        self.save_catalog()
        self._fill_mod_list()

    # ── Configuración ─────────────────────────────────────────────────────────
    def open_settings(self):
        win = tk.Toplevel(self.root)
        win.title("Configurar PS4")
        win.geometry("440x320")
        win.configure(bg=C["panel"])
        win.resizable(False, False)
        win.grab_set()

        fields = [
            ("IP de tu PS4:",            "ps4_ip",      "192.168.1.100"),
            ("Puerto FTP (GoldenHEN):",  "ftp_port",    "1337"),
            ("Carpeta plugins SPRX/PRX:","plugins_dir", "/data/GoldHEN/plugins/"),
            ("Ruta plugins.ini:",        "plugins_ini", "/data/GoldHEN/plugins.ini"),
            ("Carpeta PKG (USB):",       "pkg_dir",     "/usb0/"),
        ]
        vars_ = {}
        for i, (lbl, key, dflt) in enumerate(fields):
            tk.Label(win, text=lbl, bg=C["panel"], fg=C["text"],
                     font=("Helvetica", 10), anchor="w").grid(
                         row=i, column=0, padx=14, pady=6, sticky="w")
            v = tk.StringVar(value=str(self.config.get(key, dflt)))
            tk.Entry(win, textvariable=v, bg=C["accent"], fg=C["text"],
                     insertbackground="white", relief="flat", width=24,
                     highlightthickness=1,
                     highlightbackground=C["border"]).grid(
                         row=i, column=1, padx=10, pady=6, ipady=4)
            vars_[key] = v

        tk.Label(win, text="💡 IP: PS4 → Ajustes → Red → Ver estado de la conexión",
                 bg=C["panel"], fg=C["sub"],
                 font=("Helvetica", 8)).grid(row=len(fields), column=0,
                                              columnspan=2, padx=14, pady=4, sticky="w")

        def save():
            try:
                for key, v in vars_.items():
                    val = v.get().strip()
                    self.config[key] = int(val) if key == "ftp_port" else val
                self.save_config()
                win.destroy()
            except ValueError:
                messagebox.showerror("Error", "El puerto debe ser un número.")

        tk.Button(win, text="Guardar", command=save,
                  bg=C["red"], fg="white", relief="flat",
                  font=("Helvetica", 11, "bold"), padx=16, pady=8,
                  cursor="hand2").grid(row=len(fields)+1, column=0,
                                       columnspan=2, pady=14)

    # ── Helpers ───────────────────────────────────────────────────────────────
    def set_status(self, msg, color=None):
        if hasattr(self, "status_var"):
            self.status_var.set(msg)
        if color and hasattr(self, "status_lbl"):
            self.status_lbl.configure(fg=color)


if __name__ == "__main__":
    root = tk.Tk()
    PS4ModManager(root)
    root.mainloop()

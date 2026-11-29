# 🎮 PS4 Mod Manager — GoldenHEN Edition

Gestor universal de mods para PS4 con jailbreak (GoldenHEN).  
Descarga, instala y administra mod menus para **GTA V**, **RDR2** y más juegos — con soporte para regiones **USA / EUR / JPN**.

![Python](https://img.shields.io/badge/Python-3.8+-blue?logo=python)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Mac%20%7C%20Linux-lightgrey)
![License](https://img.shields.io/badge/License-MIT-green)

---

## ✨ Características

- 🎮 **Multi-juego** — GTA V, RDR2, y cualquier juego que agregues
- 🌍 **Multi-región** — Tabs separados para USA / EUR / JPN
- 🔌 **SPRX / PRX** — Instala plugins de GoldenHEN y edita `plugins.ini` automáticamente
- 📦 **PKG** — Envía PKGs al PS4 vía FTP para instalar desde Package Installer
- ⬇️ **Descarga directa** — Descarga archivos desde URLs directas (GitHub Releases, etc.)
- 🗑️ **Gestión fácil** — Borra, reinstala, cambia de mod en segundos

---

## 🚀 Instalación

### Requisitos
- Python 3.8 o superior
- PS4 con **GoldenHEN 2.3+** (Plugin Loader activado)
- PS4 y PC en la misma red Wi-Fi/LAN

### Pasos

```bash
# 1. Clona el repositorio
git clone https://github.com/TU_USUARIO/ps4-mod-manager.git
cd ps4-mod-manager

# 2. Instala dependencias
pip install -r requirements.txt

# 3. Ejecuta la app
python ps4_mod_manager.py
```

---

## ⚙️ Configuración

1. Abre la app → botón **⚙ PS4**
2. Escribe la IP de tu PS4  
   *(PS4 → Ajustes → Red → Ver estado de la conexión)*
3. Puerto FTP: `1337` (por defecto en GoldenHEN)
4. Guarda — ¡listo!

---

## 📖 Cómo usar

1. **Selecciona un juego** en el panel izquierdo (GTA V, RDR2...)
2. **Elige tu región** (USA / EUR / JPN)
3. **Selecciona un mod** de la lista
4. **Pega la URL** del archivo `.sprx`, `.prx` o `.pkg`
5. Pulsa **⬇ Descargar** → luego **🔌 Instalar Plugin**
6. ¡Abre el juego y usa el combo de botones para activar el menú!

> Para mods sin URL directa, usa **📂 Buscar en PC** después de descargar el archivo manualmente.

---

## 🎮 Mods incluidos en el catálogo

### Grand Theft Auto V
| Mod | Región | Versión | Fuente |
|-----|--------|---------|--------|
| Lotus Menu | USA (CUSA00419) | 1.48 / 1.27 | [GitHub](https://github.com/illusion0001/PS4-GTAV-Lotus-SPRX-Release) |
| GTA V GoldHEN Menu | EUR (CUSA00411) | 1.0.0 | [GitHub](https://github.com/aleksa2137/GTA5-PS4-ModMenu) |
| Hempus 1.72 | USA / EUR | 1.72 | [xHARDHeMPuS](https://xhardhempus.net/gta-5-ps4-mod-menu-hempus-gta-5-mods/) |
| Biohazard 1.72 | USA | 1.72 | [xHARDHeMPuS](https://xhardhempus.net/gta-5-ps4-mod-menu-biohazard-gta-5-mods/) |
| Bleak 1.72 | USA | 1.72 | [xHARDHeMPuS](https://xhardhempus.net/gta-5-ps4-mod-menu-bleak-gta-5-mods/) |

### Red Dead Redemption 2
| Mod | Región | Versión | Fuente |
|-----|--------|---------|--------|
| Havana Mod Menu | USA / EUR | 1.20 | [GitHub](https://github.com/illusion0001/PS4-RDR2-Havana-Mod-Menu-Releases) |

---

## ⚠️ Aviso legal

- Los mods son **solo para uso offline / Story Mode**
- Usar mods en **GTA Online viola los Términos de Servicio de Rockstar** y puede resultar en ban permanente
- El jailbreak anula la garantía del PS4
- Este proyecto es solo una herramienta de gestión; no distribuye ningún mod

---

## 📄 Licencia

MIT License — úsalo, modifícalo y compártelo libremente.

# PS4 Mod Manager — app nativa (PKG)

App homebrew que corre **directo en la PS4** (GoldHEN). Navegas con el control, descargas el mod por WiFi y
se instala solo en `/data/GoldHEN/plugins/` + `plugins.ini`.

| Boton | Accion |
|---|---|
| D-pad ↑/↓ | mover entre mods |
| L1 / R1 (o ←/→) | cambiar de juego/region |
| ✕ | descargar e instalar |
| □ | desinstalar |
| ○ | cancelar descarga |

PKGs de cheats se guardan en `/data/pkg/` (instalar con Package Installer).
Mods sin URL directa aparecen como `[manual]`.

## Obtener el PKG
GitHub → pestaña **Actions** → ultimo build → artifact `PS4ModManager-pkg`, o en **Releases** (`pkg-latest`).
Copia el `.pkg` a un USB (`/pkg/` o raiz) e instalalo desde *Debug Settings → Package Installer*.

## Compilar local
Necesitas el release de [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases) (`OO_PS4_TOOLCHAIN`), clang, lld y .NET:
`python3 tools/gen_catalog.py && make`
El catalogo se genera desde `../catalog.json`.

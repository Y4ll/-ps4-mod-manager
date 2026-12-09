// PS4 Mod Manager - app nativa para PS4 (GoldHEN) hecha con OpenOrbis.
// Navega el catalogo, descarga mods (SPRX/PRX/PKG) y edita plugins.ini desde la consola.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <sstream>

#include "graphics.h"
#include "log.h"
#include "net.h"
#include "catalog_data.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>

#define W 1920
#define H 1080
#define PLUGIN_DIR "/data/GoldHEN/plugins"
#define PLUGINS_INI "/data/GoldHEN/plugins.ini"
#define PKG_DIR "/data/pkg"

std::stringstream debugLogStream;

static const Color BG = {10, 10, 24}, PANEL = {17, 17, 42}, CARD = {24, 24, 53}, SEL = {233, 69, 96};
static const Color TXT = {234, 234, 234}, SUB = {130, 130, 170}, GRN = {0, 212, 170}, YEL = {245, 197, 24}, BLU = {74, 158, 255};

static Scene2D *scene;
static FT_Face fBig, fMid, fSmall;
static int g_pad = -1;
static unsigned g_prev = 0;

// ---------- utilidades ----------
static bool exists(const std::string &p) { struct stat st; return stat(p.c_str(), &st) == 0; }
static void mkdirs(const std::string &p)
{
    for (size_t i = 1; i < p.size(); i++)
        if (p[i] == '/') mkdir(p.substr(0, i).c_str(), 0777);
    mkdir(p.c_str(), 0777);
}
static std::string destFor(const Mod &m)
{
    return std::string(strcmp(m.type, "pkg") == 0 ? PKG_DIR : PLUGIN_DIR) + "/" + m.file;
}
static bool isPlugin(const Mod &m) { return strcmp(m.type, "pkg") != 0; }

static std::string readFile(const char *p)
{
    std::string s; FILE *f = fopen(p, "rb"); if (!f) return s;
    char b[1024]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    fclose(f); return s;
}
static bool writeFile(const char *p, const std::string &s)
{
    FILE *f = fopen(p, "wb"); if (!f) return false;
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); fclose(f); return ok;
}
static std::vector<std::string> splitLines(const std::string &s)
{
    std::vector<std::string> v; std::string cur;
    for (char c : s) { if (c == '\n') { if (!cur.empty() && cur.back() == '\r') cur.pop_back(); v.push_back(cur); cur.clear(); } else cur += c; }
    if (!cur.empty()) v.push_back(cur);
    return v;
}
static std::string joinLines(const std::vector<std::string> &v)
{
    std::string s; for (auto &l : v) s += l + "\n"; return s;
}

// plugins.ini: [CUSAxxxxx] + una ruta por linea
static bool iniAdd(const char *cusa, const std::string &path)
{
    mkdirs("/data/GoldHEN");
    auto v = splitLines(readFile(PLUGINS_INI));
    std::string hdr = std::string("[") + cusa + "]";
    int at = -1;
    for (size_t i = 0; i < v.size(); i++) if (v[i] == hdr) { at = (int)i; break; }
    if (at < 0) { v.push_back(hdr); at = (int)v.size() - 1; }
    // fin de la seccion
    size_t end = at + 1;
    while (end < v.size() && (v[end].empty() || v[end][0] != '[')) { if (v[end] == path) return true; end++; }
    v.insert(v.begin() + at + 1, path);
    return writeFile(PLUGINS_INI, joinLines(v));
}
static void iniRemove(const char *cusa, const std::string &path)
{
    auto v = splitLines(readFile(PLUGINS_INI));
    std::string hdr = std::string("[") + cusa + "]";
    bool in = false; std::vector<std::string> o;
    for (auto &l : v) {
        if (!l.empty() && l[0] == '[') in = (l == hdr);
        if (in && l == path) continue;
        o.push_back(l);
    }
    writeFile(PLUGINS_INI, joinLines(o));
}

// ---------- estado ----------
enum { LIST, DOWNLOADING } mode = LIST;
static int gSel = 0, mSel = 0, mTop = 0;
static std::string status = "Listo. X = instalar | Cuadrado = desinstalar | L1/R1 = cambiar juego";
static Color statusCol = SUB;
static int dirty = 4;
static const Mod *curMod = nullptr;
static std::string curDest;

static void setStatus(const std::string &s, Color c) { status = s; statusCol = c; dirty = 4; }

static void startInstall()
{
    const Game &g = GAMES[gSel];
    const Mod &m = MODS[g.first + mSel];
    if (!m.url[0]) { setStatus("Sin URL directa: descargalo desde la fuente web y copialo a " PLUGIN_DIR, YEL); return; }
    mkdirs(isPlugin(m) ? PLUGIN_DIR : PKG_DIR);
    curMod = &m; curDest = destFor(m);
    if (!net_init()) { setStatus("No se pudo iniciar la red (revisa tu conexion).", SEL); return; }
    setStatus(std::string("Conectando: ") + m.file + " ...", BLU);
    if (!dl_begin(m.url, curDest.c_str())) {
        char b[96]; snprintf(b, sizeof b, "Fallo la descarga (HTTP %d). URL no disponible o sin internet.", dl_http_status());
        setStatus(b, SEL); return;
    }
    mode = DOWNLOADING;
}
static void finishInstall()
{
    const Mod &m = *curMod;
    if (isPlugin(m)) {
        if (iniAdd(m.cusa, curDest)) setStatus(std::string("Instalado ") + m.name + " -> plugins.ini [" + m.cusa + "]. Reinicia el juego.", GRN);
        else setStatus("Descargado, pero no pude editar plugins.ini", YEL);
    } else {
        setStatus(std::string("PKG guardado en ") + curDest + " -> instalalo desde Package Installer.", GRN);
    }
}
static void uninstall()
{
    const Game &g = GAMES[gSel]; const Mod &m = MODS[g.first + mSel];
    std::string d = destFor(m);
    if (!exists(d)) { setStatus("Ese mod no esta instalado.", YEL); return; }
    unlink(d.c_str());
    if (isPlugin(m)) iniRemove(m.cusa, d);
    setStatus(std::string("Desinstalado ") + m.name, YEL);
}

// ---------- dibujo ----------
static void text(const std::string &s, FT_Face f, int x, int y, Color c, Color bg = BG)
{
    scene->DrawText((char *)s.c_str(), f, x, y, bg, c);
}
static std::string cut(const std::string &s, size_t n) { return s.size() > n ? s.substr(0, n - 2) + ".." : s; }

static void drawWrapped(const std::string &s, int x, int y, int cols, int lh, Color c, Color bg)
{
    std::string line; std::istringstream is(s); std::string w;
    while (is >> w) {
        if (line.size() + w.size() + 1 > (size_t)cols) { text(line, fSmall, x, y, c, bg); y += lh; line.clear(); }
        line += (line.empty() ? "" : " ") + w;
    }
    if (!line.empty()) text(line, fSmall, x, y, c, bg);
}

static void draw()
{
    scene->FrameBufferFill(BG);
    scene->DrawRectangle(0, 0, W, 110, PANEL);
    text("PS4 MOD MANAGER", fBig, 60, 78, SEL, PANEL);
    text("GoldHEN  |  plugins.ini automatico  |  v1.0", fSmall, 1200, 70, SUB, PANEL);

    // columna de juegos
    scene->DrawRectangle(40, 140, 560, 780, PANEL);
    int shown = 11, gtop = gSel - shown / 2; if (gtop < 0) gtop = 0; if (gtop > N_GAMES - shown) gtop = N_GAMES - shown; if (gtop < 0) gtop = 0;
    for (int i = gtop; i < N_GAMES && i < gtop + shown; i++) {
        int y = 150 + (i - gtop) * 70;
        bool s = i == gSel;
        if (s) scene->DrawRectangle(50, y, 540, 64, SEL);
        char b[96]; snprintf(b, sizeof b, "%s [%s]", GAMES[i].name, GAMES[i].region);
        text(cut(b, 30), fMid, 66, y + 42, s ? TXT : SUB, s ? SEL : PANEL);
    }

    // columna de mods
    const Game &g = GAMES[gSel];
    scene->DrawRectangle(620, 140, 700, 780, PANEL);
    int rows = 10; if (mSel < mTop) mTop = mSel; if (mSel >= mTop + rows) mTop = mSel - rows + 1;
    for (int i = mTop; i < g.count && i < mTop + rows; i++) {
        const Mod &m = MODS[g.first + i];
        int y = 150 + (i - mTop) * 76; bool s = i == mSel;
        Color bg = s ? SEL : PANEL;
        if (s) scene->DrawRectangle(630, y, 680, 70, SEL);
        text(cut(m.name, 28), fMid, 646, y + 34, TXT, bg);
        bool inst = exists(destFor(m));
        text(std::string(m.type) + " v" + m.ver + (inst ? "   [INSTALADO]" : (m.url[0] ? "" : "   [manual]")), fSmall, 646, y + 62, inst ? (s ? TXT : GRN) : (s ? TXT : SUB), bg);
    }

    // detalle
    scene->DrawRectangle(1340, 140, 540, 780, CARD);
    const Mod &m = MODS[g.first + mSel];
    text(cut(m.name, 26), fMid, 1360, 190, TXT, CARD);
    text(std::string("Tipo: ") + m.type + "   Version: " + m.ver, fSmall, 1360, 240, BLU, CARD);
    text(std::string("Juego: ") + g.cusa, fSmall, 1360, 280, SUB, CARD);
    if (m.activate[0]) text(std::string("Activar: ") + m.activate, fSmall, 1360, 320, YEL, CARD);
    drawWrapped(m.desc, 1360, 380, 38, 34, TXT, CARD);
    text(isPlugin(m) ? std::string("Destino: ") + cut(PLUGIN_DIR "/", 30) : std::string("Destino: ") + PKG_DIR "/", fSmall, 1360, 850, SUB, CARD);
    text(cut(m.file, 36), fSmall, 1360, 888, SUB, CARD);

    // barra de estado / progreso
    scene->DrawRectangle(40, 940, 1840, 90, PANEL);
    text(cut(status, 96), fSmall, 60, 975, statusCol, PANEL);
    if (mode == DOWNLOADING) {
        uint64_t d = dl_done(), t = dl_total();
        int bw = t ? (int)(1800.0 * d / t) : (int)((d / 20000) % 1800);
        scene->DrawRectangle(60, 995, 1800, 14, CARD);
        scene->DrawRectangle(60, 995, bw, 14, GRN);
        char b[64]; snprintf(b, sizeof b, "%llu KB", (unsigned long long)(d / 1024));
        text(b, fSmall, 1700, 975, TXT, PANEL);
    }
    text("D-pad: mover   L1/R1: juego   X: instalar   []: desinstalar   O: cancelar", fSmall, 60, 1068, SUB, BG);
}

// ---------- entrada ----------
static unsigned readPad()
{
    OrbisPadData d; memset(&d, 0, sizeof d);
    if (scePadReadState(g_pad, &d) != 0) return 0;
    return d.buttons;
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    scene = new Scene2D(W, H, 4);
    if (!scene->Init(0xC000000, 2)) for (;;);

    const char *font = "/app0/assets/fonts/Gontserrat-Regular.ttf";
    if (!scene->InitFont(&fBig, font, 56) || !scene->InitFont(&fMid, font, 34) || !scene->InitFont(&fSmall, font, 26)) for (;;);

    scePadInit();
    OrbisUserServiceInitializeParams up; up.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize(&up);
    int uid = 0; sceUserServiceGetInitialUser(&uid);
    g_pad = scePadOpen(uid, 0, 0, NULL);

    int frameID = 0, hold = 0;
    for (;;) {
        unsigned b = readPad();
        unsigned press = b & ~g_prev;
        g_prev = b;
        const Game &g = GAMES[gSel];

        if (mode == LIST) {
            bool up = press & ORBIS_PAD_BUTTON_UP, dn = press & ORBIS_PAD_BUTTON_DOWN;
            if (b & (ORBIS_PAD_BUTTON_UP | ORBIS_PAD_BUTTON_DOWN)) { if (++hold > 18 && hold % 4 == 0) { up |= (b & ORBIS_PAD_BUTTON_UP) != 0; dn |= (b & ORBIS_PAD_BUTTON_DOWN) != 0; } } else hold = 0;
            if (up && mSel > 0) { mSel--; dirty = 4; }
            if (dn && mSel < g.count - 1) { mSel++; dirty = 4; }
            if ((press & ORBIS_PAD_BUTTON_R1) || (press & ORBIS_PAD_BUTTON_RIGHT)) { gSel = (gSel + 1) % N_GAMES; mSel = mTop = 0; dirty = 4; }
            if ((press & ORBIS_PAD_BUTTON_L1) || (press & ORBIS_PAD_BUTTON_LEFT)) { gSel = (gSel + N_GAMES - 1) % N_GAMES; mSel = mTop = 0; dirty = 4; }
            if (press & ORBIS_PAD_BUTTON_CROSS) startInstall();
            if (press & ORBIS_PAD_BUTTON_SQUARE) uninstall();
        } else {
            if (press & ORBIS_PAD_BUTTON_CIRCLE) { dl_abort(); unlink(curDest.c_str()); mode = LIST; setStatus("Descarga cancelada.", YEL); }
            else {
                int r = dl_step();
                if (r == 0) { mode = LIST; finishInstall(); }
                else if (r < 0) { mode = LIST; unlink(curDest.c_str()); setStatus("Error durante la descarga.", SEL); }
                dirty = 2;
            }
        }

        if (dirty > 0) { draw(); dirty--; }
        scene->SubmitFlip(frameID);
        scene->FrameWait(frameID);
        scene->FrameBufferSwap();
        frameID++;
    }
    return 0;
}

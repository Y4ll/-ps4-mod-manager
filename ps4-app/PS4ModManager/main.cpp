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
static FT_Face fBig, fMid, fSmall, fTiny;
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
    if (!f) return;   // fuente sin cargar: no dibujar texto en vez de reventar
    scene->DrawText((char *)s.c_str(), f, x, y, bg, c);
}
static std::string cut(const std::string &s, size_t n) { return s.size() > n ? s.substr(0, n - 2) + ".." : s; }

static void drawWrapped(const std::string &s, int x, int y, int cols, int lh, Color c, Color bg)
{
    std::string line; std::istringstream is(s); std::string w;
    while (is >> w) {
        if (line.size() + w.size() + 1 > (size_t)cols) { text(line, fTiny, x, y, c, bg); y += lh; line.clear(); }
        line += (line.empty() ? "" : " ") + w;
    }
    if (!line.empty()) text(line, fTiny, x, y, c, bg);
}

static const Color ACC = {124, 58, 237}, ACC2 = {167, 139, 250}, DEEP = {38, 20, 92}, CARD2 = {16, 16, 42}, LINE = {28, 28, 61};
static int autoCount() { int n = 0; for (unsigned i = 0; i < sizeof(MODS) / sizeof(MODS[0]); i++) if (MODS[i].url[0]) n++; return n; }
static void panel(int x, int y, int w, int h, const char *title, Color bg = PANEL)
{
    scene->DrawRectangle(x, y, w, h, LINE);
    scene->DrawRectangle(x + 2, y + 2, w - 4, h - 4, bg);
    if (title) text(title, fTiny, x + 22, y + 34, TXT, bg);
}

static void draw()
{
    const Game &g = GAMES[gSel];
    const Mod &cm = MODS[g.first + mSel];
    int total = (int)(sizeof(MODS) / sizeof(MODS[0])), autos = autoCount();
    scene->FrameBufferFill(BG);

    // ---- barra lateral ----
    scene->DrawRectangle(0, 0, 230, H, PANEL);
    scene->DrawRectangle(70, 30, 90, 90, ACC);
    scene->DrawRectangle(78, 38, 74, 74, DEEP);
    text("PM", fMid, 88, 91, ACC2, DEEP);
    const char *nav[] = {"Inicio", "Juegos", "Mods", "Descargas", "Instalados", "plugins.ini", "Catalogo", "Ajustes"};
    for (int i = 0; i < 8; i++) {
        int y = 160 + i * 62; bool on = i == 0;
        if (on) { scene->DrawRectangle(16, y, 198, 52, ACC); }
        text(nav[i], fSmall, 40, y + 36, on ? TXT : SUB, on ? ACC : PANEL);
    }
    text("GoldHEN", fTiny, 30, 940, SUB, PANEL);
    char ab[48]; snprintf(ab, sizeof ab, "%d / %d automaticos", autos, total);
    text(ab, fTiny, 30, 972, SUB, PANEL);
    scene->DrawRectangle(30, 990, 170, 8, LINE); scene->DrawRectangle(30, 990, 170 * autos / total, 8, ACC2);

    // ---- cabecera ----
    text("BIENVENIDO A", fTiny, 260, 40, SUB);
    text("PS4 Mod Manager", fMid, 260, 86, TXT);
    scene->DrawRectangle(520, 52, 130, 34, DEEP); text("GoldHEN", fTiny, 538, 78, ACC2, DEEP);
    scene->DrawRectangle(760, 34, 720, 64, LINE); scene->DrawRectangle(762, 36, 716, 60, PANEL);
    text("Buscar juegos, mods, versiones...", fSmall, 790, 76, SUB, PANEL);
    scene->DrawRectangle(1700, 34, 180, 64, DEEP); text("CONECTADA", fTiny, 1722, 74, GRN, DEEP);

    // ---- tarjeta principal (juego seleccionado) ----
    panel(250, 130, 980, 390, nullptr, DEEP);
    scene->DrawRectangle(900, 140, 320, 370, Color{70, 28, 140});
    scene->DrawRectangle(1010, 170, 190, 300, Color{110, 40, 190});
    scene->DrawRectangle(272, 160, 250, 34, ACC); text("JUEGO SELECCIONADO", fTiny, 286, 186, TXT, ACC);
    std::string nm = cut(g.name, 22);
    text(nm, fBig, 276, 272, TXT, DEEP);
    char sub[96]; snprintf(sub, sizeof sub, "%s  |  %s  |  %d mods", g.cusa, g.region, g.count);
    text(sub, fSmall, 276, 330, ACC2, DEEP);
    text("Elige un menu: se descarga por WiFi", fSmall, 276, 388, TXT, DEEP);
    text("y se instala solo en plugins.ini.", fSmall, 276, 424, TXT, DEEP);
    scene->DrawRectangle(276, 450, 300, 54, ACC); text("X  INSTALAR MOD", fSmall, 306, 486, TXT, ACC);

    // ---- mis juegos ----
    panel(1250, 130, 630, 390, "MIS JUEGOS   (L1 / R1)");
    int shown = 5, gtop = gSel - shown / 2; if (gtop < 0) gtop = 0; if (gtop > N_GAMES - shown) gtop = N_GAMES - shown; if (gtop < 0) gtop = 0;
    for (int i = gtop; i < N_GAMES && i < gtop + shown; i++) {
        int y = 160 + (i - gtop) * 68; bool s = i == gSel; Color bg = s ? DEEP : PANEL;
        if (s) { scene->DrawRectangle(1264, y, 602, 62, ACC); scene->DrawRectangle(1267, y + 3, 596, 56, DEEP); }
        scene->DrawRectangle(1280, y + 10, 72, 42, s ? ACC : LINE);
        char b[96]; snprintf(b, sizeof b, "%s", cut(GAMES[i].name, 24).c_str());
        text(b, fSmall, 1370, y + 30, TXT, bg);
        char c[48]; snprintf(c, sizeof c, "%s  %d mods", GAMES[i].region, GAMES[i].count);
        text(c, fTiny, 1370, y + 54, SUB, bg);
    }

    // ---- mods del juego ----
    panel(250, 540, 980, 400, "MODS DISPONIBLES   (ARRIBA / ABAJO)");
    int rows = 6; if (mSel < mTop) mTop = mSel; if (mSel >= mTop + rows) mTop = mSel - rows + 1;
    for (int i = mTop; i < g.count && i < mTop + rows; i++) {
        const Mod &m = MODS[g.first + i];
        int y = 575 + (i - mTop) * 58; bool s = i == mSel; Color bg = s ? DEEP : PANEL;
        if (s) { scene->DrawRectangle(264, y, 952, 54, ACC); scene->DrawRectangle(267, y + 3, 946, 48, DEEP); }
        bool inst = exists(destFor(m));
        text(cut(m.name, 30), fSmall, 288, y + 36, TXT, bg);
        text(std::string(m.type) + " v" + m.ver, fTiny, 700, y + 34, SUB, bg);
        if (inst) { scene->DrawRectangle(900, y + 10, 150, 34, GRN); text("INSTALADO", fTiny, 912, y + 34, BG, GRN); }
        else if (m.url[0]) { text("automatico", fTiny, 905, y + 34, ACC2, bg); }
        else { scene->DrawRectangle(900, y + 10, 150, 34, YEL); text("manual", fTiny, 934, y + 34, BG, YEL); }
    }

    // ---- detalle ----
    panel(1250, 540, 630, 400, "DETALLE DEL MOD");
    text(cut(cm.name, 24), fMid, 1272, 600, TXT);
    text(std::string(cm.type) + "  v" + cm.ver + "  |  " + cm.cusa, fTiny, 1272, 636, ACC2);
    if (cm.activate[0]) text(std::string("Activar: ") + cm.activate, fTiny, 1272, 668, YEL);
    drawWrapped(cm.desc, 1272, 712, 44, 30, TXT, PANEL);
    text(std::string("Destino: ") + (isPlugin(cm) ? PLUGIN_DIR "/" : PKG_DIR "/"), fTiny, 1272, 900, SUB);
    text(cut(cm.file, 40), fTiny, 1272, 926, SUB);

    // ---- estado / descarga ----
    panel(250, 960, 1630, 86, nullptr);
    text(cut(status, 100), fSmall, 274, 1000, statusCol, PANEL);
    if (mode == DOWNLOADING) {
        uint64_t d = dl_done(), t = dl_total();
        int bw = t ? (int)(1500.0 * d / t) : (int)((d / 20000) % 1500);
        scene->DrawRectangle(274, 1018, 1500, 10, LINE); scene->DrawRectangle(274, 1018, bw, 10, ACC2);
        char b[64]; snprintf(b, sizeof b, "%llu KB", (unsigned long long)(d / 1024));
        text(b, fTiny, 1790, 1004, TXT, PANEL);
    }
    text("D-pad: mover   L1/R1: juego   X: instalar   []: desinstalar   O: cancelar", fTiny, 260, 1074, SUB);
}

// ---------- entrada ----------
static unsigned readPad()
{
    OrbisPadData d; memset(&d, 0, sizeof d);
    if (scePadReadState(g_pad, &d) != 0) return 0;
    return d.buttons;
}

static int g_fid = 0;
// Log persistente: abre/escribe/flush/fsync/cierra en cada llamada, asi sobrevive a un cierre
// inesperado. Prueba varias rutas: /data (FTP) y memorias USB (lo lees directamente en el PC).
void plog(const char *m)
{
    static const char *paths[] = { "/data/ps4mm.log", "/mnt/usb0/ps4mm.log", "/mnt/usb1/ps4mm.log" };
    for (unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        FILE *f = fopen(paths[i], "ab");
        if (!f) continue;
        fputs(m, f); fputc('\n', f);
        fflush(f);
        fsync(fileno(f));
        fclose(f);
    }
}
// diagnostico en pantalla: n bloques verdes = etapas superadas; rojo = fallo en esa etapa
static void bars(int n, bool fail)
{
    scene->FrameBufferFill(Color{10, 10, 24});
    for (int i = 0; i < n; i++) scene->DrawRectangle(100 + i * 140, 400, 120, 120, (fail && i == n - 1) ? Color{244, 63, 94} : Color{52, 211, 153});
    for (int k = 0; k < 2; k++) { scene->SubmitFlip(g_fid); scene->FrameWait(g_fid); scene->FrameBufferSwap(); g_fid++; scene->FrameBufferFill(Color{10, 10, 24}); for (int i = 0; i < n; i++) scene->DrawRectangle(100 + i * 140, 400, 120, 120, (fail && i == n - 1) ? Color{244, 63, 94} : Color{52, 211, 153}); }
}
static void halt() { for (;;) usleep(100000); }

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    plog("== inicio == build " __DATE__ " " __TIME__
#ifdef NO_NET
         " (sin red)"
#endif
    );
    scene = new Scene2D(W, H, 4);
    plog("Scene2D creado");
    if (!scene->Init(0xC000000, 2)) { plog("Init video FALLO"); halt(); }
    plog("video ok"); bars(1, false); plog("bars(1) ok");

    const char *font = "/app0/assets/fonts/Gontserrat-Regular.ttf";
    {   // existe el fichero de fuente dentro del PKG?
        struct stat st; char m[96];
        snprintf(m, sizeof m, "fuente %s: stat=%d", font, stat(font, &st));
        plog(m);
    }
    plog("cargando fuentes");
    if (!scene->InitFont(&fBig, font, 56) || !scene->InitFont(&fMid, font, 34) || !scene->InitFont(&fSmall, font, 26) || !scene->InitFont(&fTiny, font, 20)) { plog("fuentes FALLO"); bars(2, true); halt(); }
    plog("fuentes ok"); bars(2, false);

    plog("scePadInit");
    scePadInit();
    OrbisUserServiceInitializeParams up; up.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    plog("sceUserServiceInitialize");
    sceUserServiceInitialize(&up);
    int uid = 0; sceUserServiceGetInitialUser(&uid);
    plog("scePadOpen");
    g_pad = scePadOpen(uid, 0, 0, NULL);
    plog(g_pad >= 0 ? "pad ok" : "pad FALLO (se sigue sin control)"); bars(3, g_pad < 0);

    int frameID = g_fid, hold = 0;
    plog("entrando al bucle");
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

        // los primeros cuadros se registran en el log para saber si draw()/flip se cuelgan
        bool first = (frameID - g_fid) < 3;
        if (dirty > 0) { if (first) plog("draw() inicio"); draw(); if (first) plog("draw() fin"); dirty--; }
        scene->SubmitFlip(frameID);
        scene->FrameWait(frameID);
        scene->FrameBufferSwap();
        if (first) plog("cuadro mostrado");
        frameID++;
    }
    return 0;
}

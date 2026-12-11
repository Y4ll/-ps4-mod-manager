#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#ifndef NO_NET
#include <orbis/Http.h>
#include <orbis/Ssl.h>
#include <orbis/Net.h>
#include <orbis/Sysmodule.h>
#endif
#include "net.h"

#ifndef NO_NET
#define UA            "Mozilla/5.0 (PLAYSTATION 4; 1.00) PS4ModManager/1.0"
#define NET_POOL      (16 * 1024)
#define SSL_POOL      (304 * 1024)
#define HTTP_POOL     (4 * 1024 * 1024)
#define CHUNK         (64 * 1024)

static int g_net = 0, g_ssl = 0, g_http = 0, g_ready = 0;
static int g_tpl = -1, g_conn = -1, g_req = -1, g_status = 0;
static FILE *g_fd = NULL;
static uint64_t g_done = 0, g_total = 0;
static uint8_t *g_buf = NULL;

static int ssl_cb(int id, unsigned int err, void *const certs[], int n, void *arg) { return 1; }

int net_init(void)
{
    if (g_ready) return 1;
    if (sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET) < 0) return 0;
    if (sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP) < 0) return 0;
    if (sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL) < 0) return 0;
    sceNetInit();
    g_net = sceNetPoolCreate("modmgr", NET_POOL, 0);   if (g_net < 0) return 0;
    g_ssl = sceSslInit(SSL_POOL);                       if (g_ssl < 0) return 0;
    g_http = sceHttpInit(g_net, g_ssl, HTTP_POOL);      if (g_http < 0) return 0;
    g_buf = (uint8_t *)malloc(CHUNK);
    g_ready = g_buf != NULL;
    return g_ready;
}

void dl_abort(void)
{
    if (g_fd)  { fclose(g_fd); g_fd = NULL; }
    if (g_req  >= 0) { sceHttpDeleteRequest(g_req);       g_req  = -1; }
    if (g_conn >= 0) { sceHttpDeleteConnection(g_conn);   g_conn = -1; }
    if (g_tpl  >= 0) { sceHttpDeleteTemplate(g_tpl);      g_tpl  = -1; }
}

int dl_begin(const char *url, const char *dst)
{
    int ret;
    int32_t st = 0, lt = 0; uint64_t len = 0;
    g_done = g_total = 0; g_status = 0;
    if (!g_ready) return 0;

    g_tpl = sceHttpCreateTemplate(g_http, UA, ORBIS_HTTP_VERSION_1_1, 1);
    if (g_tpl < 0) return 0;
    sceHttpsSetSslCallback(g_tpl, ssl_cb, NULL);
    ((int (*)(int, int))sceHttpSetAutoRedirect)(g_tpl, 1);   /* GitHub redirige a objects.githubusercontent */

    g_conn = sceHttpCreateConnectionWithURL(g_tpl, url, 1);
    if (g_conn < 0) { dl_abort(); return 0; }
    g_req = sceHttpCreateRequestWithURL(g_conn, ORBIS_METHOD_GET, url, 0);
    if (g_req < 0) { dl_abort(); return 0; }
    ret = sceHttpSendRequest(g_req, NULL, 0);
    if (ret < 0) { dl_abort(); return 0; }
    if (sceHttpGetStatusCode(g_req, &st) < 0) { dl_abort(); return 0; }
    g_status = st;
    if (st != 200) { dl_abort(); return 0; }
    if (sceHttpGetResponseContentLength(g_req, &lt, &len) >= 0 && lt == ORBIS_HTTP_CONTENTLEN_EXIST) g_total = len;

    g_fd = fopen(dst, "wb");
    if (!g_fd) { dl_abort(); return 0; }
    return 1;
}

int dl_step(void)
{
    if (!g_fd) return -1;
    int n = sceHttpReadData(g_req, g_buf, CHUNK);
    if (n < 0) { dl_abort(); return -1; }
    if (n == 0) { dl_abort(); return 0; }
    if ((int)fwrite(g_buf, 1, n, g_fd) != n) { dl_abort(); return -1; }
    g_done += n;
    return 1;
}

uint64_t dl_done(void)  { return g_done; }
uint64_t dl_total(void) { return g_total; }
int dl_http_status(void){ return g_status; }

#endif
#ifdef NO_NET
int net_init(void){return 0;} int dl_begin(const char*u,const char*d){return 0;} int dl_step(void){return -1;} void dl_abort(void){}
uint64_t dl_done(void){return 0;} uint64_t dl_total(void){return 0;} int dl_http_status(void){return 0;}
#endif

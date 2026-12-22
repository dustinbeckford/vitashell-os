#include "network.h"
#include "catalog.h"

#include <stdlib.h>
#include <string.h>
#include <psp2/sysmodule.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/net/http.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define STORE_URL "https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json"
#define STORE_CACHE "ux0:data/vitashell-os/catalog.json"
#define STORE_TEMP "ux0:data/vitashell-os/catalog.json.tmp"
#define STORE_BACKUP "ux0:data/vitashell-os/catalog.json.previous"
#define STORE_HTTP_POOL (1024U * 1024U)
#define STORE_NET_POOL (1024U * 1024U)
#define STORE_WORKER_STACK (256U * 1024U)

static volatile int g_status = 0; /* 0 idle, 1 running, 2 updated, negative error */
static SceUID g_worker = -1;
static void *g_net_memory;

static int write_all(SceUID fd, const char *data, size_t size) {
    size_t offset = 0;
    while (offset < size) {
        int n = sceIoWrite(fd, data + offset, (unsigned int)(size - offset));
        if (n <= 0) return -1;
        offset += (size_t)n;
    }
    return 0;
}

static int save_validated_catalog(const char *json, size_t length) {
    VshlStoreCatalog parsed;
    if (vshl_store_catalog_parse(json, length, &parsed) < 0 ||
        parsed.count == 0) return -1;

    sceIoMkdir("ux0:data/vitashell-os", 0777);
    SceUID fd = sceIoOpen(STORE_TEMP,
        SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd < 0) return -2;
    int ok = write_all(fd, json, length);
    sceIoClose(fd);
    if (ok < 0) {
        sceIoRemove(STORE_TEMP);
        return -3;
    }

    SceIoStat st;
    memset(&st, 0, sizeof(st));
    int exists = sceIoGetstat(STORE_CACHE, &st) >= 0;
    if (exists) {
        if ((st.st_mode & SCE_S_IFDIR) != 0 ||
            sceIoGetstat(STORE_BACKUP, &st) >= 0 ||
            sceIoRename(STORE_CACHE, STORE_BACKUP) < 0) {
            sceIoRemove(STORE_TEMP);
            return -4;
        }
    }
    if (sceIoRename(STORE_TEMP, STORE_CACHE) < 0) {
        if (exists) sceIoRename(STORE_BACKUP, STORE_CACHE);
        sceIoRemove(STORE_TEMP);
        return -5;
    }
    if (exists) sceIoRemove(STORE_BACKUP);
    return 0;
}

static int fetch_catalog(void) {
    int result = -1;
    int net_loaded = 0, http_loaded = 0, https_loaded = 0;
    int netctl_ready = 0, net_ready = 0, http_ready = 0;
    int tmpl = -1, conn = -1, req = -1;
    char *body = NULL;

    if (sceSysmoduleLoadModule(SCE_SYSMODULE_NET) < 0) goto cleanup;
    net_loaded = 1;
    if (sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP) < 0) goto cleanup;
    http_loaded = 1;
    if (sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS) < 0) goto cleanup;
    https_loaded = 1;

    g_net_memory = malloc(STORE_NET_POOL);
    if (!g_net_memory) goto cleanup;
    SceNetInitParam net_param;
    net_param.memory = g_net_memory;
    net_param.size = STORE_NET_POOL;
    net_param.flags = 0;
    if (sceNetInit(&net_param) < 0) goto cleanup;
    net_ready = 1;
    if (sceNetCtlInit() < 0) goto cleanup;
    netctl_ready = 1;
    if (sceHttpInit(STORE_HTTP_POOL) < 0) goto cleanup;
    http_ready = 1;

    /* Explicitly require normal certificate, hostname and validity checks.
       Never silently fall back to insecure TLS if the Vita trust store fails. */
    if (sceHttpsEnableOption(SCE_HTTPS_FLAG_SERVER_VERIFY |
        SCE_HTTPS_FLAG_CN_CHECK | SCE_HTTPS_FLAG_NOT_AFTER_CHECK |
        SCE_HTTPS_FLAG_NOT_BEFORE_CHECK | SCE_HTTPS_FLAG_KNOWN_CA_CHECK) < 0)
        goto cleanup;

    tmpl = sceHttpCreateTemplate("VitaShellOS/1.0", SCE_HTTP_VERSION_1_1, 1);
    if (tmpl < 0) goto cleanup;
    if (sceHttpSetConnectTimeOut(tmpl, 15U * 1000U * 1000U) < 0 ||
        sceHttpSetRecvTimeOut(tmpl, 20U * 1000U * 1000U) < 0 ||
        sceHttpSetResolveTimeOut(tmpl, 10U * 1000U * 1000U) < 0)
        goto cleanup;
    conn = sceHttpCreateConnectionWithURL(tmpl, STORE_URL, 0);
    if (conn < 0) goto cleanup;
    req = sceHttpCreateRequestWithURL(conn, SCE_HTTP_METHOD_GET, STORE_URL, 0);
    if (req < 0) goto cleanup;
    if (sceHttpSendRequest(req, NULL, 0) < 0) goto cleanup;

    int status = 0;
    if (sceHttpGetStatusCode(req, &status) < 0 || status != 200) goto cleanup;
    unsigned long long content_length = 0;
    if (sceHttpGetResponseContentLength(req, &content_length) >= 0 &&
        content_length > VSHL_STORE_MAX_CATALOG_BYTES) goto cleanup;

    body = (char *)malloc(VSHL_STORE_MAX_CATALOG_BYTES + 1U);
    if (!body) goto cleanup;
    size_t used = 0;
    for (;;) {
        if (used >= VSHL_STORE_MAX_CATALOG_BYTES) goto cleanup;
        int n = sceHttpReadData(req, body + used,
            (unsigned int)(VSHL_STORE_MAX_CATALOG_BYTES - used));
        if (n < 0) goto cleanup;
        if (n == 0) break;
        used += (size_t)n;
    }
    if (used == 0) goto cleanup;
    body[used] = '\0';
    result = save_validated_catalog(body, used);

cleanup:
    if (body) free(body);
    if (req >= 0) sceHttpDeleteRequest(req);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    if (http_ready) sceHttpTerm();
    if (netctl_ready) sceNetCtlTerm();
    if (net_ready) sceNetTerm();
    if (g_net_memory) { free(g_net_memory); g_net_memory = NULL; }
    if (https_loaded) sceSysmoduleUnloadModule(SCE_SYSMODULE_HTTPS);
    if (http_loaded) sceSysmoduleUnloadModule(SCE_SYSMODULE_HTTP);
    if (net_loaded) sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
    return result;
}

static int store_worker(unsigned int args, void *argp) {
    (void)args; (void)argp;
    int result = fetch_catalog();
    g_status = result == 0 ? 2 : result;
    g_worker = -1;
    sceKernelExitDeleteThread(0);
    return 0;
}

int vshl_store_network_start(void) {
    if (g_status == 1 || g_worker >= 0) return -1;
    g_status = 1;
    g_worker = sceKernelCreateThread("VshlStoreRefresh", store_worker, 0x10000100,
        STORE_WORKER_STACK, 0, 0, NULL);
    if (g_worker < 0) { g_status = -2; return -2; }
    int started = sceKernelStartThread(g_worker, 0, NULL);
    if (started < 0) {
        sceKernelDeleteThread(g_worker);
        g_worker = -1;
        g_status = -3;
        return -3;
    }
    return 0;
}

int vshl_store_network_status(void) {
    return g_status;
}

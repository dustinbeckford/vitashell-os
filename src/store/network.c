#include "network.h"
#include "catalog.h"

#include <stdlib.h>
#include <string.h>
#include <psp2/sysmodule.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/net/http.h>
#include <psp2/libssl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define STORE_URL "https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json"
#define STORE_CACHE "ux0:data/vitashell-os/catalog.json"
#define STORE_TEMP "ux0:data/vitashell-os/catalog.json.tmp"
#define STORE_BACKUP "ux0:data/vitashell-os/catalog.json.previous"
#define STORE_HTTP_POOL (1024U * 1024U)
#define STORE_SSL_POOL (1024U * 1024U)
#define STORE_NET_POOL (1024U * 1024U)
#define STORE_WORKER_STACK (256U * 1024U)

static volatile int g_status = 0; /* 0 idle, 1 running, 2 updated, negative error */
static const char *volatile g_stage = "NONE";
static volatile unsigned int g_ssl_detail;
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
        /* The current cache is in place, so a backup left behind by an
           interrupted save is stale. Keeping it would block every refresh. */
        sceIoRemove(STORE_BACKUP);
        if (SCE_S_ISDIR(st.st_mode) ||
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

/* Record the failing step and its SDK code so the Store page can show both. */
#define STORE_TRY(name, call) \
    do { \
        g_stage = (name); \
        rc = (call); \
        if (rc < 0) { result = rc; goto cleanup; } \
    } while (0)
#define STORE_FAIL(name, code) \
    do { g_stage = (name); result = (code); goto cleanup; } while (0)

static int fetch_catalog(void) {
    int result = -1;
    int rc = 0;
    int net_loaded = 0, http_loaded = 0, https_loaded = 0;
    int netctl_ready = 0, net_ready = 0, http_ready = 0, ssl_ready = 0;
    int tmpl = -1, conn = -1, req = -1;
    char *body = NULL;
    SceNetInitParam net_param;

    g_ssl_detail = 0;
    STORE_TRY("LOAD NET", sceSysmoduleLoadModule(SCE_SYSMODULE_NET));
    net_loaded = 1;
    STORE_TRY("LOAD HTTP", sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP));
    http_loaded = 1;
    STORE_TRY("LOAD HTTPS", sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS));
    https_loaded = 1;

    g_net_memory = malloc(STORE_NET_POOL);
    if (!g_net_memory) STORE_FAIL("MEMORY", -10);
    memset(&net_param, 0, sizeof(net_param));
    net_param.memory = g_net_memory;
    net_param.size = STORE_NET_POOL;
    STORE_TRY("NET INIT", sceNetInit(&net_param));
    net_ready = 1;
    STORE_TRY("NETCTL INIT", sceNetCtlInit());
    netctl_ready = 1;
    int link_state = 0;
    STORE_TRY("WI-FI", sceNetCtlInetGetState(&link_state));
    if (link_state != SCE_NETCTL_STATE_CONNECTED)
        STORE_FAIL("WI-FI NOT CONNECTED", -11);
    STORE_TRY("SSL INIT", sceSslInit(STORE_SSL_POOL));
    ssl_ready = 1;
    STORE_TRY("HTTP INIT", sceHttpInit(STORE_HTTP_POOL));
    http_ready = 1;

    /* Explicitly require normal certificate, hostname and validity checks.
       Never silently fall back to insecure TLS if the Vita trust store fails. */
    STORE_TRY("TLS OPTIONS", sceHttpsEnableOption(SCE_HTTPS_FLAG_SERVER_VERIFY |
        SCE_HTTPS_FLAG_CN_CHECK | SCE_HTTPS_FLAG_NOT_AFTER_CHECK |
        SCE_HTTPS_FLAG_NOT_BEFORE_CHECK | SCE_HTTPS_FLAG_KNOWN_CA_CHECK));

    STORE_TRY("TEMPLATE", tmpl = sceHttpCreateTemplate("VitaShellOS/1.0",
        SCE_HTTP_VERSION_1_1, 1));
    STORE_TRY("TIMEOUTS", sceHttpSetConnectTimeOut(tmpl, 15U * 1000U * 1000U));
    STORE_TRY("TIMEOUTS", sceHttpSetRecvTimeOut(tmpl, 20U * 1000U * 1000U));
    STORE_TRY("TIMEOUTS", sceHttpSetResolveTimeOut(tmpl, 10U * 1000U * 1000U));
    STORE_TRY("CONNECTION", conn = sceHttpCreateConnectionWithURL(tmpl, STORE_URL, 0));
    STORE_TRY("REQUEST", req = sceHttpCreateRequestWithURL(conn,
        SCE_HTTP_METHOD_GET, STORE_URL, 0));
    g_stage = "CONNECT";
    rc = sceHttpSendRequest(req, NULL, 0);
    if (rc < 0) {
        int ssl_error = 0;
        unsigned int detail = 0;
        if (sceHttpsGetSslError(req, &ssl_error, &detail) >= 0)
            g_ssl_detail = detail;
        result = rc;
        goto cleanup;
    }

    int status = 0;
    STORE_TRY("HTTP STATUS", sceHttpGetStatusCode(req, &status));
    if (status != 200) STORE_FAIL("HTTP STATUS", -status);
    unsigned long long content_length = 0;
    if (sceHttpGetResponseContentLength(req, &content_length) >= 0 &&
        content_length > VSHL_STORE_MAX_CATALOG_BYTES)
        STORE_FAIL("CATALOG TOO LARGE", -12);

    body = (char *)malloc(VSHL_STORE_MAX_CATALOG_BYTES + 1U);
    if (!body) STORE_FAIL("MEMORY", -10);
    size_t used = 0;
    for (;;) {
        if (used >= VSHL_STORE_MAX_CATALOG_BYTES)
            STORE_FAIL("CATALOG TOO LARGE", -12);
        int n = sceHttpReadData(req, body + used,
            (unsigned int)(VSHL_STORE_MAX_CATALOG_BYTES - used));
        if (n < 0) STORE_FAIL("DOWNLOAD", n);
        if (n == 0) break;
        used += (size_t)n;
    }
    if (used == 0) STORE_FAIL("EMPTY RESPONSE", -13);
    body[used] = '\0';
    g_stage = "SAVE CATALOG";
    result = save_validated_catalog(body, used);

cleanup:
    if (body) free(body);
    if (req >= 0) sceHttpDeleteRequest(req);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    if (http_ready) sceHttpTerm();
    if (ssl_ready) sceSslTerm();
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
    __sync_synchronize();
    g_status = result == 0 ? 2 : result;
    __sync_synchronize();
    g_worker = -1;
    sceKernelExitDeleteThread(0);
    return 0;
}

int vshl_store_network_start(void) {
    if (g_status == 1 || g_worker >= 0) return -1;
    g_status = 1;
    g_worker = sceKernelCreateThread("VshlStoreRefresh", store_worker, 0x10000100,
        STORE_WORKER_STACK, 0, 0, NULL);
    if (g_worker < 0) {
        g_stage = "WORKER";
        g_status = -2;
        return -2;
    }
    int started = sceKernelStartThread(g_worker, 0, NULL);
    if (started < 0) {
        sceKernelDeleteThread(g_worker);
        g_worker = -1;
        g_stage = "WORKER";
        g_status = -3;
        return -3;
    }
    return 0;
}

int vshl_store_network_status(void) {
    return g_status;
}

const char *vshl_store_network_stage(void) {
    return g_stage;
}

unsigned int vshl_store_network_ssl_detail(void) {
    return g_ssl_detail;
}

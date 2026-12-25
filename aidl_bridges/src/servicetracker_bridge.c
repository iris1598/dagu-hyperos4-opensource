#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "svctracker-aidl-bridge"
#define IFACE "vendor.qti.hardware.servicetrackeraidl.IServicetracker"
#define H10   "vendor.qti.hardware.servicetracker@1.0::IServicetracker"
#define H11   "vendor.qti.hardware.servicetracker@1.1::IServicetracker"
#define H12   "vendor.qti.hardware.servicetracker@1.2::IServicetracker"
#define I_VER 1
#define I_HASH "fd4771abe6e1c694687c871ee5d888b6e9cbf7b0"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H12, "default");

typedef struct {
    char **items;
    int32_t len;
} str_arr_t;

static bool _sarr_alloc(void *arg, int32_t len) {
    str_arr_t *a = (str_arr_t *)arg;
    if (len <= 0) { a->items = NULL; a->len = 0; return true; }
    a->items = (char **)calloc((size_t)len, sizeof(char *));
    if (!a->items) return false;
    a->len = len;
    return true;
}

static bool _sarr_elem(void *arg, size_t idx, int32_t len, char **buf) {
    str_arr_t *a = (str_arr_t *)arg;
    if (!a->items || (int32_t)idx >= a->len || len < 0) { *buf = NULL; return true; }
    char *s = (char *)malloc((size_t)len + 1);
    if (!s) return false;
    s[len] = '\0';
    a->items[idx] = s;
    *buf = s;
    return true;
}

static void sarr_free(str_arr_t *a) {
    if (a->items) {
        for (int32_t i = 0; i < a->len; i++) free(a->items[i]);
        free(a->items);
        a->items = NULL;
    }
    a->len = 0;
}

static int32_t query_hidl_pid(const char *pkg) {
    hidl_parcel_t req, rep;
    int32_t pid = -1;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H10);
    hidl_parcel_write_string(&req, pkg ? pkg : "");
    if (hidl_transact(&g_hidl, 0x0a /* getPid */, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        int32_t st = 0;
        hidl_parcel_read_i32(&rep, &st);
        hidl_parcel_read_i32(&rep, &pid);
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    return pid;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 0x01: /* bindService(ServiceData, ClientData) ONEWAY */
    case 0x02: /* destroyService(ServiceData) ONEWAY */
    case 0x0d: /* startService(ServiceData) ONEWAY */
    case 0x0e: /* unbindService(ServiceData, ClientData) ONEWAY */
        return STATUS_OK;

    case 0x0c: { /* killProcess(int pid) ONEWAY -> HIDL @1.0 #0x05 */
        int32_t pid = 0;
        AParcel_readInt32(in, &pid);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H10);
        hidl_parcel_write_i32(&req, pid);
        hidl_transact(&g_hidl, 0x05, &req, &rep, FLAG_ONEWAY);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return STATUS_OK;
    }

    case 0x03: /* getClientConnections(str) -> ClientConnection[] */
    case 0x08: /* getServiceConnections(str) -> ServiceConnection[] */
    {
        aidl_str_t s; aidl_read_str(in, &s); aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0); /* empty parcelable array */
    }

    case 0x04: { /* getPid(str) -> int (HIDL @1.0 #0x0a) */
        aidl_str_t pkg; aidl_read_str(in, &pkg);
        int32_t pid = query_hidl_pid(pkg.buf);
        aidl_free_str(&pkg);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, pid);
    }

    case 0x05: { /* getPids(str[]) -> int[] (via HIDL @1.0 #0x0a per pkg) */
        str_arr_t pkgs = {NULL, 0};
        AParcel_readStringArray(in, &pkgs, _sarr_alloc, _sarr_elem);
        int32_t *pids = NULL;
        if (pkgs.len > 0) {
            pids = (int32_t *)malloc((size_t)pkgs.len * sizeof(int32_t));
            if (pids) {
                for (int32_t i = 0; i < pkgs.len; i++) pids[i] = query_hidl_pid(pkgs.items[i]);
            }
        }
        aidl_write_ok(out);
        binder_status_t r = aidl_write_i32s_nonnull(out, pids, pids ? pkgs.len : 0);
        if (pids) free(pids);
        sarr_free(&pkgs);
        return r;
    }

    case 0x06: { /* getRunningServicePid() -> int[] (HIDL @1.1 #0x0e) */
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H11);
        const void *vec = NULL; uint32_t cnt = 0;
        if (hidl_transact(&g_hidl, 0x0e, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            int32_t st = 0;
            hidl_parcel_read_i32(&rep, &st);
            hidl_parcel_read_vec(&rep, 4, &vec, &cnt);
        }
        aidl_write_ok(out);
        binder_status_t r = aidl_write_i32s_nonnull(out, (const int32_t *)vec, (int32_t)cnt);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return r;
    }

    case 0x07: { /* getServiceBCount(out ServiceRecord[]) -> int */
        int32_t arr_sz = -1; AParcel_readInt32(in, &arr_sz);
        aidl_write_ok(out);
        AParcel_writeInt32(out, 0); /* count = 0 */
        if (arr_sz < 0) return AParcel_writeInt32(out, -1);
        /* Parcel.readTypedArray requires reply array length == client array length */
        int32_t n = (arr_sz > 4096) ? 4096 : arr_sz;
        AParcel_writeInt32(out, n);
        for (int32_t i = 0; i < n; i++) {
            AParcel_writeInt32(out, 0); /* null ServiceRecord entry */
        }
        return STATUS_OK;
    }

    case 0x09: /* getclientInfo(str) -> ClientRecord */
    case 0x0a: /* getserviceInfo(str) -> ServiceRecord */
    {
        aidl_str_t s; aidl_read_str(in, &s); aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0); /* null/empty parcelable */
    }

    case 0x0b: { /* isServiceB(str) -> bool (HIDL @1.0 #0x0c) */
        aidl_str_t pkg; aidl_read_str(in, &pkg);
        bool is_b = false;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H10);
        hidl_parcel_write_string(&req, pkg.buf ? pkg.buf : "");
        if (hidl_transact(&g_hidl, 0x0c, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            int32_t st = 0;
            hidl_parcel_read_i32(&rep, &st);
            hidl_parcel_read_bool(&rep, &is_b);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&pkg);
        aidl_write_ok(out);
        return AParcel_writeBool(out, is_b);
    }

    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE "/default");
    ALOGI(TAG, "Registered %s/default st=%d (wired to servicetracker@1.0/@1.1)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

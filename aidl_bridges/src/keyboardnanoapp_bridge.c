#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "kbdnanoapp-aidl-bridge"
#define IFACE    "vendor.xiaomi.hardware.keyboardnanoapp_aidl.IKeyboardNanoapp_aidl"
#define H_IFACE  "vendor.xiaomi.hardware.keyboardnanoapp@1.0::IKeyboardNanoapp"
#define H_CB     "vendor.xiaomi.hardware.keyboardnanoapp@1.0::INanoappCallback"
#define I_VER 1
#define I_HASH "8dfe728c2dd203419628eb8462c136809f607d3c"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");
static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;
static AIBinder *g_aidl_cb = NULL;
static hidl_cb_t *g_hidl_cb = NULL;

static int32_t on_hidl_nanoapp_cb(uint32_t code, const hidl_parcel_t *data,
                                  hidl_parcel_t *reply, uint32_t flags, void *ctx) {
    (void)reply; (void)flags; (void)ctx;
    if (hidl_parcel_enforce_interface(data, H_CB) != 0) return -1;

    pthread_mutex_lock(&g_cb_lock);
    AIBinder *cb = g_aidl_cb;
    if (cb) AIBinder_incStrong(cb);
    pthread_mutex_unlock(&g_cb_lock);
    if (!cb) return 0;
    static AIBinder_Class *g_kb_cb_cls = NULL;
    bridge_cb_associate(cb, &g_kb_cb_cls, "vendor.xiaomi.hardware.keyboardnanoapp_aidl.INanoappCallback_aidl");

    if (code == 1 /* dataReceive(vec<uint8_t>) ONEWAY */) {
        const void *vd = NULL; uint32_t vc = 0;
        if (hidl_parcel_read_vec(data, 1, &vd, &vc) == 0) {
            AParcel *in = NULL, *out = NULL;
            if (AIBinder_prepareTransaction(cb, &in) == STATUS_OK && in) {
                aidl_write_bytes_nonnull(in, (const int8_t *)vd, (int32_t)vc);
                AIBinder_transact(cb, 1 /* dataReceive_aidl */, &in, &out, FLAG_ONEWAY);
                if (out) AParcel_delete(out);
            }
        }
    } else if (code == 2 /* errorReceive(int32_t) ONEWAY */) {
        int32_t err = 0;
        if (hidl_parcel_read_i32(data, &err) == 0) {
            AParcel *in = NULL, *out = NULL;
            if (AIBinder_prepareTransaction(cb, &in) == STATUS_OK && in) {
                AParcel_writeInt32(in, err);
                AIBinder_transact(cb, 2 /* errorReceive_aidl */, &in, &out, FLAG_ONEWAY);
                if (out) AParcel_delete(out);
            }
        }
    }
    AIBinder_decStrong(cb);
    return 0;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* sendCmd_aidl(byte[]) -> int -> HIDL #1 */
        aidl_bytes_t cmd; int32_t rv = 0;
        aidl_read_bytes(in, &cmd);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, cmd.data, (uint32_t)(cmd.len > 0 ? cmd.len : 0), 1);
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&cmd);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 2: { /* setCallback_aidl(cb) -> registers live BHwBinder on HIDL #2 */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        pthread_mutex_lock(&g_cb_lock);
        if (g_aidl_cb) AIBinder_decStrong(g_aidl_cb);
        g_aidl_cb = cb;
        if (!g_hidl_cb) g_hidl_cb = hidl_cb_create(H_CB, on_hidl_nanoapp_cb, NULL);
        hidl_cb_t *hcb = g_hidl_cb;
        pthread_mutex_unlock(&g_cb_lock);

        if (hcb) {
            hidl_parcel_t req, rep;
            hidl_parcel_init(&req); hidl_parcel_init(&rep);
            hidl_parcel_write_token(&req, H_IFACE);
            hidl_parcel_write_strong_binder(&req, cb ? hcb : NULL);
            hidl_transact(&g_hidl, 2 /* setCallback */, &req, &rep, 0);
            hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        }
        return aidl_write_ok(out);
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
    ALOGI(TAG, "Registered %s/default (bidirectional) st=%d", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

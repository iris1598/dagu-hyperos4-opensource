#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "displayfeature-aidl-bridge"
#define IFACE   "vendor.xiaomi.hardware.displayfeature_aidl.IDisplayFeature"
#define H_IFACE "vendor.xiaomi.hardware.displayfeature@1.0::IDisplayFeature"
#define H_CB    "vendor.xiaomi.hardware.displayfeature@1.0::IDisplayFeatureCallback"
#define I_VER 2
#define I_HASH "206b32f23c3285cb6e642221d5d9ca00d2bb8642"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");
static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;
#define MAX_DF_CBS 8
static AIBinder *g_df_cbs[MAX_DF_CBS];
static hidl_cb_t *g_hidl_cb = NULL;
static uint32_t g_hidl_cb_handle = 0;

static int32_t on_hidl_df_cb(uint32_t code, const hidl_parcel_t *data,
                             hidl_parcel_t *reply, uint32_t flags, void *ctx) {
    (void)reply; (void)flags; (void)ctx;
    if (hidl_parcel_enforce_interface(data, H_CB) != 0) return -1;
    if (code != 1) return 0;

    int32_t caseId = 0, value = 0;
    float r = 0.0f, g = 0.0f, bl = 0.0f;
    hidl_parcel_read_i32(data, &caseId);
    hidl_parcel_read_i32(data, &value);
    hidl_parcel_read_f32(data, &r);
    hidl_parcel_read_f32(data, &g);
    hidl_parcel_read_f32(data, &bl);

    AIBinder *snap[MAX_DF_CBS];
    int nsnap = 0;
    pthread_mutex_lock(&g_cb_lock);
    for (int i = 0; i < MAX_DF_CBS; i++) {
        if (g_df_cbs[i]) {
            AIBinder_incStrong(g_df_cbs[i]);
            snap[nsnap++] = g_df_cbs[i];
        }
    }
    pthread_mutex_unlock(&g_cb_lock);

    AIBinder *dead[MAX_DF_CBS];
    int ndead = 0;
    for (int i = 0; i < nsnap; i++) {
        AIBinder *cb = snap[i];
        AParcel *in = NULL, *out = NULL;
        static AIBinder_Class *g_cb_cls = NULL;
        bridge_cb_associate(cb, &g_cb_cls, "vendor.xiaomi.hardware.displayfeature_aidl.IDisplayFeatureCallback");
        if (AIBinder_prepareTransaction(cb, &in) == STATUS_OK && in) {
            AParcel_writeInt32(in, caseId);
            AParcel_writeInt32(in, value);
            AParcel_writeFloat(in, r);
            AParcel_writeFloat(in, g);
            AParcel_writeFloat(in, bl);
            binder_status_t st = AIBinder_transact(cb, 1 /* displayfeatureInfoChanged */, &in, &out, FLAG_ONEWAY);
            if (out) AParcel_delete(out);
            if (st == STATUS_DEAD_OBJECT) dead[ndead++] = cb;
        }
    }

    if (ndead > 0) {
        AIBinder *to_drop[MAX_DF_CBS];
        int ndrop = 0;
        pthread_mutex_lock(&g_cb_lock);
        for (int d = 0; d < ndead; d++) {
            for (int i = 0; i < MAX_DF_CBS; i++) {
                if (g_df_cbs[i] == dead[d]) {
                    to_drop[ndrop++] = g_df_cbs[i];
                    g_df_cbs[i] = NULL;
                }
            }
        }
        pthread_mutex_unlock(&g_cb_lock);
        for (int i = 0; i < ndrop; i++) AIBinder_decStrong(to_drop[i]);
    }
    for (int i = 0; i < nsnap; i++) AIBinder_decStrong(snap[i]);
    return 0;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 1: { /* notifyBrightness(int) ONEWAY -> HIDL #5 */
        int32_t br = 0;
        AParcel_readInt32(in, &br);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, br);
        hidl_transact(&g_hidl, 5, &req, &rep, FLAG_ONEWAY);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return STATUS_OK;
    }
    case 2: { /* registerCallback(int dispId, cb) -> register live BHwBinder on HIDL #2 */
        int32_t disp = 0; AIBinder *cb = NULL;
        AParcel_readInt32(in, &disp);
        AParcel_readStrongBinder(in, &cb);
        uint32_t cur_h = hidl_get_handle(&g_hidl);
        bool need_reg = false;
        pthread_mutex_lock(&g_cb_lock);
        if (cb) {
            int exists = 0, placed = 0;
            for (int i = 0; i < MAX_DF_CBS; i++) {
                if (g_df_cbs[i] == cb) { exists = 1; break; }
            }
            if (!exists) {
                for (int i = 0; i < MAX_DF_CBS; i++) {
                    if (!g_df_cbs[i]) { g_df_cbs[i] = cb; placed = 1; break; }
                }
            }
            if (!placed) AIBinder_decStrong(cb);
        }
        if (!g_hidl_cb) {
            g_hidl_cb = hidl_cb_create(H_CB, on_hidl_df_cb, NULL);
            need_reg = true;
        } else if (cur_h != 0 && g_hidl_cb_handle != cur_h) {
            need_reg = true; /* displayfeature@1.0-service restarted */
        }
        hidl_cb_t *hcb = g_hidl_cb;
        pthread_mutex_unlock(&g_cb_lock);

        if (need_reg && hcb) {
            hidl_parcel_init(&req); hidl_parcel_init(&rep);
            hidl_parcel_write_token(&req, H_IFACE);
            hidl_parcel_write_i32(&req, disp);
            hidl_parcel_write_strong_binder(&req, hcb);
            if (hidl_transact(&g_hidl, 2 /* registerCallback */, &req, &rep, 0) == 0) {
                pthread_mutex_lock(&g_cb_lock);
                g_hidl_cb_handle = hidl_get_handle(&g_hidl);
                pthread_mutex_unlock(&g_cb_lock);
            }
            hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        }
        return aidl_write_ok(out);
    }
    case 10: { /* unregisterCallback(int dispId, cb) */
        int32_t disp = 0; AIBinder *cb = NULL;
        AParcel_readInt32(in, &disp);
        AParcel_readStrongBinder(in, &cb);
        if (cb) {
            pthread_mutex_lock(&g_cb_lock);
            for (int i = 0; i < MAX_DF_CBS; i++) {
                if (g_df_cbs[i] == cb) { AIBinder_decStrong(g_df_cbs[i]); g_df_cbs[i] = NULL; }
            }
            pthread_mutex_unlock(&g_cb_lock);
            AIBinder_decStrong(cb);
        }
        return aidl_write_ok(out);
    }
    case 3: { /* sendMessage(int, int, str) ONEWAY -> HIDL #4 */
        int32_t a = 0, c = 0; aidl_str_t s;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c); aidl_read_str(in, &s);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, a); hidl_parcel_write_i32(&req, c);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_transact(&g_hidl, 4, &req, &rep, FLAG_ONEWAY);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        return STATUS_OK;
    }
    case 4: { /* sendPanelCommand(str) -> HIDL #6 */
        aidl_str_t s; aidl_read_str(in, &s);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_transact(&g_hidl, 6, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        return aidl_write_ok(out);
    }
    case 5: { /* sendPostProcCommand(int, int) -> HIDL #8 */
        int32_t a = 0, c = 0;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, a); hidl_parcel_write_i32(&req, c);
        hidl_transact(&g_hidl, 8, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 6: { /* sendRefreshCommand() -> HIDL #7 */
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_transact(&g_hidl, 7, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 7: { /* setFeature(int, int, int, int) -> HIDL #1 */
        int32_t a = 0, c = 0, d = 0, e = 0;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c);
        AParcel_readInt32(in, &d); AParcel_readInt32(in, &e);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, a); hidl_parcel_write_i32(&req, c);
        hidl_parcel_write_i32(&req, d); hidl_parcel_write_i32(&req, e);
        hidl_transact(&g_hidl, 1, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 8: { /* setFunction(int, int, int, int) -> HIDL #3 */
        int32_t a = 0, c = 0, d = 0, e = 0;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c);
        AParcel_readInt32(in, &d); AParcel_readInt32(in, &e);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, a); hidl_parcel_write_i32(&req, c);
        hidl_parcel_write_i32(&req, d); hidl_parcel_write_i32(&req, e);
        hidl_transact(&g_hidl, 3, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 9: { /* sendGamePkgName(int, int, int, str) -> forward as sendMessage */
        int32_t a = 0, c = 0, d = 0; aidl_str_t pkg;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c); AParcel_readInt32(in, &d);
        aidl_read_str(in, &pkg);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, a); hidl_parcel_write_i32(&req, c);
        hidl_parcel_write_string(&req, pkg.buf ? pkg.buf : "");
        hidl_transact(&g_hidl, 4, &req, &rep, FLAG_ONEWAY);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&pkg);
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
    ALOGI(TAG, "Registered %s/default (v%d bidirectional) st=%d", IFACE, I_VER, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

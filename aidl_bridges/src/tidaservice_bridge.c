#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "tida-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.aidl.tidaservice.ITidaService"
#define H_IFACE "vendor.xiaomi.hardware.tidaservice@1.0::ITidaService"
#define I_VER 1
#define I_HASH "notfrozen"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT("vendor.xiaomi.hardware.tidaservice@1.2::ITidaService", "default");

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 1: { /* contains(uid, alias) -> bool -> HIDL #1 */
        int32_t uid = 0; aidl_str_t alias; bool rv = false;
        AParcel_readInt32(in, &uid); aidl_read_str(in, &alias);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, alias.buf ? alias.buf : "");
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&alias);
        aidl_write_ok(out);
        return AParcel_writeBool(out, rv);
    }
    case 2: /* generateKeyPair(uid, alias, alg) -> HIDL #2 */
    case 6: { /* signInit(uid, alias, alg) -> HIDL #3 */
        int32_t uid = 0, rv = -1; aidl_str_t a, c;
        AParcel_readInt32(in, &uid); aidl_read_str(in, &a); aidl_read_str(in, &c);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, a.buf ? a.buf : "");
        hidl_parcel_write_string(&req, c.buf ? c.buf : "");
        if (hidl_transact(&g_hidl, code == 2 ? 2 : 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&a); aidl_free_str(&c);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 3: { /* getFpIds() -> str -> HIDL #7 */
        char buf[256] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 7, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 4: { /* removeAllKey(uid) -> int -> HIDL #6 */
        int32_t uid = 0, rv = 0;
        AParcel_readInt32(in, &uid);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 6, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 5: { /* sign() -> byte[] -> HIDL #5 */
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        aidl_write_ok(out);
        if (hidl_transact(&g_hidl, 5, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            const void *vd = NULL; uint32_t vc = 0;
            if (hidl_parcel_read_vec(&rep, 1, &vd, &vc) == 0 && vc > 0)
                aidl_write_bytes_nonnull(out, (const int8_t *)vd, (int32_t)vc);
            else
                aidl_write_bytes_nonnull(out, NULL, 0);
        } else {
            aidl_write_bytes_nonnull(out, NULL, 0);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return STATUS_OK;
    }
    case 7: { /* signUpdate(uid, msg) -> int -> HIDL #4 */
        int32_t uid = 0, rv = -1; aidl_str_t m;
        AParcel_readInt32(in, &uid); aidl_read_str(in, &m);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, m.buf ? m.buf : "");
        if (hidl_transact(&g_hidl, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&m);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(2);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE "/default");
    ALOGI(TAG, "Registered %s/default st=%d", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

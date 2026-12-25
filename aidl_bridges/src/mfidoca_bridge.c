#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "mfidoca-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.mfidoca.IFidoService"
#define H_IFACE "vendor.xiaomi.hardware.mfidoca@1.0::IFidoService"
#define I_VER 1
#define I_HASH "notfrozen"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 1: { /* execute(byte[], int) -> byte[] -> HIDL #1 */
        aidl_bytes_t cmd; int32_t len = 0;
        aidl_read_bytes(in, &cmd); AParcel_readInt32(in, &len);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, cmd.data, (uint32_t)(cmd.len > 0 ? cmd.len : 0), 1);
        hidl_parcel_write_u32(&req, (uint32_t)len);
        aidl_write_ok(out);
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            const void *vd = NULL; uint32_t vc = 0;
            if (hidl_parcel_read_vec(&rep, 1, &vd, &vc) == 0 && vc > 0)
                aidl_write_bytes_nonnull(out, (const int8_t *)vd, (int32_t)vc);
            else aidl_write_bytes_nonnull(out, NULL, 0);
        } else { aidl_write_bytes_nonnull(out, NULL, 0); }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&cmd);
        return STATUS_OK;
    }
    case 2: { /* fido_key_extract(byte[], int) -> int -> HIDL #5 */
        aidl_bytes_t d; int32_t len = 0, rv = -1;
        aidl_read_bytes(in, &d); AParcel_readInt32(in, &len);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, d.data, (uint32_t)(d.len > 0 ? d.len : 0), 1);
        hidl_parcel_write_u32(&req, (uint32_t)len);
        if (hidl_transact(&g_hidl, 5, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&d);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 3: { /* fido_key_get_version -> HIDL #2 */
        int32_t rv = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 2, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 4: { /* fido_key_load(str, str) -> HIDL #4 */
        aidl_str_t s1, s2; int32_t rv = -1;
        aidl_read_str(in, &s1); aidl_read_str(in, &s2);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s1.buf ? s1.buf : "");
        hidl_parcel_write_string(&req, s2.buf ? s2.buf : "");
        if (hidl_transact(&g_hidl, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s1); aidl_free_str(&s2);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 5: { /* fido_key_prepare -> HIDL #3 */
        char buf[2048] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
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

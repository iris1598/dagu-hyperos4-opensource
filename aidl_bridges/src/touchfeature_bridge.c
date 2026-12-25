#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "touchfeature-aidl-bridge"
#define IFACE "vendor.xiaomi.hw.touchfeature.ITouchFeature"
#define H_IFACE "vendor.xiaomi.hardware.touchfeature@1.0::ITouchFeature"
#define I_VER 1
#define I_HASH "734e11ac1aabda7e8d55c6a8d162630186d35915"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static int32_t hidl_mode_i32(uint32_t htx, int32_t mode) {
    hidl_parcel_t req, rep;
    int32_t val = -1;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_parcel_write_i32(&req, mode);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_i32(&rep, &val);
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    return val;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: /* getModeCurValue(touchId, mode) -> HIDL #2 */
    case 2: /* getModeDefaultValue(touchId, mode) -> HIDL #5 */
    case 3: /* getModeMaxValue(touchId, mode) -> HIDL #3 */
    case 4: /* getModeMinValue(touchId, mode) -> HIDL #4 */
    case 7: { /* modeReset(touchId, mode) -> HIDL #6 */
        int32_t tid = 0, mode = 0;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &mode);
        static const uint32_t map[8] = {0, 2, 5, 3, 4, 0, 0, 6};
        int32_t val = hidl_mode_i32(map[code], mode);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, val);
    }
    case 5: { /* getModeValue(touchId, mode) -> int[] -> HIDL #7 */
        int32_t tid = 0, mode = 0;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &mode);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, mode);
        aidl_write_ok(out);
        if (hidl_transact(&g_hidl, 7, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            const void *vd = NULL; uint32_t vc = 0;
            if (hidl_parcel_read_vec(&rep, sizeof(int32_t), &vd, &vc) == 0 && vc > 0) {
                aidl_write_i32s_nonnull(out, (const int32_t *)vd, (int32_t)vc);
            } else {
                aidl_write_i32s_nonnull(out, NULL, 0);
            }
        } else {
            aidl_write_i32s_nonnull(out, NULL, 0);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return STATUS_OK;
    }
    case 6: { /* getTouchEvent() -> string -> HIDL #9 */
        hidl_parcel_t req, rep;
        char ev[256] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 9, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_string(&rep, ev, sizeof(ev));
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return aidl_write_str(out, ev);
    }
    case 8: { /* setModeLongValue(touchId, mode, len, int[] val) -> HIDL #8 */
        int32_t tid = 0, mode = 0, len = 0;
        aidl_i32arr_t arr;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &mode);
        AParcel_readInt32(in, &len);
        aidl_read_i32arr(in, &arr);
        hidl_parcel_t req, rep;
        int32_t val = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, mode);
        hidl_parcel_write_i32(&req, len);
        hidl_parcel_write_vec(&req, arr.data, (uint32_t)(arr.len > 0 ? arr.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 8, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &val);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_i32arr(&arr);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, val);
    }
    case 9: { /* setModeValue(touchId, mode, val) -> HIDL #1 */
        int32_t tid = 0, mode = 0, v = 0, val = 0;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &mode);
        AParcel_readInt32(in, &v);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, mode);
        hidl_parcel_write_i32(&req, v);
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &val);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, val);
    }
    case 10: /* getModeCurValueString */
    case 11: /* getModeWhiteList */
    case 14: /* setModePackageName */
        aidl_write_ok(out);
        return aidl_write_str(out, "");
    case 12: /* registerCallback */
    case 13: { /* unregisterCallback */
        int32_t tid = 0; AIBinder *cb = NULL;
        AParcel_readInt32(in, &tid);
        AParcel_readStrongBinder(in, &cb);
        if (cb) AIBinder_decStrong(cb);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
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
    ALOGI(TAG, "Registered %s/default st=%d", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "qti-alarm-aidl-bridge"
#define IFACE "vendor.qti.hardware.alarm.IAlarm"
#define H_IFACE "vendor.qti.hardware.alarm@1.0::IAlarm"
#define I_VER 1
#define I_HASH "98d3fdcc5eae476e36d9932240c2f3c4fc6fc22f"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 1: { /* cancelAlarm -> HIDL #3 -> int */
        int32_t rv = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 2: { /* getAlarm -> HIDL #2 -> long */
        int64_t rv = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 2, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i64(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, rv);
    }
    case 3: { /* getRtcTime -> HIDL #4 -> long */
        int64_t rv = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i64(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, rv);
    }
    case 4: { /* setAlarm(long) -> HIDL #1 -> int */
        int64_t t = 0; int32_t rv = 0;
        AParcel_readInt64(in, &t);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i64(&req, t);
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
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

#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "sensorscal-aidl-bridge"
#define IFACE "vendor.qti.hardware.sensorscalibrate.ISensorsCalibrate"
#define H_IFACE "vendor.qti.hardware.sensorscalibrate@1.0::ISensorsCalibrate"
#define I_VER 1
#define I_HASH "46a94292832e9c4c5434e369d5ea179792a7f5e3"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    if (code == 1) { /* SensorsCal(int type, byte test) -> str -> HIDL #1 */
        int32_t stype = 0; int8_t test = 0; char res[256] = {0};
        AParcel_readInt32(in, &stype);
        AParcel_readByte(in, &test);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, stype);
        hidl_parcel_write_u8(&req, (uint8_t)test);
        if (hidl_transact(&g_hidl, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, res, sizeof(res));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return aidl_write_str(out, res);
    }
    return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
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

#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "citsensor-aidl-bridge"
#define IFACE "vendor.xiaomi.sensor.citsensorservice.ICitSensorService"
#define H10   "vendor.xiaomi.hardware.citsensorservice@1.0::ICitSensorService"
#define I_VER 1
#define I_HASH "c884103fd60c9579b3d5dd0ce575e87fd32aeb4e"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H10, "default");
static bool g_log_enabled = false;
static int32_t g_last_brightness = 0;

typedef struct { float *data; int32_t len; } aidl_farr_t;
static bool _farr_alloc(void *arg, int32_t len, float **out) {
    aidl_farr_t *a = (aidl_farr_t *)arg;
    if (len < 0) { a->data = NULL; a->len = -1; *out = NULL; return true; }
    float *p = (float *)malloc((size_t)(len > 0 ? len : 1) * sizeof(float));
    if (!p) return false;
    a->data = p; a->len = len; *out = p;
    return true;
}

typedef struct { uint16_t *data; int32_t len; } aidl_carr_t;
static bool _carr_alloc(void *arg, int32_t len, uint16_t **out) {
    aidl_carr_t *a = (aidl_carr_t *)arg;
    if (len < 0) { a->data = NULL; a->len = -1; *out = NULL; return true; }
    uint16_t *p = (uint16_t *)calloc((size_t)(len > 0 ? len : 1), sizeof(uint16_t));
    if (!p) return false;
    a->data = p; a->len = len; *out = p;
    return true;
}

static int32_t hidl_call_i32(uint32_t htx, int32_t fallback) {
    hidl_parcel_t req, rep;
    int32_t v = fallback;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H10);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_i32(&rep, &v);
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    return v;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 0x01: { /* initHallSocket(bool) -> int */
        bool en = true; AParcel_readBool(in, &en);
        int32_t rc = hidl_call_i32(en ? 1 /* initService */ : 2 /* deinitService */, 0);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rc);
    }
    case 0x02: { /* getHallEvent() -> int */
        int32_t ev = hidl_call_i32(3 /* halleventlistener */, 0);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, ev);
    }
    case 0x03: /* calibrate(int, int) -> int */
    case 0x07: /* selftest(int, int) -> int */
    {
        int32_t a = 0, c = 0; AParcel_readInt32(in, &a); AParcel_readInt32(in, &c);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x04: /* channelCalibrate(int, int, float) -> int */
    case 0x06: /* setConfig(int, int, float) -> int */
    {
        int32_t a = 0, c = 0; float f = 0;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c); AParcel_readFloat(in, &f);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x05: { /* getConfig(int, inout float[], int, int) -> (int, float[]) */
        int32_t a = 0, c = 0, d = 0; aidl_farr_t arr = {NULL, -1};
        AParcel_readInt32(in, &a);
        AParcel_readFloatArray(in, &arr, _farr_alloc);
        AParcel_readInt32(in, &c); AParcel_readInt32(in, &d);
        aidl_write_ok(out);
        AParcel_writeInt32(out, 0);
        binder_status_t r = (arr.len < 0)
            ? AParcel_writeFloatArray(out, NULL, -1)
            : aidl_write_floats_nonnull(out, arr.data, arr.len);
        if (arr.data) free(arr.data);
        return r;
    }
    case 0x08: /* collectData(int) -> int */
    case 0x0f: /* getRegData(int) -> int */
    {
        int32_t a = 0; AParcel_readInt32(in, &a);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x09: { /* triggerCwbDump(int, int) -> int */
        int32_t a = 0, c = 0;
        AParcel_readInt32(in, &a); AParcel_readInt32(in, &c);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x0a: { /* enableCitSensorServiceLog(bool) */
        AParcel_readBool(in, &g_log_enabled);
        return aidl_write_ok(out);
    }
    case 0x0b: { /* getCalibrated() -> int (verified from miui-services.jar) */
        int32_t cal = (access("/mnt/vendor/persist/sensors/registry/registry", F_OK) == 0) ? 1 : 0;
        aidl_write_ok(out);
        return AParcel_writeInt32(out, cal);
    }
    case 0x0c: { /* setBrightness(int) -> int */
        AParcel_readInt32(in, &g_last_brightness);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x0d: { /* setArrayConfig(int, inout float[], int) -> (int, float[]) */
        int32_t a = 0, c = 0; aidl_farr_t arr = {NULL, -1};
        AParcel_readInt32(in, &a);
        AParcel_readFloatArray(in, &arr, _farr_alloc);
        AParcel_readInt32(in, &c);
        aidl_write_ok(out);
        AParcel_writeInt32(out, 0);
        binder_status_t r = (arr.len < 0)
            ? AParcel_writeFloatArray(out, NULL, -1)
            : aidl_write_floats_nonnull(out, arr.data, arr.len);
        if (arr.data) free(arr.data);
        return r;
    }
    case 0x0e: { /* getSensorSn(int, inout char16[]) -> (int, char16[]) */
        int32_t a = 0; aidl_carr_t arr = {NULL, -1};
        AParcel_readInt32(in, &a);
        AParcel_readCharArray(in, &arr, _carr_alloc);
        aidl_write_ok(out);
        AParcel_writeInt32(out, 0);
        binder_status_t r = (arr.len < 0)
            ? AParcel_writeCharArray(out, NULL, -1)
            : aidl_write_chars_nonnull(out, arr.data, arr.len);
        if (arr.data) free(arr.data);
        return r;
    }
    case 0x10: /* misCheck() */
        return aidl_write_ok(out);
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
    ALOGI(TAG, "Registered %s/default st=%d (wired to citsensorservice@1.0)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

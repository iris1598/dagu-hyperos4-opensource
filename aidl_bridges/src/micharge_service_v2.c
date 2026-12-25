#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "micharge-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.micharge.IMiCharge"
#define H_IFACE "vendor.xiaomi.hardware.micharge@1.0::IMiCharge"
#define I_VER 2
#define I_HASH "f8886a701012d522ea9977256f52b3c47596963d"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static void fwd_get_str(uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep;
    char buf[256] = {0};
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_string(&rep, buf, sizeof(buf));
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    aidl_write_str(out, buf);
}

static void fwd_get_bool(uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep;
    bool val = false;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_bool(&rep, &val);
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    AParcel_writeBool(out, val);
}

static void fwd_set_str(uint32_t htx, const AParcel *in, AParcel *out) {
    aidl_str_t s;
    aidl_read_str(in, &s);
    hidl_parcel_t req, rep;
    int32_t ret = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_parcel_write_string(&req, s.buf ? s.buf : "");
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_i32(&rep, &ret);
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_free_str(&s);
    aidl_write_ok(out);
    AParcel_writeInt32(out, ret);
}

static void read_common_sysfs(const char *prefix, const char *node, AParcel *out) {
    char path[256], buf[256] = {0};
    if (node && node[0]) {
        if (node[0] == '/') snprintf(path, sizeof(path), "%s", node);
        else snprintf(path, sizeof(path), "%s/%s", prefix, node);
        sysfs_read_str(path, buf, sizeof(buf));
    }
    aidl_write_ok(out);
    aidl_write_str(out, buf);
}

static void write_common_sysfs(const char *prefix, const char *node, const char *val, AParcel *out) {
    char path[256];
    int32_t rc = -1;
    if (node && node[0] && val) {
        if (node[0] == '/') snprintf(path, sizeof(path), "%s", node);
        else snprintf(path, sizeof(path), "%s/%s", prefix, node);
        rc = sysfs_write_str(path, val);
    }
    aidl_write_ok(out);
    AParcel_writeInt32(out, rc);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    /* Exact AIDL V2 tx (0x01..0x38) -> HIDL @1.0 tx (0x01..0x32) mapping */
    switch (code) {
    case 0x01: fwd_get_str(0x1f, out); return STATUS_OK; /* getBatteryAuthentic */
    case 0x02: fwd_get_str(0x0b, out); return STATUS_OK; /* getBatteryCapacity */
    case 0x03: fwd_get_str(0x03, out); return STATUS_OK; /* getBatteryChargeFull */
    case 0x04: fwd_get_str(0x04, out); return STATUS_OK; /* getBatteryChargeType */
    case 0x05: fwd_get_str(0x01, out); return STATUS_OK; /* getBatteryCycleCount */
    case 0x06: fwd_get_str(0x0c, out); return STATUS_OK; /* getBatteryIbat */
    case 0x07: fwd_get_str(0x0e, out); return STATUS_OK; /* getBatteryResistance */
    case 0x08: fwd_get_str(0x02, out); return STATUS_OK; /* getBatterySoh */
    case 0x09: fwd_get_str(0x0d, out); return STATUS_OK; /* getBatteryTbat */
    case 0x0a: fwd_get_str(0x0f, out); return STATUS_OK; /* getBatteryThermaLevel */
    case 0x0b: fwd_get_str(0x0a, out); return STATUS_OK; /* getBatteryVbat */
    case 0x0c: fwd_get_str(0x22, out); return STATUS_OK; /* getBtTransferStartState */
    case 0x0d: fwd_get_str(0x26, out); return STATUS_OK; /* getCarChargingType */
    case 0x0e: fwd_get_str(0x24, out); return STATUS_OK; /* getChargingPowerMax */
    case 0x0f: fwd_get_str(0x1d, out); return STATUS_OK; /* getCoolModeState */
    case 0x10: fwd_get_str(0x1a, out); return STATUS_OK; /* getFastChargeModeStatus */
    case 0x11: fwd_get_str(0x13, out); return STATUS_OK; /* getInputSuspendState */
    case 0x12: { /* getMiChargePath(str) -> HIDL 0x2f */
        aidl_str_t p; aidl_read_str(in, &p);
        hidl_parcel_t req, rep; char buf[256] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        if (hidl_transact(&g_hidl, 0x2f, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 0x13: fwd_get_str(0x20, out); return STATUS_OK; /* getNightChargingState */
    case 0x14: fwd_get_str(0x2c, out); return STATUS_OK; /* getPSValue */
    case 0x15: fwd_get_str(0x09, out); return STATUS_OK; /* getPdApdoMax */
    case 0x16: fwd_get_str(0x08, out); return STATUS_OK; /* getPdAuthentication */
    case 0x17: fwd_get_str(0x10, out); return STATUS_OK; /* getQuickChargeType */
    case 0x18: fwd_get_str(0x2a, out); return STATUS_OK; /* getSBState */
    case 0x19: fwd_get_str(0x1b, out); return STATUS_OK; /* getSocDecimal */
    case 0x1a: fwd_get_str(0x1c, out); return STATUS_OK; /* getSocDecimalRate */
    case 0x1b: fwd_get_str(0x07, out); return STATUS_OK; /* getTxAdapt */
    case 0x1c: fwd_get_str(0x06, out); return STATUS_OK; /* getUsbCurrent */
    case 0x1d: fwd_get_str(0x05, out); return STATUS_OK; /* getUsbVoltage */
    case 0x1e: fwd_get_str(0x17, out); return STATUS_OK; /* getWirelessChargingStatus */
    case 0x1f: fwd_get_str(0x28, out); return STATUS_OK; /* getWirelessFwStatus */
    case 0x20: fwd_get_str(0x11, out); return STATUS_OK; /* getWirelessReverseStatus */
    case 0x21: fwd_get_bool(0x12, out); return STATUS_OK; /* isBatteryLifeFunctionSupported */
    case 0x22: fwd_get_bool(0x32, out); return STATUS_OK; /* isDPConnected */
    case 0x23: { /* isFunctionSupported(str) -> HIDL 0x30 */
        aidl_str_t fn; aidl_read_str(in, &fn);
        hidl_parcel_t req, rep; bool sup = false;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, fn.buf ? fn.buf : "");
        if (hidl_transact(&g_hidl, 0x30, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &sup);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&fn);
        aidl_write_ok(out);
        return AParcel_writeBool(out, sup);
    }
    case 0x24: fwd_get_bool(0x31, out); return STATUS_OK; /* isUSB32 */
    case 0x25: fwd_get_bool(0x15, out); return STATUS_OK; /* isWirelessChargingSupported */
    case 0x26: fwd_get_bool(0x27, out); return STATUS_OK; /* isWiressFwUpdateSupported */
    case 0x27: fwd_set_str(0x18, in, out); return STATUS_OK; /* setBtState */
    case 0x28: fwd_set_str(0x23, in, out); return STATUS_OK; /* setBtTransferStartState */
    case 0x29: fwd_set_str(0x1e, in, out); return STATUS_OK; /* setCoolModeState */
    case 0x2a: fwd_set_str(0x14, in, out); return STATUS_OK; /* setInputSuspendState */
    case 0x2b: { /* setMiChargePath(str, str) -> HIDL 0x2e */
        aidl_str_t p, v;
        aidl_read_str(in, &p); aidl_read_str(in, &v);
        hidl_parcel_t req, rep; int32_t rc = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, v.buf ? v.buf : "");
        if (hidl_transact(&g_hidl, 0x2e, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rc);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rc);
    }
    case 0x2c: fwd_set_str(0x21, in, out); return STATUS_OK; /* setNightChargingState */
    case 0x2d: fwd_set_str(0x19, in, out); return STATUS_OK; /* setRxCr */
    case 0x2e: fwd_set_str(0x2b, in, out); return STATUS_OK; /* setSBState */
    case 0x2f: fwd_set_str(0x2d, in, out); return STATUS_OK; /* setSmCountReset */
    case 0x30: fwd_set_str(0x29, in, out); return STATUS_OK; /* setUpdateWirelessFw */
    case 0x31: { /* setWirelessChargingEnabled(bool) -> HIDL 0x16 */
        bool en = false; AParcel_readBool(in, &en);
        hidl_parcel_t req, rep; int32_t rc = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_bool(&req, en);
        if (hidl_transact(&g_hidl, 0x16, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rc);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rc);
    }
    case 0x32: fwd_set_str(0x25, in, out); return STATUS_OK; /* setWlsTxSpeed */
    case 0x33: { aidl_str_t k; aidl_read_str(in, &k); read_common_sysfs("/sys/class/power_supply/usb", k.buf, out); aidl_free_str(&k); return STATUS_OK; }
    case 0x34: { aidl_str_t k, v; aidl_read_str(in, &k); aidl_read_str(in, &v); write_common_sysfs("/sys/class/power_supply/usb", k.buf, v.buf, out); aidl_free_str(&k); aidl_free_str(&v); return STATUS_OK; }
    case 0x35: { aidl_str_t k; aidl_read_str(in, &k); read_common_sysfs("/sys/class/qcom-battery", k.buf, out); aidl_free_str(&k); return STATUS_OK; }
    case 0x36: { aidl_str_t k, v; aidl_read_str(in, &k); aidl_read_str(in, &v); write_common_sysfs("/sys/class/qcom-battery", k.buf, v.buf, out); aidl_free_str(&k); aidl_free_str(&v); return STATUS_OK; }
    case 0x37: { aidl_str_t k; aidl_read_str(in, &k); read_common_sysfs("/sys/class/power_supply/battery", k.buf, out); aidl_free_str(&k); return STATUS_OK; }
    case 0x38: { aidl_str_t k, v; aidl_read_str(in, &k); aidl_read_str(in, &v); write_common_sysfs("/sys/class/power_supply/battery", k.buf, v.buf, out); aidl_free_str(&k); aidl_free_str(&v); return STATUS_OK; }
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
    ALOGI(TAG, "Registered %s/default (v%d) st=%d", IFACE, I_VER, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

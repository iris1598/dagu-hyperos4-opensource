#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "SlaAidlBridge"
#define IFACE   "vendor.qti.sla.service.ISlaAIDLService"
#define H_IFACE "vendor.qti.sla.service@1.0::ISlaService"
#define I_VER 1
#define I_HASH "fc822d91ae8000e7c277379f5b978e784862edb2"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static void forward_str(uint32_t hidl_tx, const char *s, uint32_t flags) {
    hidl_parcel_t req, rep;
    hidl_parcel_init(&req);
    hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_parcel_write_string(&req, s ? s : "");
    hidl_transact(&g_hidl, hidl_tx, &req, &rep, flags);
    hidl_parcel_destroy(&req);
    hidl_parcel_destroy(&rep);
}

static void forward_void(uint32_t hidl_tx) {
    hidl_parcel_t req, rep;
    hidl_parcel_init(&req);
    hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_transact(&g_hidl, hidl_tx, &req, &rep, 0);
    hidl_parcel_destroy(&req);
    hidl_parcel_destroy(&rep);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    /* ONEWAY string methods */
    case 0x01:   /* setDDUidList(str) -> HIDL #13 ONEWAY */
    case 0x03:   /* setDWUidList(str) -> HIDL #10 ONEWAY */
    case 0x07:   /* setSLAMode(str) -> HIDL #5 ONEWAY */
    case 0x08:   /* setSLAUidList(str) -> HIDL #4 ONEWAY */
    case 0x09:   /* setSLSBSSID(str) -> HIDL #6 ONEWAY */
    case 0x0a:   /* setSLSGameStart(str) -> HIDL #7 ONEWAY */
    case 0x0b:   /* setSLSGameStop(str) -> HIDL #8 ONEWAY */
    case 0x0c: { /* setSLSVoIPStart(str) -> HIDL #9 ONEWAY */
        static const uint32_t map[] = {
            [0x01] = 13, [0x03] = 10, [0x07] = 5, [0x08] = 4,
            [0x09] = 6,  [0x0a] = 7,  [0x0b] = 8, [0x0c] = 9,
        };
        aidl_str_t s = {NULL, -1};
        if (aidl_read_str(in, &s) == STATUS_OK) {
            forward_str(map[code], s.buf, FLAG_ONEWAY);
        }
        aidl_free_str(&s);
        return STATUS_OK;
    }
    /* ONEWAY no-op GameAiMode extensions (absent in @1.0) */
    case 0x04: /* setGameAiModeCheckRtt(str) */
    case 0x05: /* setGameAiModeEnable(str) */
    case 0x10: /* setGameAiModeFastChoose(str) */
        return STATUS_OK;

    /* SYNC string methods */
    case 0x02:   /* setDWMonitorEnable(str) -> HIDL #11 SYNC */
    case 0x06:   /* setInterface(str) -> HIDL #3 SYNC */
    case 0x0d: { /* setWifiGateway(str) -> HIDL #12 SYNC */
        uint32_t htx = (code == 0x02) ? 11u : (code == 0x06 ? 3u : 12u);
        aidl_str_t s = {NULL, -1};
        if (aidl_read_str(in, &s) == STATUS_OK) {
            forward_str(htx, s.buf, 0);
        }
        aidl_free_str(&s);
        return aidl_write_ok(out);
    }

    /* SYNC void methods */
    case 0x0e: /* startSlad() -> HIDL #1 SYNC */
        forward_void(1);
        return aidl_write_ok(out);
    case 0x0f: /* stopSlad() -> HIDL #2 SYNC */
        forward_void(2);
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
    if (st != STATUS_OK) {
        ALOGE(TAG, "addService failed: %d", st);
        return 1;
    }
    ALOGI(TAG, "Registered %s/default (full 16-method sla@1.0 bridge)", IFACE);
    ABinderProcess_joinThreadPool();
    return 0;
}

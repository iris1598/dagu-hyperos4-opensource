#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "blackbox-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.blackbox.IBlackboxImpl"
#define I_VER 1
#define I_HASH "907057098b3da6c9e0e5e92ea3953c41e203d837"

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: /* dotFromExternal -> int */
    case 7: /* getBlackboxConfig -> int */
    case 8: /* setAllBlackboxConfig -> int */
    case 9: /* setBlackboxConfig -> int */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    case 2: /* getStreamLog -> str */
    case 5: /* getHardwareInfo -> str */
    case 6: /* getAllBlackboxConfig -> str */
        aidl_write_ok(out);
        return aidl_write_str(out, "");
    case 3: /* getStreamLogByPfd */
    case 4: /* getRuntimeLog */
        return aidl_write_ok(out);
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

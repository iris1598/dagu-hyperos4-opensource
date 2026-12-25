#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "mihwcext-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.display.mihwcextension.IMiHwcExtension"
#define H_DF  "vendor.xiaomi.hardware.displayfeature@1.0::IDisplayFeature"
#define I_VER 3
#define I_HASH "ce8af91aee202e2b3a17c2937288f9d544bead16"

static hidl_service_t g_df = HIDL_SERVICE_INIT(H_DF, "default");

static int32_t read_backlight(void) {
    int32_t v = 500;
    if (sysfs_read_int("/sys/class/backlight/panel0-backlight/brightness", &v) != 0)
        sysfs_read_int("/sys/class/backlight/panel0-backlight/brightness_clone", &v);
    return v;
}

static void write_backlight(int32_t val) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", val);
    sysfs_write_str("/sys/class/backlight/panel0-backlight/brightness", buf);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* setQsyncMode(disp, mode) */
        int32_t disp = 0, mode = 0; char buf[32];
        AParcel_readInt32(in, &disp); AParcel_readInt32(in, &mode);
        snprintf(buf, sizeof(buf), "%d", mode ? 120 : 60);
        sysfs_write_str("/sys/class/drm/card0-DSI-1/smart_fps_value", buf);
        return aidl_write_ok(out);
    }
    case 2: { /* setPanelBrightness(disp, br) */
        int32_t disp = 0, br = 0;
        AParcel_readInt32(in, &disp); AParcel_readInt32(in, &br);
        if (disp == 0 && br >= 0) write_backlight(br);
        return aidl_write_ok(out);
    }
    case 3: { /* getPanelBrightness(disp) -> int */
        int32_t disp = 0; AParcel_readInt32(in, &disp);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, read_backlight());
    }
    case 5: { /* hwcExtensionSetFeature(disp, featId, val) -> forward to displayfeature@1.0 setFeature */
        int32_t disp = 0, feat = 0, val = 0;
        AParcel_readInt32(in, &disp); AParcel_readInt32(in, &feat); AParcel_readInt32(in, &val);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_DF);
        hidl_parcel_write_i32(&req, disp);
        hidl_parcel_write_i32(&req, feat);
        hidl_parcel_write_i32(&req, val);
        hidl_parcel_write_i32(&req, 255);
        hidl_transact(&g_df, 1 /* setFeature */, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 4: case 6: case 9: case 10: case 11:
        return aidl_write_ok(out);
    case 7: { /* registerCallback */
        AIBinder *cb = NULL; AParcel_readStrongBinder(in, &cb);
        if (cb) AIBinder_decStrong(cb);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 8: { /* execMiCommands */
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
    ALOGI(TAG, "Registered %s/default (v%d) st=%d", IFACE, I_VER, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

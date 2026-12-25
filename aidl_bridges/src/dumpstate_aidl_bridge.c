#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "dumpstate-aidl-bridge"
#define IFACE_DUMPSTATE "android.hardware.dumpstate.IDumpstateDevice"
#define H_IFACE "android.hardware.dumpstate@1.1::IDumpstateDevice"
#define I_VER 1
#define I_HASH "d7c8d1b9054ec2fb0510edb68b95ca69fd038719"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");
static bool g_verbose = false;

static void append_sysfs_line(int out_fd, const char *label, const char *path) {
    char val[256] = {0};
    char line[320];
    if (sysfs_read_str(path, val, sizeof(val)) > 0) {
        int n = snprintf(line, sizeof(line), "%s: %s\n", label, val);
        if (n > 0) (void)write(out_fd, line, (size_t)n);
    }
}

static void dump_dagu_board_info(int fd, int32_t mode) {
    char hdr[160];
    int n = snprintf(hdr, sizeof(hdr),
                     "=== dagu (SM8250) HyperOS 4 AIDL Dumpstate Bridge (mode=%d, verbose=%d) ===\n",
                     mode, g_verbose ? 1 : 0);
    if (n > 0) (void)write(fd, hdr, (size_t)n);
    append_sysfs_line(fd, "kernel", "/proc/version");
    append_sysfs_line(fd, "uptime", "/proc/uptime");
    append_sysfs_line(fd, "battery_cap", "/sys/class/power_supply/battery/capacity");
    append_sysfs_line(fd, "battery_status", "/sys/class/power_supply/battery/status");
    append_sysfs_line(fd, "battery_temp", "/sys/class/power_supply/battery/temp");
    append_sysfs_line(fd, "battery_voltage", "/sys/class/power_supply/battery/voltage_now");
    append_sysfs_line(fd, "usb_type", "/sys/class/power_supply/usb/real_type");
    append_sysfs_line(fd, "backlight", "/sys/class/backlight/panel0-backlight/brightness");
    append_sysfs_line(fd, "smart_fps", "/sys/class/drm/card0-DSI-1/smart_fps_value");
    append_sysfs_line(fd, "soc_temp", "/sys/class/thermal/thermal_zone0/temp");
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* dumpstateBoard(ParcelFileDescriptor[] fds, DumpstateMode mode, long timeoutMillis) */
        int32_t count = 0;
        int fds[4] = {-1, -1, -1, -1};
        int got = 0;
        if (AParcel_readInt32(in, &count) == STATUS_OK && count > 0) {
            /* AParcel_writeParcelableArray writes each ParcelFileDescriptor directly without an outer nonnull int32 */
            for (int32_t i = 0; i < count; i++) {
                int fd = -1;
                if (AParcel_readParcelFileDescriptor(in, &fd) != STATUS_OK) break;
                if (fd >= 0) {
                    if (got < 4) fds[got++] = fd;
                    else close(fd);
                }
            }
        }
        int32_t mode = 0;
        int64_t timeout_ms = 0;
        AParcel_readInt32(in, &mode);
        AParcel_readInt64(in, &timeout_ms);
        (void)timeout_ms;

        if (got > 0 && fds[0] >= 0) {
            dump_dagu_board_info(fds[0], mode);
        }
        for (int i = 0; i < got; i++) {
            if (fds[i] >= 0) close(fds[i]);
        }
        return aidl_write_ok(out);
    }
    case 2: { /* getVerboseLoggingEnabled() -> bool */
        bool val = g_verbose;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        if (hidl_transact(&g_hidl, 4 /* getVerboseLoggingEnabled */, &req, &rep, 0) == 0 &&
            hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_bool(&rep, &val);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeBool(out, val);
    }
    case 3: { /* setVerboseLoggingEnabled(bool) */
        bool en = false;
        AParcel_readBool(in, &en);
        g_verbose = en;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_bool(&req, en);
        hidl_transact(&g_hidl, 3 /* setVerboseLoggingEnabled */, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(2);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE_DUMPSTATE, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE_DUMPSTATE "/default");
    ALOGI(TAG, "Registered %s/default st=%d (full FD board dump + @1.1)", IFACE_DUMPSTATE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

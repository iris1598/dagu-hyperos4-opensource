#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "dispconfig-aidl-bridge"
#define IFACE   "vendor.qti.hardware.display.config.IDisplayConfig"
#define H_IFACE "vendor.display.config@2.0::IDisplayConfig"
#define H_CB    "vendor.display.config@2.0::IDisplayConfigCallback"
#define I_VER 12
#define I_HASH "adb3c1078c24e0ad286a2c530e85c3727f8b4240"

static hidl_service_t g_dc = HIDL_SERVICE_INIT(H_IFACE, "default");
static pthread_mutex_t g_client_lock = PTHREAD_MUTEX_INITIALIZER;
static uint64_t g_client_handle = 0;
static uint32_t g_client_hidl_handle = 0;
static hidl_cb_t *g_dc_cb = NULL;
static int32_t g_active_cfg = 0;

static int32_t on_dc_cb(uint32_t code, const hidl_parcel_t *data,
                        hidl_parcel_t *reply, uint32_t flags, void *ctx) {
    (void)code; (void)data; (void)reply; (void)flags; (void)ctx;
    return 0;
}

static uint64_t ensure_dc_client(void) {
    uint32_t cur_h = hidl_get_handle(&g_dc);
    pthread_mutex_lock(&g_client_lock);
    if (g_client_handle != 0 && cur_h != 0 && g_client_hidl_handle == cur_h) {
        uint64_t h = g_client_handle;
        pthread_mutex_unlock(&g_client_lock);
        return h;
    }
    if (!g_dc_cb) g_dc_cb = hidl_cb_create(H_CB, on_dc_cb, NULL);

    hidl_parcel_t req, rep;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_parcel_write_string(&req, "dagu-aidl-bridge");
    hidl_parcel_write_strong_binder(&req, g_dc_cb);
    if (hidl_transact(&g_dc, 1 /* registerClient */, &req, &rep, 0) == 0 &&
        hidl_parcel_read_status(&rep) == 0) {
        int32_t err = -1;
        uint64_t ch = 0;
        hidl_parcel_read_i32(&rep, &err);
        hidl_parcel_read_u64(&rep, &ch);
        if (err == 0 && ch != 0) {
            g_client_handle = ch;
            g_client_hidl_handle = hidl_get_handle(&g_dc);
            ALOGI(TAG, "Registered display.config@2.0 client handle=0x%llx (hidl=%u)",
                  (unsigned long long)ch, g_client_hidl_handle);
        }
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    uint64_t out_h = g_client_handle;
    pthread_mutex_unlock(&g_client_lock);
    return out_h;
}

/* Calls vendor.display.config@2.0::perform(client_handle, opcode, in_bytes, empty_handles) */
static int32_t dc_perform(uint32_t opcode, const void *in_buf, uint32_t in_len,
                          uint8_t *out_buf, uint32_t out_cap, uint32_t *out_len) {
    if (out_len) *out_len = 0;
    int32_t err = -1;

    for (int attempt = 0; attempt < 2; attempt++) {
        uint64_t ch = ensure_dc_client();
        if (ch == 0) return -1;
        uint32_t h_before = hidl_get_handle(&g_dc);

        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_u64(&req, ch);
        hidl_parcel_write_u32(&req, opcode);
        hidl_parcel_write_vec(&req, in_buf, in_len, 1);
        hidl_parcel_write_vec(&req, NULL, 0, 16); /* empty vec<handle> */

        err = -1;
        int32_t trc = hidl_transact(&g_dc, 2 /* perform */, &req, &rep, 0);
        uint32_t h_after = hidl_get_handle(&g_dc);
        if (trc == 0 && hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_i32(&rep, &err);
            const void *vd = NULL; uint32_t vc = 0;
            if (err == 0 && hidl_parcel_read_vec(&rep, 1, &vd, &vc) == 0 && vd && vc > 0 && out_buf && out_cap > 0) {
                uint32_t n = vc < out_cap ? vc : out_cap;
                memcpy(out_buf, vd, n);
                if (out_len) *out_len = n;
            }
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);

        if (err == 0) return 0;
        /* If composer restarted (hidl handle changed or DEAD_OBJECT), re-register client and retry once */
        if (attempt == 0 && (trc == STATUS_DEAD_OBJECT || h_after != h_before)) {
            pthread_mutex_lock(&g_client_lock);
            g_client_handle = 0;
            g_client_hidl_handle = 0;
            pthread_mutex_unlock(&g_client_lock);
            continue;
        }
        break;
    }
    return err;
}

static void write_dagu_attrs(AParcel *out, int32_t idx, const uint8_t *raw, uint32_t raw_len) {
    /* DisplayConfig::Attributes from composer-service is packed:
       int32 vsync_period, int32 x_res, int32 y_res, float x_dpi, float y_dpi, int32 panel_type, bool is_yuv */
    int32_t pos = aidl_nullable_parcel_begin(out);
    if (raw && raw_len >= 25) {
        int32_t vsync = 0, xr = 2560, yr = 1600, ptype = 1;
        float xdpi = 243.5f, ydpi = 243.5f;
        uint8_t yuv = 0;
        memcpy(&vsync, raw + 0, 4);
        memcpy(&xr, raw + 4, 4);
        memcpy(&yr, raw + 8, 4);
        memcpy(&xdpi, raw + 12, 4);
        memcpy(&ydpi, raw + 16, 4);
        memcpy(&ptype, raw + 20, 4);
        yuv = raw[24];
        AParcel_writeInt32(out, vsync > 0 ? vsync : 8333333);
        AParcel_writeInt32(out, xr > 0 ? xr : 2560);
        AParcel_writeInt32(out, yr > 0 ? yr : 1600);
        AParcel_writeFloat(out, xdpi > 0 ? xdpi : 243.5f);
        AParcel_writeFloat(out, ydpi > 0 ? ydpi : 243.5f);
        AParcel_writeInt32(out, ptype);
        AParcel_writeBool(out, yuv != 0);
    } else {
        AParcel_writeInt32(out, (idx == 1) ? 16666666 : 8333333);
        AParcel_writeInt32(out, 2560);
        AParcel_writeInt32(out, 1600);
        AParcel_writeFloat(out, 243.5f);
        AParcel_writeFloat(out, 243.5f);
        AParcel_writeInt32(out, 1);
        AParcel_writeBool(out, false);
    }
    aidl_parcel_end(out, pos);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    uint8_t ob[256]; uint32_t olen = 0;
    switch (code) {
    case 0x01: { /* isDisplayConnected(dispType) -> op 0x00 */
        int32_t t = 0; AParcel_readInt32(in, &t);
        bool conn = (t == 0);
        if (dc_perform(0x00, &t, 4, ob, sizeof(ob), &olen) == 0 && olen >= 1) conn = (ob[0] != 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, conn);
    }
    case 0x02:   /* setDisplayStatus(t, st) -> op 0x01 */
    case 0x03:   /* configureDynRefreshRate(op, rate) -> op 0x02 */
    case 0x06:   /* setActiveConfig(t, idx) -> op 0x05 */
    case 0x0a:   /* minHdcpEncryptionLevelChanged(t, lvl) -> op 0x09 */
    case 0x18:   /* setPowerMode(disp, mode) -> op 0x17 */
    case 0x27: { /* setQsyncMode(disp, mode) -> op 0x24 (0x26 is setCWBOutputBuffer!) */
        int32_t a[2] = {0, 0};
        AParcel_readInt32(in, &a[0]); AParcel_readInt32(in, &a[1]);
        if (code == 0x06 && a[0] == 0) g_active_cfg = a[1];
        uint32_t op = (code == 0x27) ? 0x24 : (code - 1);
        dc_perform(op, a, 8, NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x04: { /* getConfigCount(t) -> op 0x03 */
        int32_t t = 0; uint32_t cnt = 2;
        AParcel_readInt32(in, &t);
        if (dc_perform(0x03, &t, 4, ob, sizeof(ob), &olen) == 0 && olen >= 4) memcpy(&cnt, ob, 4);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, (int32_t)cnt);
    }
    case 0x05: { /* getActiveConfig(t) -> op 0x04 */
        int32_t t = 0; uint32_t cfg = (uint32_t)g_active_cfg;
        AParcel_readInt32(in, &t);
        if (dc_perform(0x04, &t, 4, ob, sizeof(ob), &olen) == 0 && olen >= 4) memcpy(&cfg, ob, 4);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, (int32_t)cfg);
    }
    case 0x07: { /* getDisplayAttributes(idx, t) -> op 0x06 */
        int32_t a[2] = {0, 0};
        AParcel_readInt32(in, &a[0]); AParcel_readInt32(in, &a[1]);
        int32_t ok = dc_perform(0x06, a, 8, ob, sizeof(ob), &olen);
        aidl_write_ok(out);
        write_dagu_attrs(out, a[0], ok == 0 ? ob : NULL, olen);
        return STATUS_OK;
    }
    case 0x08: { /* setPanelBrightness(lv) -> op 0x07 + sysfs fallback */
        int32_t lv = 0; AParcel_readInt32(in, &lv);
        if (dc_perform(0x07, &lv, 4, NULL, 0, NULL) != 0 && lv >= 0) {
            char buf[32]; snprintf(buf, sizeof(buf), "%d", lv);
            sysfs_write_str("/sys/class/backlight/panel0-backlight/brightness", buf);
        }
        return aidl_write_ok(out);
    }
    case 0x09: { /* getPanelBrightness() -> op 0x08 + sysfs fallback */
        int32_t lv = 500;
        if (dc_perform(0x08, NULL, 0, ob, sizeof(ob), &olen) == 0 && olen >= 4)
            memcpy(&lv, ob, 4);
        else
            sysfs_read_int("/sys/class/backlight/panel0-backlight/brightness", &lv);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, lv);
    }
    case 0x0b: dc_perform(0x0a, NULL, 0, NULL, 0, NULL); return aidl_write_ok(out); /* refreshScreen */
    case 0x0c: { /* controlPartialUpdate(t, en) -> op 0x0b */
        struct { int32_t t; uint8_t en; } __attribute__((packed)) p = {0, 0};
        bool en = false;
        int32_t t_in = 0; AParcel_readInt32(in, &t_in); AParcel_readBool(in, &en); p.t = t_in; p.en = en ? 1 : 0;
        dc_perform(0x0b, &p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x0d: { /* toggleScreenUpdate(en) -> op 0x0c */
        bool en = true; AParcel_readBool(in, &en);
        uint8_t b1 = en ? 1 : 0;
        dc_perform(0x0c, &b1, 1, NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x0e: { int32_t ms = 0; AParcel_readInt32(in, &ms); dc_perform(0x0d, &ms, 4, NULL, 0, NULL); return aidl_write_ok(out); }
    case 0x0f: { /* getHDRCapabilities -> op 0x0e */
        int32_t t = 0; AParcel_readInt32(in, &t);
        dc_perform(0x0e, &t, 4, ob, sizeof(ob), &olen);
        aidl_write_ok(out);
        int32_t pos = aidl_nullable_parcel_begin(out);
        static const int32_t types[3] = {1 /* DOLBY_VISION */, 2 /* HDR10 */, 3 /* HLG */};
        aidl_write_i32s_nonnull(out, types, 3);
        AParcel_writeFloat(out, 500.0f); /* maxLuminance */
        AParcel_writeFloat(out, 250.0f); /* maxAverageLuminance */
        aidl_parcel_end(out, pos);
        return STATUS_OK;
    }
    case 0x10: { int32_t s = 0; AParcel_readInt32(in, &s); dc_perform(0x0f, &s, 4, NULL, 0, NULL); return aidl_write_ok(out); }
    case 0x11: { /* displayBWTransactionPending -> op 0x10 */
        bool pend = false;
        if (dc_perform(0x10, NULL, 0, ob, sizeof(ob), &olen) == 0 && olen >= 1) pend = (ob[0] != 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, pend);
    }
    case 0x12: { /* setDisplayAnimating(id, en) -> op 0x11 */
        struct { uint64_t id; uint8_t en; } __attribute__((packed)) p = {0, 0};
        int64_t id = 0; bool en = false;
        AParcel_readInt64(in, &id); AParcel_readBool(in, &en);
        p.id = (uint64_t)id; p.en = en ? 1 : 0;
        dc_perform(0x11, &p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x13: { /* controlIdlePowerCollapse(en, sync) -> op 0x12 */
        bool e1 = false, e2 = false;
        AParcel_readBool(in, &e1); AParcel_readBool(in, &e2);
        uint8_t p[2] = { e1 ? 1 : 0, e2 ? 1 : 0 };
        dc_perform(0x12, p, 2, NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x14: { /* getWriteBackCapabilities -> op 0x13 */
        bool sup = false;
        if (dc_perform(0x13, NULL, 0, ob, sizeof(ob), &olen) == 0 && olen >= 1) sup = (ob[0] != 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, sup);
    }
    case 0x15: { /* setDisplayDppsAdROI(7 ints) -> op 0x14 */
        int32_t p[7] = {0};
        for (int i = 0; i < 7; i++) AParcel_readInt32(in, &p[i]);
        dc_perform(0x14, p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x16: dc_perform(0x15, NULL, 0, NULL, 0, NULL); return aidl_write_ok(out);
    case 0x17: dc_perform(0x16, NULL, 0, NULL, 0, NULL); return aidl_write_ok(out);
    case 0x19: /* isPowerModeOverrideSupported -> op 0x18 */
    case 0x1a: /* isHDRSupported -> op 0x19 */
    case 0x1b: /* isWCGSupported -> op 0x1a */
    case 0x20: { /* isBuiltInDisplay -> op 0x1f */
        int32_t id = 0; AParcel_readInt32(in, &id);
        bool v = (code == 0x1a || code == 0x1b) ? true : (code == 0x20 ? (id == 0) : false);
        if (dc_perform(code - 1, &id, 4, ob, sizeof(ob), &olen) == 0 && olen >= 1) v = (ob[0] != 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, v);
    }
    case 0x1c: { /* setLayerAsMask(disp, layer) -> op 0x1b */
        struct { uint32_t d; uint64_t l; } __attribute__((packed)) p = {0, 0};
        int32_t d = 0; int64_t l = 0;
        AParcel_readInt32(in, &d); AParcel_readInt64(in, &l);
        p.d = (uint32_t)d; p.l = (uint64_t)l;
        dc_perform(0x1b, &p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x1d: { /* getDebugProperty -> op 0x1c + prop fallback */
        aidl_str_t k; char val[128] = {0};
        aidl_read_str(in, &k);
        if (k.buf) {
            if (dc_perform(0x1c, k.buf, (uint32_t)strlen(k.buf) + 1, ob, sizeof(ob) - 1, &olen) == 0 && olen > 0) {
                ob[olen] = '\0';
                strncpy(val, (const char *)ob, sizeof(val) - 1);
            } else {
                __system_property_get(k.buf, val);
            }
        }
        aidl_free_str(&k);
        aidl_write_ok(out);
        return aidl_write_str(out, val);
    }
    case 0x1e: { /* getActiveBuiltinDisplayAttributes -> op 0x1d */
        int32_t ok = dc_perform(0x1d, NULL, 0, ob, sizeof(ob), &olen);
        aidl_write_ok(out);
        write_dagu_attrs(out, g_active_cfg, ok == 0 ? ob : NULL, olen);
        return STATUS_OK;
    }
    case 0x1f: { /* setPanelLuminanceAttributes -> op 0x1e */
        struct { int32_t d; float mn; float mx; } __attribute__((packed)) p = {0, 0, 0};
        int32_t d_in = 0; float mn_in = 0, mx_in = 0; AParcel_readInt32(in, &d_in); AParcel_readFloat(in, &mn_in); AParcel_readFloat(in, &mx_in); p.d = d_in; p.mn = mn_in; p.mx = mx_in;
        dc_perform(0x1e, &p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x21: { /* isAsyncVDSCreationSupported -> op 0x26 */
        bool v = true;
        if (dc_perform(0x26, NULL, 0, ob, sizeof(ob), &olen) == 0 && olen >= 1) v = (ob[0] != 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, v);
    }
    case 0x23: { /* getSupportedDSIBitClks -> op 0x21 */
        int32_t d = 0; AParcel_readInt32(in, &d);
        if (dc_perform(0x21, &d, 4, ob, sizeof(ob), &olen) == 0 && olen >= 8) {
            aidl_write_ok(out);
            return aidl_write_i64s_nonnull(out, (const int64_t *)ob, (int32_t)(olen / 8));
        }
        aidl_write_ok(out);
        return aidl_write_i64s_nonnull(out, NULL, 0);
    }
    case 0x24: { /* getDSIClk -> op 0x22 */
        int32_t d = 0; int64_t clk = 0; AParcel_readInt32(in, &d);
        if (dc_perform(0x22, &d, 4, ob, sizeof(ob), &olen) == 0 && olen >= 8) memcpy(&clk, ob, 8);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, clk);
    }
    case 0x25: { /* setDSIClk -> op 0x23 */
        struct { uint32_t d; uint64_t c; } __attribute__((packed)) p = {0, 0};
        int32_t d = 0; int64_t c = 0;
        AParcel_readInt32(in, &d); AParcel_readInt64(in, &c);
        p.d = (uint32_t)d; p.c = (uint64_t)c;
        dc_perform(0x23, &p, sizeof(p), NULL, 0, NULL);
        return aidl_write_ok(out);
    }
    case 0x26: /* setCWBOutputBuffer */
    case 0x22: /* createVirtualDisplay */
    case 0x2b: /* sendTUIEvent */
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    case 0x28: { /* isSmartPanelConfig(int, int) -> bool */
        int32_t d = 0, c = 0; AParcel_readInt32(in, &d); AParcel_readInt32(in, &c);
        aidl_write_ok(out);
        return AParcel_writeBool(out, false);
    }
    case 0x29: { /* isRotatorSupportedFormat(int, bool) -> bool */
        int32_t f = 0; bool ubwc = false; AParcel_readInt32(in, &f); AParcel_readBool(in, &ubwc);
        aidl_write_ok(out);
        return AParcel_writeBool(out, false);
    }
    case 0x2a: /* controlQsyncCallback(bool) */
    case 0x2f: /* controlIdleStatusCallback(bool) */
    case 0x32: /* setCameraSmoothInfo(op, fps) */
    case 0x34: /* unRegisterCallback(long) */
    case 0x35: /* notifyDisplayIdleState(int[]) */
    case 0x36: /* setClientUp() */
    case 0x3d: /* setContentFps(str, int) */
        return aidl_write_ok(out);
    case 0x2c: { /* getDisplayHwId(int) -> int */
        int32_t d = 0; AParcel_readInt32(in, &d);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, d);
    }
    case 0x2d: { /* getSupportedDisplayRefreshRates(DisplayType) -> int[] */
        int32_t d = 0; AParcel_readInt32(in, &d);
        static const int32_t rates[2] = {60, 120};
        aidl_write_ok(out);
        return aidl_write_i32s_nonnull(out, rates, 2);
    }
    case 0x2e: /* isRCSupported(int) -> bool */
    case 0x38: { /* isCacV2Supported(int) -> bool */
        int32_t d = 0; AParcel_readInt32(in, &d);
        aidl_write_ok(out);
        return AParcel_writeBool(out, false);
    }
    case 0x30: { /* isSupportedConfigSwitch(int, int) -> bool */
        int32_t d = 0, c = 0; AParcel_readInt32(in, &d); AParcel_readInt32(in, &c);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 0x31: { /* getDisplayType(long physicalId) -> DisplayType */
        int64_t pid = 0; AParcel_readInt64(in, &pid);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0 /* PRIMARY */);
    }
    case 0x33: { /* registerCallback(IDisplayConfigCallback) -> long */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        if (cb) AIBinder_decStrong(cb);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, 1);
    }
    case 0x37: { /* getDisplayPortId(int) -> int */
        int32_t d = 0; AParcel_readInt32(in, &d);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }
    case 0x3c: dc_perform(0x31, NULL, 0, NULL, 0, NULL); return aidl_write_ok(out); /* allowIdleFallback */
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
    ALOGI(TAG, "Registered %s/default (v%d -> display.config@2.0) st=%d", IFACE, I_VER, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

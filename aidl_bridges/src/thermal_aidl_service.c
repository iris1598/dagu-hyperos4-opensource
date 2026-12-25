#include "bionic_bridge.h"

#define MY_NAN (__builtin_nanf(""))
#define MY_ISNAN(x) ((x) != (x))

#define TAG "thermal-aidl-bridge"
#define IFACE "android.hardware.thermal.IThermal"
#define CB_IFACE "android.hardware.thermal.IThermalChangedCallback"
#define I_VER 3
#define I_HASH "4c4fc474c40b64963eb8d78b713b1095fecd72f0"

/* TemperatureType */
enum {
    TT_CPU = 0, TT_GPU = 1, TT_BATTERY = 2, TT_SKIN = 3, TT_USB_PORT = 4,
    TT_PA = 5, TT_BCL_V = 6, TT_BCL_I = 7, TT_BCL_P = 8, TT_NPU = 9,
    TT_DISPLAY = 11, TT_SOC = 13, TT_WIFI = 14, TT_CAMERA = 15
};
/* CoolingType */
enum {
    CT_FAN = 0, CT_BATTERY = 1, CT_CPU = 2, CT_GPU = 3, CT_MODEM = 4,
    CT_NPU = 5, CT_COMPONENT = 6, CT_DISPLAY = 9
};
/* ThrottlingSeverity */
enum {
    SEV_NONE = 0, SEV_LIGHT = 1, SEV_MODERATE = 2, SEV_SEVERE = 3,
    SEV_CRITICAL = 4, SEV_EMERGENCY = 5, SEV_SHUTDOWN = 6
};

typedef struct {
    int32_t type;
    char name[64];
    char path[160];
    float scale; /* divide raw int by scale to get Celsius */
    float hot[7];
    int32_t last_sev;
} tzone_t;

typedef struct {
    int32_t type;
    char name[64];
    char path[160];
} cdev_t;

typedef struct {
    AIBinder *cb;
    bool has_type;
    int32_t type;
} tcb_t;

#define MAX_ZONES 64
#define MAX_CDEVS 32
#define MAX_CBS   16

static tzone_t g_zones[MAX_ZONES];
static int g_nzones = 0;
static cdev_t g_cdevs[MAX_CDEVS];
static int g_ncdevs = 0;

static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;
static tcb_t g_cbs[MAX_CBS];
static AIBinder_Class *g_cb_cls = NULL;

static void set_default_thresholds(tzone_t *z) {
    float nanv = MY_NAN;
    z->hot[0] = nanv;
    if (z->type == TT_SKIN) {
        z->hot[1] = 39.0f; z->hot[2] = 42.0f; z->hot[3] = 45.0f;
        z->hot[4] = 49.0f; z->hot[5] = 53.0f; z->hot[6] = 58.0f;
    } else if (z->type == TT_BATTERY) {
        z->hot[1] = 41.0f; z->hot[2] = 43.0f; z->hot[3] = 46.0f;
        z->hot[4] = 50.0f; z->hot[5] = 55.0f; z->hot[6] = 60.0f;
    } else if (z->type == TT_USB_PORT) {
        z->hot[1] = 48.0f; z->hot[2] = 52.0f; z->hot[3] = 56.0f;
        z->hot[4] = 60.0f; z->hot[5] = 65.0f; z->hot[6] = 70.0f;
    } else {
        z->hot[1] = 75.0f; z->hot[2] = 82.0f; z->hot[3] = 88.0f;
        z->hot[4] = 95.0f; z->hot[5] = 102.0f; z->hot[6] = 110.0f;
    }
}

static int classify_zone(const char *t) {
    if (!t || !t[0]) return -1;
    /* Skip step/limits pseudo-zones */
    if (strstr(t, "-step") || strstr(t, "-lvl")) return -1;
    if (!strncmp(t, "cpu-", 4) || !strncmp(t, "cpuss", 5) || !strncmp(t, "apc", 3)) return TT_CPU;
    if (!strncmp(t, "gpuss", 5) || strstr(t, "gpu")) return TT_GPU;
    if (!strcmp(t, "battery") || !strcmp(t, "bms")) return TT_BATTERY;
    if (strstr(t, "quiet-therm") || strstr(t, "xo-therm") || strstr(t, "skin") || strstr(t, "board")) return TT_SKIN;
    if (strstr(t, "usb") || strstr(t, "conn-therm")) return TT_USB_PORT;
    if (strstr(t, "npu")) return TT_NPU;
    if (strstr(t, "camera")) return TT_CAMERA;
    if (strstr(t, "cwlan") || strstr(t, "wifi")) return TT_WIFI;
    if (strstr(t, "aoss") || strstr(t, "ddr") || strstr(t, "video") || strstr(t, "soc")) return TT_SOC;
    return -1;
}

static int classify_cdev(const char *t) {
    if (!t || !t[0]) return CT_COMPONENT;
    if (strstr(t, "cpu")) return CT_CPU;
    if (strstr(t, "devfreq") || strstr(t, "gpu")) return CT_GPU;
    if (strstr(t, "batt") || strstr(t, "chg") || strstr(t, "charge")) return CT_BATTERY;
    if (strstr(t, "panel") || strstr(t, "lcd") || strstr(t, "disp")) return CT_DISPLAY;
    if (strstr(t, "npu")) return CT_NPU;
    if (strstr(t, "modem")) return CT_MODEM;
    return CT_COMPONENT;
}

static void add_zone(int32_t type, const char *name, const char *path, float scale) {
    if (g_nzones >= MAX_ZONES) return;
    tzone_t *z = &g_zones[g_nzones++];
    memset(z, 0, sizeof(*z));
    z->type = type;
    strncpy(z->name, name, sizeof(z->name) - 1);
    strncpy(z->path, path, sizeof(z->path) - 1);
    z->scale = scale;
    z->last_sev = SEV_NONE;
    set_default_thresholds(z);
}

static void discover_thermal(void) {
    bool has_skin = false, has_batt = false;
    DIR *d = opendir("/sys/class/thermal");
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (!strncmp(de->d_name, "thermal_zone", 12) && g_nzones < MAX_ZONES - 2) {
                char tp[160], val[160], tname[64] = {0};
                snprintf(tp, sizeof(tp), "/sys/class/thermal/%s/type", de->d_name);
                snprintf(val, sizeof(val), "/sys/class/thermal/%s/temp", de->d_name);
                if (sysfs_read_str(tp, tname, sizeof(tname)) > 0) {
                    int tt = classify_zone(tname);
                    if (tt >= 0) {
                        /* Verify readable once */
                        int64_t raw = 0;
                        if (sysfs_read_i64(val, &raw) == 0) {
                            float sc = (raw > 1000 || raw < -1000) ? 1000.0f : 1.0f;
                            add_zone(tt, tname, val, sc);
                            if (tt == TT_SKIN) has_skin = true;
                            if (tt == TT_BATTERY) has_batt = true;
                        }
                    }
                }
            } else if (!strncmp(de->d_name, "cooling_device", 14) && g_ncdevs < MAX_CDEVS) {
                char tp[160], cp[160], cname[64] = {0};
                snprintf(tp, sizeof(tp), "/sys/class/thermal/%s/type", de->d_name);
                snprintf(cp, sizeof(cp), "/sys/class/thermal/%s/cur_state", de->d_name);
                if (sysfs_read_str(tp, cname, sizeof(cname)) > 0) {
                    cdev_t *c = &g_cdevs[g_ncdevs++];
                    memset(c, 0, sizeof(*c));
                    c->type = classify_cdev(cname);
                    strncpy(c->name, cname, sizeof(c->name) - 1);
                    strncpy(c->path, cp, sizeof(c->path) - 1);
                }
            }
        }
        closedir(d);
    }
    if (!has_skin) {
        int64_t raw = 0;
        if (sysfs_read_i64("/sys/class/thermal/thermal_message/board_sensor_temp", &raw) == 0) {
            add_zone(TT_SKIN, "skin-board", "/sys/class/thermal/thermal_message/board_sensor_temp",
                     (raw > 1000 || raw < -1000) ? 1000.0f : 1.0f);
            has_skin = true;
        }
    }
    if (!has_batt) {
        int64_t raw = 0;
        if (sysfs_read_i64("/sys/class/power_supply/battery/temp", &raw) == 0) {
            add_zone(TT_BATTERY, "battery", "/sys/class/power_supply/battery/temp", 10.0f);
            has_batt = true;
        }
    }
    if (!has_skin && has_batt) {
        /* Safe fallback so SKIN queries always have a valid sensor */
        add_zone(TT_SKIN, "skin-batt", "/sys/class/power_supply/battery/temp", 10.0f);
    }
    ALOGI(TAG, "Discovered %d thermal zones and %d cooling devices", g_nzones, g_ncdevs);
}

static float read_zone_temp(const tzone_t *z) {
    int64_t raw = 0;
    if (sysfs_read_i64(z->path, &raw) != 0) return MY_NAN;
    float sc = z->scale;
    if (sc == 1.0f && (raw > 1000 || raw < -1000)) sc = 1000.0f;
    return (float)raw / sc;
}

static int32_t compute_severity(const tzone_t *z, float temp) {
    if (MY_ISNAN(temp)) return SEV_NONE;
    int32_t sev = SEV_NONE;
    for (int i = 1; i <= 6; i++) {
        if (!MY_ISNAN(z->hot[i]) && temp >= z->hot[i]) sev = i;
    }
    return sev;
}

static void write_temperature(AParcel *out, const tzone_t *z, float temp, int32_t sev) {
    int32_t pos = aidl_nullable_parcel_begin(out);
    AParcel_writeInt32(out, z->type);
    aidl_write_str(out, z->name);
    AParcel_writeFloat(out, temp);
    AParcel_writeInt32(out, sev);
    aidl_parcel_end(out, pos);
}

static void write_threshold(AParcel *out, const tzone_t *z) {
    float cold[7] = { MY_NAN, MY_NAN, MY_NAN, MY_NAN, MY_NAN, MY_NAN, MY_NAN };
    int32_t pos = aidl_nullable_parcel_begin(out);
    AParcel_writeInt32(out, z->type);
    aidl_write_str(out, z->name);
    AParcel_writeFloatArray(out, z->hot, 7);
    AParcel_writeFloatArray(out, cold, 7);
    aidl_parcel_end(out, pos);
}

static void write_cooling_device(AParcel *out, const cdev_t *c) {
    int64_t val = 0;
    sysfs_read_i64(c->path, &val);
    int32_t pos = aidl_nullable_parcel_begin(out);
    AParcel_writeInt32(out, c->type);
    aidl_write_str(out, c->name);
    AParcel_writeInt64(out, val);
    AParcel_writeInt64(out, 0); /* powerLimitMw (V3) */
    AParcel_writeInt64(out, 0); /* powerMw (V3) */
    AParcel_writeInt64(out, 0); /* timeWindowMs (V3) */
    aidl_parcel_end(out, pos);
}

static binder_status_t notify_one_cb(AIBinder *cb, const tzone_t *z, float temp, int32_t sev) {
    if (!cb) return STATUS_OK;
    bridge_cb_associate(cb, &g_cb_cls, CB_IFACE);
    AParcel *in = NULL, *rep = NULL;
    binder_status_t st = AIBinder_prepareTransaction(cb, &in);
    if (st != STATUS_OK || !in) return st;
    /* Temperature non-null parcelable */
    write_temperature(in, z, temp, sev);
    st = AIBinder_transact(cb, 1, &in, &rep, FLAG_ONEWAY);
    if (rep) AParcel_delete(rep);
    return st;
}

static void *thermal_poll_thread(void *arg) {
    (void)arg;
    for (;;) {
        sleep(5);
        for (int i = 0; i < g_nzones; i++) {
            float temp = read_zone_temp(&g_zones[i]);
            int32_t sev = compute_severity(&g_zones[i], temp);
            if (sev != g_zones[i].last_sev) {
                g_zones[i].last_sev = sev;
                AIBinder *snap[MAX_CBS];
                int nsnap = 0;
                pthread_mutex_lock(&g_cb_lock);
                for (int j = 0; j < MAX_CBS; j++) {
                    if (g_cbs[j].cb && (!g_cbs[j].has_type || g_cbs[j].type == g_zones[i].type)) {
                        AIBinder_incStrong(g_cbs[j].cb);
                        snap[nsnap++] = g_cbs[j].cb;
                    }
                }
                pthread_mutex_unlock(&g_cb_lock);

                AIBinder *dead[MAX_CBS];
                int ndead = 0;
                for (int j = 0; j < nsnap; j++) {
                    if (notify_one_cb(snap[j], &g_zones[i], temp, sev) == STATUS_DEAD_OBJECT) {
                        dead[ndead++] = snap[j];
                    }
                }

                if (ndead > 0) {
                    AIBinder *to_drop[MAX_CBS];
                    int ndrop = 0;
                    pthread_mutex_lock(&g_cb_lock);
                    for (int d = 0; d < ndead; d++) {
                        for (int j = 0; j < MAX_CBS; j++) {
                            if (g_cbs[j].cb == dead[d]) {
                                to_drop[ndrop++] = g_cbs[j].cb;
                                g_cbs[j].cb = NULL;
                            }
                        }
                    }
                    pthread_mutex_unlock(&g_cb_lock);
                    for (int j = 0; j < ndrop; j++) AIBinder_decStrong(to_drop[j]);
                }
                for (int j = 0; j < nsnap; j++) AIBinder_decStrong(snap[j]);
            }
        }
    }
    return NULL;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1:   /* getCoolingDevices() */
    case 2: { /* getCoolingDevicesWithType(CoolingType) */
        int32_t ft = -1;
        if (code == 2) AParcel_readInt32(in, &ft);
        int32_t cnt = 0;
        for (int i = 0; i < g_ncdevs; i++) if (code == 1 || g_cdevs[i].type == ft) cnt++;
        aidl_write_ok(out);
        AParcel_writeInt32(out, cnt);
        for (int i = 0; i < g_ncdevs; i++) {
            if (code == 1 || g_cdevs[i].type == ft) write_cooling_device(out, &g_cdevs[i]);
        }
        return STATUS_OK;
    }
    case 3:   /* getTemperatures() */
    case 4: { /* getTemperaturesWithType(TemperatureType) */
        int32_t ft = -1;
        if (code == 4) AParcel_readInt32(in, &ft);
        int32_t cnt = 0;
        for (int i = 0; i < g_nzones; i++) if (code == 3 || g_zones[i].type == ft) cnt++;
        aidl_write_ok(out);
        AParcel_writeInt32(out, cnt);
        for (int i = 0; i < g_nzones; i++) {
            if (code == 3 || g_zones[i].type == ft) {
                float t = read_zone_temp(&g_zones[i]);
                write_temperature(out, &g_zones[i], t, compute_severity(&g_zones[i], t));
            }
        }
        return STATUS_OK;
    }
    case 5:   /* getTemperatureThresholds() */
    case 6: { /* getTemperatureThresholdsWithType(TemperatureType) */
        int32_t ft = -1;
        if (code == 6) AParcel_readInt32(in, &ft);
        int32_t cnt = 0;
        for (int i = 0; i < g_nzones; i++) if (code == 5 || g_zones[i].type == ft) cnt++;
        aidl_write_ok(out);
        AParcel_writeInt32(out, cnt);
        for (int i = 0; i < g_nzones; i++) {
            if (code == 5 || g_zones[i].type == ft) write_threshold(out, &g_zones[i]);
        }
        return STATUS_OK;
    }
    case 7:   /* registerThermalChangedCallback(cb) */
    case 8: { /* registerThermalChangedCallbackWithType(cb, type) */
        AIBinder *cb = NULL; int32_t ft = -1;
        AParcel_readStrongBinder(in, &cb);
        if (code == 8) AParcel_readInt32(in, &ft);
        if (!cb) return aidl_write_ex(out, EX_ILLEGAL_ARGUMENT);
        bridge_cb_associate(cb, &g_cb_cls, CB_IFACE);
        pthread_mutex_lock(&g_cb_lock);
        bool stored = false;
        for (int i = 0; i < MAX_CBS; i++) {
            if (g_cbs[i].cb == cb) {
                g_cbs[i].has_type = (code == 8);
                g_cbs[i].type = ft;
                stored = false; /* already owns ref */
                goto reg_done;
            }
        }
        for (int i = 0; i < MAX_CBS; i++) {
            if (!g_cbs[i].cb) {
                g_cbs[i].cb = cb;
                g_cbs[i].has_type = (code == 8);
                g_cbs[i].type = ft;
                stored = true;
                break;
            }
        }
    reg_done:
        pthread_mutex_unlock(&g_cb_lock);
        if (!stored) AIBinder_decStrong(cb);
        return aidl_write_ok(out);
    }
    case 9: { /* unregisterThermalChangedCallback(cb) */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        if (cb) {
            pthread_mutex_lock(&g_cb_lock);
            for (int i = 0; i < MAX_CBS; i++) {
                if (g_cbs[i].cb == cb) {
                    AIBinder_decStrong(g_cbs[i].cb);
                    g_cbs[i].cb = NULL;
                }
            }
            pthread_mutex_unlock(&g_cb_lock);
            AIBinder_decStrong(cb);
        }
        return aidl_write_ok(out);
    }
    case 10: { /* registerCoolingDeviceChangedCallbackWithType(cb, type) */
        AIBinder *cb = NULL; int32_t ft = 0;
        AParcel_readStrongBinder(in, &cb); AParcel_readInt32(in, &ft);
        if (cb) AIBinder_decStrong(cb);
        return aidl_write_ok(out);
    }
    case 11: { /* unregisterCoolingDeviceChangedCallback(cb) */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        if (cb) AIBinder_decStrong(cb);
        return aidl_write_ok(out);
    }
    case 12: { /* forecastSkinTemperature(forecastSeconds) -> float */
        int32_t secs = 0;
        AParcel_readInt32(in, &secs);
        float skin = MY_NAN;
        for (int i = 0; i < g_nzones; i++) {
            if (g_zones[i].type == TT_SKIN) { skin = read_zone_temp(&g_zones[i]); break; }
        }
        aidl_write_ok(out);
        return AParcel_writeFloat(out, skin);
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    ALOGI(TAG, "Starting %s V%d (dynamic /sys/class/thermal AIDL HAL)", IFACE, I_VER);
    discover_thermal();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    if (!b) return 1;
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE "/default");
    ALOGI(TAG, "Registered %s/default (v%d) st=%d", IFACE, I_VER, st);
    pthread_t th;
    if (pthread_create(&th, NULL, thermal_poll_thread, NULL) == 0) pthread_detach(th);
    ABinderProcess_joinThreadPool();
    return 0;
}

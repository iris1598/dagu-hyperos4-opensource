#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "health-aidl-bridge"
#define IFACE_HEALTH "android.hardware.health.IHealth"
#define I_VER 2
#define I_HASH "d92c40b74b56341959d2ad70271145fdbd70b5c7"

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int32_t g_charging_policy = 1; /* DEFAULT */

#define MAX_CBS 16
static AIBinder *g_cbs[MAX_CBS];
static AIBinder_Class *g_cb_cls = NULL;
#define IFACE_HEALTH_CB "android.hardware.health.IHealthInfoCallback"

static bool ps_online(const char *name) {
    char p[128];
    int32_t v = 0;
    snprintf(p, sizeof(p), "/sys/class/power_supply/%s/online", name);
    return (sysfs_read_int(p, &v) == 0 && v > 0);
}

static int32_t map_status(const char *s) {
    if (!strcmp(s, "Charging")) return 2;
    if (!strcmp(s, "Discharging")) return 3;
    if (!strcmp(s, "Not charging")) return 4;
    if (!strcmp(s, "Full")) return 5;
    return 1; /* UNKNOWN */
}

static int32_t map_health(const char *s) {
    if (!strcmp(s, "Good")) return 2;
    if (!strcmp(s, "Overheat")) return 3;
    if (!strcmp(s, "Dead")) return 4;
    if (!strcmp(s, "Over voltage")) return 5;
    if (!strcmp(s, "Unspecified failure")) return 6;
    if (!strcmp(s, "Cold")) return 7;
    return 1;
}

static void write_battery_health_data(AParcel *out) {
    int32_t pos = aidl_parcel_begin(out);
    int32_t soh = 100;
    if (sysfs_read_int("/sys/class/power_supply/bms/soh", &soh) != 0) soh = 100;
    if (soh < 0 || soh > 100) soh = 100;
    AParcel_writeInt64(out, 0);            /* batteryManufacturingDateSeconds */
    AParcel_writeInt64(out, 0);            /* batteryFirstUsageSeconds */
    AParcel_writeInt64(out, (int64_t)soh); /* batteryStateOfHealth (int64 in V2/V5) */
    AParcel_writeString(out, "", 0);       /* batterySerialNumber */
    AParcel_writeInt32(out, 0);            /* batteryPartStatus = UNSUPPORTED */
    aidl_parcel_end(out, pos);
}

static void write_health_info(AParcel *out) {
    int32_t pos = aidl_parcel_begin(out);
    char buf[64] = {0}, tech[64] = "Li-poly";
    int32_t present = 1, level = 50, v_uv = 4000000, temp = 300;
    int32_t cur_ua = 0, cur_avg_ua = 0, chg_cnt = 0, full_uah = 8600000;
    int32_t cycles = 0, max_curr = 0, max_volt = 0;

    bool ac = ps_online("ac") || ps_online("dc");
    bool usb = false;
    bool wireless = ps_online("wireless");
    if (ps_online("usb")) {
        char rtype[64] = {0};
        if (sysfs_read_str("/sys/class/power_supply/usb/real_type", rtype, sizeof(rtype)) <= 0)
            sysfs_read_str("/sys/class/power_supply/usb/type", rtype, sizeof(rtype));
        if (!strcmp(rtype, "USB") || !strcmp(rtype, "USB_CDP"))
            usb = true;
        else
            ac = true; /* USB_DCP, USB_HVDCP*, USB_PD, USB_PD_DRP, etc. */
    }

    sysfs_read_int("/sys/class/power_supply/battery/present", &present);
    sysfs_read_int("/sys/class/power_supply/battery/capacity", &level);
    if (sysfs_read_int("/sys/class/power_supply/battery/voltage_now", &v_uv) != 0) v_uv = 4000000;
    int32_t v_mv = (v_uv > 100000) ? (v_uv / 1000) : v_uv;
    sysfs_read_int("/sys/class/power_supply/battery/temp", &temp);
    sysfs_read_int("/sys/class/power_supply/battery/current_now", &cur_ua);
    if (sysfs_read_int("/sys/class/power_supply/battery/current_avg", &cur_avg_ua) != 0) cur_avg_ua = cur_ua;
    sysfs_read_int("/sys/class/power_supply/battery/charge_counter", &chg_cnt);
    if (sysfs_read_int("/sys/class/power_supply/battery/charge_full", &full_uah) != 0) full_uah = 8600000;
    if (sysfs_read_int("/sys/class/power_supply/battery/cycle_count", &cycles) != 0)
        sysfs_read_int("/sys/class/power_supply/bms/cycle_count", &cycles);
    sysfs_read_int("/sys/class/power_supply/usb/current_max", &max_curr);
    sysfs_read_int("/sys/class/power_supply/usb/voltage_max", &max_volt);

    int32_t status = 1, health = 2;
    if (sysfs_read_str("/sys/class/power_supply/battery/status", buf, sizeof(buf)) > 0) status = map_status(buf);
    if (sysfs_read_str("/sys/class/power_supply/battery/health", buf, sizeof(buf)) > 0) health = map_health(buf);
    sysfs_read_str("/sys/class/power_supply/battery/technology", tech, sizeof(tech));

    /* Exact android.hardware.health.HealthInfo V2 field order */
    AParcel_writeBool(out, ac);
    AParcel_writeBool(out, usb);
    AParcel_writeBool(out, wireless);
    AParcel_writeBool(out, false);              /* chargerDockOnline */
    AParcel_writeInt32(out, max_curr);          /* maxChargingCurrentMicroamps */
    AParcel_writeInt32(out, max_volt);          /* maxChargingVoltageMicrovolts */
    AParcel_writeInt32(out, status);            /* batteryStatus */
    AParcel_writeInt32(out, health);            /* batteryHealth */
    AParcel_writeBool(out, present != 0);       /* batteryPresent */
    AParcel_writeInt32(out, level);             /* batteryLevel */
    AParcel_writeInt32(out, v_mv);              /* batteryVoltageMillivolts */
    AParcel_writeInt32(out, temp);              /* batteryTemperatureTenthsCelsius */
    AParcel_writeInt32(out, cur_ua);            /* batteryCurrentMicroamps */
    AParcel_writeInt32(out, cycles);            /* batteryCycleCount */
    AParcel_writeInt32(out, full_uah);          /* batteryFullChargeUah */
    AParcel_writeInt32(out, chg_cnt);           /* batteryChargeCounterUah */
    aidl_write_str(out, tech);                  /* batteryTechnology */
    AParcel_writeInt32(out, cur_avg_ua);        /* batteryCurrentAverageMicroamps */
    AParcel_writeInt32(out, 0);                 /* diskStats[] empty array */
    AParcel_writeInt32(out, 0);                 /* storageInfos[] empty array */
    AParcel_writeInt32(out, 0);                 /* batteryCapacityLevel = UNSUPPORTED */
    AParcel_writeInt64(out, 0);                 /* batteryChargeTimeToFullNowSeconds */
    AParcel_writeInt32(out, full_uah);          /* batteryFullChargeDesignCapacityUah */
    AParcel_writeInt32(out, (ac || usb || wireless) ? 1 : 3); /* chargingState */
    AParcel_writeInt32(out, __atomic_load_n(&g_charging_policy, __ATOMIC_RELAXED)); /* chargingPolicy */
    AParcel_writeInt32(out, 1);                 /* batteryHealthData non-null */
    write_battery_health_data(out);
    aidl_parcel_end(out, pos);
}

static void notify_callbacks(void) {
    AIBinder *snap[MAX_CBS];
    int nsnap = 0;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_CBS; i++) {
        if (g_cbs[i]) {
            AIBinder_incStrong(g_cbs[i]);
            snap[nsnap++] = g_cbs[i];
        }
    }
    pthread_mutex_unlock(&g_lock);

    AIBinder *dead[MAX_CBS];
    int ndead = 0;
    for (int i = 0; i < nsnap; i++) {
        AIBinder *cb = snap[i];
        AParcel *in = NULL, *out = NULL;
        bridge_cb_associate(cb, &g_cb_cls, IFACE_HEALTH_CB);
        if (AIBinder_prepareTransaction(cb, &in) == STATUS_OK && in) {
            AParcel_writeInt32(in, 1); /* non-null HealthInfo */
            write_health_info(in);
            binder_status_t st = AIBinder_transact(cb, 1, &in, &out, FLAG_ONEWAY);
            if (out) AParcel_delete(out);
            if (st == STATUS_DEAD_OBJECT) dead[ndead++] = cb;
        }
    }

    if (ndead > 0) {
        AIBinder *to_drop[MAX_CBS];
        int ndrop = 0;
        pthread_mutex_lock(&g_lock);
        for (int d = 0; d < ndead; d++) {
            for (int i = 0; i < MAX_CBS; i++) {
                if (g_cbs[i] == dead[d]) {
                    to_drop[ndrop++] = g_cbs[i];
                    g_cbs[i] = NULL;
                }
            }
        }
        pthread_mutex_unlock(&g_lock);
        for (int i = 0; i < ndrop; i++) AIBinder_decStrong(to_drop[i]);
    }
    for (int i = 0; i < nsnap; i++) AIBinder_decStrong(snap[i]);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* registerCallback */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        if (cb) {
            pthread_mutex_lock(&g_lock);
            int placed = 0, exists = 0;
            for (int i = 0; i < MAX_CBS; i++) {
                if (g_cbs[i] == cb) { exists = 1; break; }
            }
            if (!exists) {
                for (int i = 0; i < MAX_CBS; i++) {
                    if (!g_cbs[i]) { g_cbs[i] = cb; placed = 1; break; }
                }
            }
            pthread_mutex_unlock(&g_lock);
            if (!placed) AIBinder_decStrong(cb);
            if (placed || exists) notify_callbacks();
        }
        return aidl_write_ok(out);
    }
    case 2: { /* unregisterCallback */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        if (cb) {
            pthread_mutex_lock(&g_lock);
            for (int i = 0; i < MAX_CBS; i++) {
                if (g_cbs[i] == cb) { AIBinder_decStrong(g_cbs[i]); g_cbs[i] = NULL; }
            }
            pthread_mutex_unlock(&g_lock);
            AIBinder_decStrong(cb);
        }
        return aidl_write_ok(out);
    }
    case 3: /* update */
        notify_callbacks();
        return aidl_write_ok(out);
    case 4: { /* getChargeCounterUah */
        int32_t v = 0;
        sysfs_read_int("/sys/class/power_supply/battery/charge_counter", &v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 5: { /* getCurrentNowMicroamps */
        int32_t v = 0;
        sysfs_read_int("/sys/class/power_supply/battery/current_now", &v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 6: { /* getCurrentAverageMicroamps */
        int32_t v = 0;
        if (sysfs_read_int("/sys/class/power_supply/battery/current_avg", &v) != 0)
            sysfs_read_int("/sys/class/power_supply/battery/current_now", &v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 7: { /* getCapacity */
        int32_t v = 50;
        sysfs_read_int("/sys/class/power_supply/battery/capacity", &v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 8: /* getEnergyCounterNwh */
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    case 9: { /* getChargeStatus */
        char buf[64] = {0};
        int32_t st = 1;
        if (sysfs_read_str("/sys/class/power_supply/battery/status", buf, sizeof(buf)) > 0)
            st = map_status(buf);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, st);
    }
    case 10: /* getStorageInfo */
    case 11: /* getDiskStats */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    case 12: /* getHealthInfo */
        aidl_write_ok(out);
        AParcel_writeInt32(out, 1); /* non-null */
        write_health_info(out);
        return STATUS_OK;
    case 13: { /* setChargingPolicy */
        int32_t pol = 1;
        AParcel_readInt32(in, &pol);
        __atomic_store_n(&g_charging_policy, pol, __ATOMIC_RELAXED);
        return aidl_write_ok(out);
    }
    case 14: /* getChargingPolicy */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, __atomic_load_n(&g_charging_policy, __ATOMIC_RELAXED));
    case 15: /* getBatteryHealthData */
        aidl_write_ok(out);
        AParcel_writeInt32(out, 1);
        write_battery_health_data(out);
        return STATUS_OK;
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

static bool uevent_is_power_supply(const char *buf, ssize_t n) {
    ssize_t off = 0;
    while (off < n) {
        const char *s = buf + off;
        if (strstr(s, "power_supply") || strstr(s, "POWER_SUPPLY"))
            return true;
        off += (ssize_t)strlen(s) + 1;
    }
    return false;
}

static void *poll_thread(void *arg) {
    (void)arg;
    int fd = socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, NETLINK_KOBJECT_UEVENT);
    if (fd >= 0) {
        int rcvbuf = 256 * 1024;
        setsockopt(fd, SOL_SOCKET, SO_RCVBUFFORCE, &rcvbuf, sizeof(rcvbuf));
        struct sockaddr_nl nl;
        memset(&nl, 0, sizeof(nl));
        nl.nl_family = AF_NETLINK;
        nl.nl_pid = (uint32_t)getpid();
        nl.nl_groups = 0xffffffffu;
        if (bind(fd, (struct sockaddr *)&nl, sizeof(nl)) < 0) {
            ALOGE(TAG, "uevent netlink bind failed errno=%d", errno);
            close(fd);
            fd = -1;
        } else {
            ALOGI(TAG, "Listening for power_supply uevents on NETLINK_KOBJECT_UEVENT");
        }
    }
    if (fd < 0) {
        for (;;) {
            sleep(3);
            notify_callbacks();
        }
        return NULL;
    }
    char ubuf[4096];
    for (;;) {
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        int pr = poll(&pfd, 1, 15000);
        if (pr == 0) {
            notify_callbacks();
            continue;
        }
        if (pr < 0) {
            if (errno == EINTR) continue;
            usleep(100000);
            continue;
        }
        bool ps_ev = false;
        for (;;) {
            ssize_t n = recv(fd, ubuf, sizeof(ubuf) - 1, 0);
            if (n <= 0) break;
            ubuf[n] = 0;
            if (uevent_is_power_supply(ubuf, n)) ps_ev = true;
        }
        if (ps_ev) {
            /* Brief 50ms coalesce for multi-property uevent bursts on plug/unplug */
            usleep(50000);
            while (recv(fd, ubuf, sizeof(ubuf) - 1, 0) > 0) {}
            notify_callbacks();
        }
    }
    return NULL;
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE_HEALTH, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE_HEALTH "/default");
    ALOGI(TAG, "Registered %s/default (v%d) st=%d", IFACE_HEALTH, I_VER, st);
    pthread_t th;
    if (pthread_create(&th, NULL, poll_thread, NULL) == 0) pthread_detach(th);
    ABinderProcess_joinThreadPool();
    return 0;
}

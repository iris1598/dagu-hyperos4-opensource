#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "uniperf-aidl-bridge"
#define IFACE_UNIPERF "vendor.xiaomi.hardware.uniperf.IUniperf"
#define I_VER 1
#define I_HASH "922848bd0e763afabb4f81545353f9b828e2f36e"

static hidl_service_t g_perf = HIDL_SERVICE_INIT("vendor.qti.hardware.perf@2.2::IPerf", "default");

static void set_proc_rt_task(int32_t tid, bool enable) {
    if (tid <= 0) return;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/critical_rt_task", tid);
    sysfs_write_str(path, enable ? "1" : "0");
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1:   /* perfLockAcquireAsync(long, int dur, int[], int[]) */
    case 2: { /* perfLockAcquireUpdate(long, long, int dur, int[], int[]) */
        int64_t h1 = 0, h2 = 0; int32_t dur = 0;
        aidl_i32arr_t a1, a2;
        AParcel_readInt64(in, &h1);
        if (code == 2) AParcel_readInt64(in, &h2);
        AParcel_readInt32(in, &dur);
        aidl_read_i32arr(in, &a1);
        aidl_read_i32arr(in, &a2);
        if (a1.len > 0) {
            hidl_parcel_t req, rep;
            hidl_parcel_init(&req);
            hidl_parcel_init(&rep);
            hidl_parcel_write_token(&req, "vendor.qti.hardware.perf@2.0::IPerf");
            hidl_parcel_write_i32(&req, (int32_t)h1);
            hidl_parcel_write_u32(&req, (uint32_t)(dur > 0 ? dur : 100));
            hidl_parcel_write_vec(&req, a1.data, (uint32_t)a1.len, sizeof(int32_t));
            hidl_parcel_write_vec(&req, a2.data, (uint32_t)(a2.len > 0 ? a2.len : 0), sizeof(int32_t));
            hidl_transact(&g_perf, 1 /* perfLockAcquire */, &req, &rep, 0);
            hidl_parcel_destroy(&req);
            hidl_parcel_destroy(&rep);
        }
        aidl_free_i32arr(&a1);
        aidl_free_i32arr(&a2);
        return STATUS_OK; /* ONEWAY */
    }
    case 3:   /* perfHintAsync(long, int hint, int dur, int type, str, int[]) ONEWAY */
    case 4: { /* perfHintUpdate ONEWAY */
        int64_t h1 = 0, h2 = 0; int32_t hint = 0, dur = 0, type = 0;
        aidl_str_t pkg; aidl_i32arr_t reserved;
        AParcel_readInt64(in, &h1);
        if (code == 4) AParcel_readInt64(in, &h2);
        AParcel_readInt32(in, &hint);
        AParcel_readInt32(in, &dur);
        AParcel_readInt32(in, &type);
        aidl_read_str(in, &pkg);
        aidl_read_i32arr(in, &reserved);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req);
        hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.qti.hardware.perf@2.0::IPerf");
        hidl_parcel_write_u32(&req, (uint32_t)hint);
        hidl_parcel_write_string(&req, pkg.buf ? pkg.buf : "");
        hidl_parcel_write_i32(&req, dur);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_vec(&req, reserved.data, (uint32_t)(reserved.len > 0 ? reserved.len : 0), sizeof(int32_t));
        hidl_transact(&g_perf, 3 /* perfHint */, &req, &rep, 0);
        hidl_parcel_destroy(&req);
        hidl_parcel_destroy(&rep);
        aidl_free_str(&pkg);
        aidl_free_i32arr(&reserved);
        return STATUS_OK; /* ONEWAY */
    }
    case 5: { /* perfReleaseAsync(long, int[]) ONEWAY */
        int64_t h = 0; aidl_i32arr_t a;
        AParcel_readInt64(in, &h);
        aidl_read_i32arr(in, &a);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req);
        hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.qti.hardware.perf@2.0::IPerf");
        hidl_parcel_write_i32(&req, (int32_t)h);
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        hidl_transact(&g_perf, 2 /* perfLockRelease */, &req, &rep, 0);
        hidl_parcel_destroy(&req);
        hidl_parcel_destroy(&rep);
        aidl_free_i32arr(&a);
        return STATUS_OK; /* ONEWAY */
    }
    case 6: { /* perfSetTidQos(int tid, int qos, bool en) -> bool */
        int32_t tid = 0, qos = 0; bool en = false;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &qos);
        AParcel_readBool(in, &en);
        set_proc_rt_task(tid, en && qos > 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 7: { /* perfSetTidQosLevel(int tid, int lvl, int sub) -> bool */
        int32_t tid = 0, lvl = 0, sub = 0;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &lvl);
        AParcel_readInt32(in, &sub);
        set_proc_rt_task(tid, lvl > 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 8: /* perfGetPidQos */
    case 9: /* perfGetTidQos */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    case 10: { /* perfSetTaskRtg(int tid, int grp) -> bool */
        int32_t tid = 0, grp = 0;
        AParcel_readInt32(in, &tid);
        AParcel_readInt32(in, &grp);
        set_proc_rt_task(tid, grp > 0);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 11: { /* perfResetTaskRtg(int tid) -> bool */
        int32_t tid = 0;
        AParcel_readInt32(in, &tid);
        set_proc_rt_task(tid, false);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 12: /* perfEnableAsyncBinderFlag */
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    case 13: /* perfSetMiSchedRelaxed ONEWAY */
    case 14: /* perfSetMiSchedSync ONEWAY */
    case 15: /* perfSetFreqlevel ONEWAY */
    case 16: /* perfSetFreqlevelUpdate ONEWAY */
        return STATUS_OK;
    case 17: /* perfGetFeedback */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    case 18: { /* perfGetProp(key, def) -> str */
        aidl_str_t key, def;
        aidl_read_str(in, &key);
        aidl_read_str(in, &def);
        char val[128] = {0};
        if (key.buf && __system_property_get(key.buf, val) > 0) {
            aidl_write_ok(out);
            aidl_write_str(out, val);
        } else {
            aidl_write_ok(out);
            aidl_write_str(out, def.buf ? def.buf : "");
        }
        aidl_free_str(&key);
        aidl_free_str(&def);
        return STATUS_OK;
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE_UNIPERF, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE_UNIPERF "/default");
    ALOGI(TAG, "Registered %s/default st=%d", IFACE_UNIPERF, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

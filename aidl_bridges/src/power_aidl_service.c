#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "power-aidl-bridge"
#define IFACE_POWER "android.hardware.power.IPower"
#define IFACE_SESS  "android.hardware.power.IPowerHintSession"
#define I_VER 5
#define I_HASH "d111735ed2b89b6c32443aac9b162b1afbbea3f2"

static hidl_service_t g_perf = HIDL_SERVICE_INIT("vendor.qti.hardware.perf@2.2::IPerf", "default");
static AIBinder_Class *g_sess_cls = NULL;
static int64_t g_next_sess_id = 1;

typedef struct {
    pthread_mutex_t lock;
    int64_t id;
    int32_t tgid;
    int32_t uid;
    int64_t target_ns;
    int32_t *tids;
    int32_t num_tids;
    bool paused;
} hint_session_t;

static void perf_hint_qti(int32_t hint, int32_t duration, int32_t type) {
    hidl_parcel_t req, rep;
    hidl_parcel_init(&req);
    hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, "vendor.qti.hardware.perf@2.0::IPerf");
    hidl_parcel_write_u32(&req, (uint32_t)hint);
    hidl_parcel_write_string(&req, "");
    hidl_parcel_write_i32(&req, duration);
    hidl_parcel_write_i32(&req, type);
    hidl_parcel_write_vec(&req, NULL, 0, sizeof(int32_t)); /* reserved: hidl_vec<int32_t> */
    hidl_transact(&g_perf, 3 /* perfHint */, &req, &rep, 0);
    hidl_parcel_destroy(&req);
    hidl_parcel_destroy(&rep);
}

static void *sess_create(void *args) { return args; }
static void sess_destroy(void *ud) {
    hint_session_t *s = (hint_session_t *)ud;
    if (s) {
        if (s->tids) free(s->tids);
        free(s);
    }
}

static binder_status_t sess_on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;
    hint_session_t *s = (hint_session_t *)AIBinder_getUserData(b);

    switch (code) {
    case 1: { /* updateTargetWorkDuration (oneway) */
        int64_t ns = 0;
        AParcel_readInt64(in, &ns);
        if (s && ns > 0) s->target_ns = ns;
        return STATUS_OK;
    }
    case 2: /* reportActualWorkDuration (oneway) */
        return STATUS_OK;
    case 3: /* pause (oneway) */
        if (s) s->paused = true;
        return STATUS_OK;
    case 4: /* resume (oneway) */
        if (s) s->paused = false;
        return STATUS_OK;
    case 5: /* close (oneway) */
        if (s) s->paused = true;
        return STATUS_OK;
    case 6: { /* sendHint (oneway) */
        int32_t hint = 0;
        AParcel_readInt32(in, &hint);
        if (hint == 0 || hint == 1 || hint == 2 || hint == 3)
            perf_hint_qti(0x00001080 /* INTERACTION */, 100, 0);
        return STATUS_OK;
    }
    case 7: { /* setThreads (sync) */
        aidl_i32arr_t arr;
        aidl_read_i32arr(in, &arr);
        if (s) {
            pthread_mutex_lock(&s->lock);
            int32_t *old = s->tids;
            s->tids = arr.data;
            s->num_tids = arr.len;
            pthread_mutex_unlock(&s->lock);
            if (old) free(old);
        } else {
            aidl_free_i32arr(&arr);
        }
        return aidl_write_ok(out);
    }
    case 8: /* setMode (oneway) */
        return STATUS_OK;
    case 9: { /* getSessionConfig (sync) */
        aidl_write_ok(out);
        int32_t pos = aidl_nullable_parcel_begin(out);
        AParcel_writeInt64(out, s ? s->id : 0);
        aidl_parcel_end(out, pos);
        return STATUS_OK;
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

static binder_status_t power_on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* setMode (oneway) */
        int32_t mode = 0; bool en = false;
        AParcel_readInt32(in, &mode);
        AParcel_readBool(in, &en);
        if (mode == 2 /* INTERACTIVE */) {
            perf_hint_qti(0x00001081, en ? 1 : 0, 0);
        } else if (mode == 3 /* LAUNCH */ && en) {
            perf_hint_qti(0x00001081, 2000, 1);
        } else if (mode == 6 /* FIXED_PERFORMANCE */) {
            perf_hint_qti(0x00001081, en ? 1 : 0, 2);
        }
        return STATUS_OK;
    }
    case 2: { /* isModeSupported */
        int32_t mode = 0;
        AParcel_readInt32(in, &mode);
        bool sup = (mode == 0 || mode == 2 || mode == 3 || mode == 4 || mode == 5 || mode == 6 || mode == 11 || mode == 12);
        aidl_write_ok(out);
        return AParcel_writeBool(out, sup);
    }
    case 3: { /* setBoost (oneway) */
        int32_t boost = 0, dur = 0;
        AParcel_readInt32(in, &boost);
        AParcel_readInt32(in, &dur);
        if (boost == 0 /* INTERACTION */)
            perf_hint_qti(0x00001080, dur > 0 ? dur : 80, 0);
        else if (boost == 1 /* DISPLAY_UPDATE_IMMINENT */)
            perf_hint_qti(0x00001080, 80, 1);
        return STATUS_OK;
    }
    case 4: { /* isBoostSupported */
        int32_t boost = 0;
        AParcel_readInt32(in, &boost);
        bool sup = (boost == 0 || boost == 1);
        aidl_write_ok(out);
        return AParcel_writeBool(out, sup);
    }
    case 5: { /* createHintSession */
        int32_t tgid = 0, uid = 0; int64_t target = 16666666;
        aidl_i32arr_t tids;
        AParcel_readInt32(in, &tgid);
        AParcel_readInt32(in, &uid);
        aidl_read_i32arr(in, &tids);
        AParcel_readInt64(in, &target);
        hint_session_t *s = (hint_session_t *)calloc(1, sizeof(*s));
        if (!s) {
            aidl_free_i32arr(&tids);
            return STATUS_NO_MEMORY;
        }
        s->id = __atomic_fetch_add(&g_next_sess_id, 1, __ATOMIC_RELAXED);
        s->tgid = tgid; s->uid = uid; s->target_ns = target;
        s->tids = tids.data; s->num_tids = tids.len;
        AIBinder *sb = AIBinder_new(g_sess_cls, s);
        if (!sb) {
            sess_destroy(s);
            return STATUS_NO_MEMORY;
        }
        AIBinder_markVintfStability(sb);
        aidl_write_ok(out);
        AParcel_writeStrongBinder(out, sb);
        AIBinder_decStrong(sb);
        return STATUS_OK;
    }
    case 6: { /* getHintSessionPreferredRate */
        aidl_write_ok(out);
        return AParcel_writeInt64(out, 16666666LL);
    }
    case 7: { /* createHintSessionWithConfig */
        int32_t tgid = 0, uid = 0, tag = 0; int64_t target = 16666666;
        aidl_i32arr_t tids;
        AParcel_readInt32(in, &tgid);
        AParcel_readInt32(in, &uid);
        aidl_read_i32arr(in, &tids);
        AParcel_readInt64(in, &target);
        AParcel_readInt32(in, &tag);
        hint_session_t *s = (hint_session_t *)calloc(1, sizeof(*s));
        if (!s) {
            aidl_free_i32arr(&tids);
            return STATUS_NO_MEMORY;
        }
        int64_t sid = __atomic_fetch_add(&g_next_sess_id, 1, __ATOMIC_RELAXED);
        s->id = sid;
        s->tgid = tgid; s->uid = uid; s->target_ns = target;
        s->tids = tids.data; s->num_tids = tids.len;
        AIBinder *sb = AIBinder_new(g_sess_cls, s);
        if (!sb) {
            sess_destroy(s);
            return STATUS_NO_MEMORY;
        }
        AIBinder_markVintfStability(sb);
        aidl_write_ok(out);
        AParcel_writeStrongBinder(out, sb);
        AIBinder_decStrong(sb);
        int32_t cpos = aidl_nullable_parcel_begin(out);
        AParcel_writeInt64(out, sid);
        aidl_parcel_end(out, cpos);
        return STATUS_OK;
    }
    case 8: /* getSessionChannel */
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    case 9: /* closeSessionChannel (oneway) */
        return STATUS_OK;
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    g_sess_cls = AIBinder_Class_define(IFACE_SESS, sess_create, sess_destroy, sess_on_transact);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE_POWER, bridge_default_create, bridge_default_destroy, power_on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE_POWER "/default");
    ALOGI(TAG, "Registered %s/default (v%d) st=%d", IFACE_POWER, I_VER, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

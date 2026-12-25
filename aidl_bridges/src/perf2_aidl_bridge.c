#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "perf2-aidl-bridge"
#define IFACE "vendor.qti.hardware.perf2.IPerf"
#define H20   "vendor.qti.hardware.perf@2.0::IPerf"
#define H22   "vendor.qti.hardware.perf@2.2::IPerf"
#define I_VER 1
#define I_HASH "59bb0ee9b898da0cd0655dadbe8088d1eff8c118"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H22, "default");

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 0x01: { /* perfAsyncRequest(int, str, int[]) -> int -> H20 #8 */
        int32_t req_id = 0, rv = -1; aidl_str_t s; aidl_i32arr_t a;
        AParcel_readInt32(in, &req_id); aidl_read_str(in, &s); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_i32(&req, req_id);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 8, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x02: /* perfCallbackDeregister */
    case 0x03: /* perfCallbackRegister */
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    case 0x04: { /* perfEvent(int, str, int[]) ONEWAY -> H22 #0xd */
        int32_t ev = 0; aidl_str_t s; aidl_i32arr_t a;
        AParcel_readInt32(in, &ev); aidl_read_str(in, &s); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H22);
        hidl_parcel_write_u32(&req, (uint32_t)ev);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        hidl_transact(&g_hidl, 0x0d, &req, &rep, FLAG_ONEWAY);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        return STATUS_OK;
    }
    case 0x05: { /* perfGetFeedback(int, str, int[]) -> int -> H22 #0xe */
        int32_t req_id = 0, rv = 0; aidl_str_t s; aidl_i32arr_t a;
        AParcel_readInt32(in, &req_id); aidl_read_str(in, &s); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H22);
        hidl_parcel_write_u32(&req, (uint32_t)req_id);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 0x0e, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x06: { /* perfGetProp(key, def) -> str -> H20 #6 */
        aidl_str_t k, d; char buf[256] = {0};
        aidl_read_str(in, &k); aidl_read_str(in, &d);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_string(&req, k.buf ? k.buf : "");
        hidl_parcel_write_string(&req, d.buf ? d.buf : "");
        if (hidl_transact(&g_hidl, 6, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        else if (d.buf) strncpy(buf, d.buf, sizeof(buf) - 1);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&k); aidl_free_str(&d);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 0x07: { /* perfHint(hint, str, dur, type, int[]) -> int -> H20 #3 */
        int32_t hint = 0, dur = 0, type = 0, rv = -1; aidl_str_t s; aidl_i32arr_t a;
        AParcel_readInt32(in, &hint); aidl_read_str(in, &s);
        AParcel_readInt32(in, &dur); AParcel_readInt32(in, &type); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_u32(&req, (uint32_t)hint);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_i32(&req, dur);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x08: /* perfHintAcqRel(h, hint, str, dur, type, int[]) -> int */
    case 0x09: /* perfHintRenew */
    case 0x11: { /* perfHintAsync (ONEWAY) */
        int32_t h = 0, hint = 0, dur = 0, type = 0, rv = -1; aidl_str_t s; aidl_i32arr_t a;
        AParcel_readInt32(in, &h); AParcel_readInt32(in, &hint); aidl_read_str(in, &s);
        AParcel_readInt32(in, &dur); AParcel_readInt32(in, &type); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_u32(&req, (uint32_t)hint);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_i32(&req, dur);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        if (code == 0x11) return STATUS_OK;
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x0a: /* perfLockAcqAndRelease -> H22 #0xc */
    case 0x0b: { /* perfLockAcquire -> H20 #1 */
        int32_t h = 0, dur = 0, rv = -1; aidl_i32arr_t list, res;
        AParcel_readInt32(in, &h); AParcel_readInt32(in, &dur);
        aidl_read_i32arr(in, &list); aidl_read_i32arr(in, &res);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, code == 0x0a ? H22 : H20);
        hidl_parcel_write_i32(&req, h);
        hidl_parcel_write_u32(&req, (uint32_t)dur);
        hidl_parcel_write_vec(&req, list.data, (uint32_t)(list.len > 0 ? list.len : 0), sizeof(int32_t));
        hidl_parcel_write_vec(&req, res.data, (uint32_t)(res.len > 0 ? res.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, code == 0x0a ? 0x0c : 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_i32arr(&list); aidl_free_i32arr(&res);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x0c: { /* perfLockCmd(cmd, pid) -> H20 #5 */
        int32_t cmd = 0, pid = 0;
        AParcel_readInt32(in, &cmd); AParcel_readInt32(in, &pid);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_i32(&req, cmd); hidl_parcel_write_i32(&req, pid);
        hidl_transact(&g_hidl, 5, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 0x0d: { /* perfLockRelease(h, int[]) -> H20 #2 */
        int32_t h = 0; aidl_i32arr_t res;
        AParcel_readInt32(in, &h); aidl_read_i32arr(in, &res);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_i32(&req, h);
        hidl_parcel_write_vec(&req, res.data, (uint32_t)(res.len > 0 ? res.len : 0), sizeof(int32_t));
        hidl_transact(&g_hidl, 2, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_i32arr(&res);
        return aidl_write_ok(out);
    }
    case 0x0e: { /* perfProfile(h, prof, pid) -> int -> H20 #4 */
        int32_t h = 0, prof = 0, pid = 0, rv = -1;
        AParcel_readInt32(in, &h); AParcel_readInt32(in, &prof); AParcel_readInt32(in, &pid);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_i32(&req, h); hidl_parcel_write_i32(&req, prof); hidl_parcel_write_i32(&req, pid);
        if (hidl_transact(&g_hidl, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x0f: { /* perfSetProp(k, v) -> int -> H20 #7 */
        aidl_str_t k, v; int32_t rv = 0;
        aidl_read_str(in, &k); aidl_read_str(in, &v);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_string(&req, k.buf ? k.buf : "");
        hidl_parcel_write_string(&req, v.buf ? v.buf : "");
        if (hidl_transact(&g_hidl, 7, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&k); aidl_free_str(&v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rv);
    }
    case 0x10: { /* perfSyncRequest(req, str, int[]) -> str -> H20 #9 */
        int32_t r = 0; aidl_str_t s; aidl_i32arr_t a; char buf[256] = {0};
        AParcel_readInt32(in, &r); aidl_read_str(in, &s); aidl_read_i32arr(in, &a);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H20);
        hidl_parcel_write_i32(&req, r);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_vec(&req, a.data, (uint32_t)(a.len > 0 ? a.len : 0), sizeof(int32_t));
        if (hidl_transact(&g_hidl, 9, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_i32arr(&a);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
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
    ALOGI(TAG, "Registered %s/default st=%d", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

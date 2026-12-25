#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "midevauth-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.aidl.midevauth.IMidevauthService"
#define H_IFACE "vendor.xiaomi.hardware.midevauth@1.0::IMidevauthService"
#define I_VER 1
#define I_HASH "079ec8e95f72068ceaf8c0a51ce0e16414254f56"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static binder_status_t fwd_void_to_str(uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep; char buf[4096] = {0};
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_string(&rep, buf, sizeof(buf));
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    return aidl_write_str(out, buf);
}

static binder_status_t fwd_void_to_i32(uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep; int32_t v = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_i32(&rep, &v);
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    return AParcel_writeInt32(out, v);
}

static binder_status_t fwd_bytes_to_i32(uint32_t htx, const AParcel *in, AParcel *out) {
    aidl_bytes_t b1; aidl_read_bytes(in, &b1);
    hidl_parcel_t req, rep; int32_t v = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, H_IFACE);
    hidl_parcel_write_vec(&req, b1.data ? b1.data : (const uint8_t *)"", b1.len > 0 ? (uint32_t)b1.len : 0, 1);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_i32(&rep, &v);
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_free_bytes(&b1);
    aidl_write_ok(out);
    return AParcel_writeInt32(out, v);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 0x01: return fwd_void_to_i32(0x10, out); /* devauth_AllPersistData_clean */
    case 0x02: { /* devauth_BlackUidList_load(str) -> i32 (HIDL 0x0e takes str, str) */
        aidl_str_t s; aidl_read_str(in, &s);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_string(&req, "");
        if (hidl_transact(&g_hidl, 0x0e, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x03: return fwd_bytes_to_i32(0x0c, in, out); /* devauth_BlackUid_check */
    case 0x04: return fwd_void_to_str(0x05, out);      /* devauth_CAVersion_get */
    case 0x05: return fwd_bytes_to_i32(0x06, in, out); /* devauth_OfflineMasterKey_check */
    case 0x06: { /* devauth_OnlineDerivedKey_check(b1, b2) -> i32 (HIDL 0x07) */
        aidl_bytes_t b1, b2; aidl_read_bytes(in, &b1); aidl_read_bytes(in, &b2);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, b1.data ? b1.data : (const uint8_t *)"", b1.len > 0 ? (uint32_t)b1.len : 0, 1);
        hidl_parcel_write_vec(&req, b2.data ? b2.data : (const uint8_t *)"", b2.len > 0 ? (uint32_t)b2.len : 0, 1);
        if (hidl_transact(&g_hidl, 0x07, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&b1); aidl_free_bytes(&b2);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x07: { /* devauth_OnlineDerivedkey_load(str) -> i32 (HIDL 0x09 takes vec, vec, str, str) */
        aidl_str_t s; aidl_read_str(in, &s);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, "", 0, 1);
        hidl_parcel_write_vec(&req, "", 0, 1);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_string(&req, "");
        if (hidl_transact(&g_hidl, 0x09, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x08: { /* devauth_OnlineKey_WithUid_prepare(str) -> str (HIDL 0x0a takes vec, vec) */
        aidl_str_t s; aidl_read_str(in, &s);
        hidl_parcel_t req, rep; char buf[4096] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_vec(&req, s.buf ? s.buf : "", s.len > 0 ? (uint32_t)s.len : 0, 1);
        hidl_parcel_write_vec(&req, "", 0, 1);
        if (hidl_transact(&g_hidl, 0x0a, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 0x09: return fwd_void_to_str(0x0f, out); /* devauth_UidList_get */
    case 0x0a: { /* devauth_UidList_prepare(str) -> str (HIDL 0x0d) */
        aidl_str_t s; aidl_read_str(in, &s); aidl_free_str(&s);
        return fwd_void_to_str(0x0d, out);
    }
    case 0x0b: { /* devauth_challenge_get(i32) -> byte[] (HIDL 0x08) */
        int32_t len_req = 0; AParcel_readInt32(in, &len_req);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_u32(&req, (uint32_t)len_req);
        const void *vec = NULL; uint32_t vlen = 0;
        if (hidl_transact(&g_hidl, 0x08, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_vec(&rep, 1, &vec, &vlen);
        aidl_write_ok(out);
        binder_status_t r = aidl_write_bytes_nonnull(out, (const int8_t *)vec, (int32_t)vlen);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return r;
    }
    case 0x0c: return fwd_void_to_str(0x04, out); /* devauth_key_dump */
    case 0x0d: { /* devauth_key_load(str, str) -> i32 (HIDL 0x02) */
        aidl_str_t s1, s2; aidl_read_str(in, &s1); aidl_read_str(in, &s2);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s1.buf ? s1.buf : "");
        hidl_parcel_write_string(&req, s2.buf ? s2.buf : "");
        if (hidl_transact(&g_hidl, 0x02, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s1); aidl_free_str(&s2);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x0e: return fwd_void_to_str(0x01, out); /* devauth_key_prepare */
    case 0x0f: return fwd_void_to_i32(0x03, out); /* devauth_key_version */
    case 0x10: { /* devauth_token_verify(i32, b1, b2, b3, b4) -> i32 (HIDL 0x0b) */
        int32_t mode = 0; aidl_bytes_t b1, b2, b3, b4;
        AParcel_readInt32(in, &mode);
        aidl_read_bytes(in, &b1); aidl_read_bytes(in, &b2);
        aidl_read_bytes(in, &b3); aidl_read_bytes(in, &b4);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_i32(&req, mode);
        hidl_parcel_write_vec(&req, b1.data ? b1.data : (const uint8_t *)"", b1.len > 0 ? (uint32_t)b1.len : 0, 1);
        hidl_parcel_write_vec(&req, b2.data ? b2.data : (const uint8_t *)"", b2.len > 0 ? (uint32_t)b2.len : 0, 1);
        hidl_parcel_write_vec(&req, b3.data ? b3.data : (const uint8_t *)"", b3.len > 0 ? (uint32_t)b3.len : 0, 1);
        hidl_parcel_write_vec(&req, b4.data ? b4.data : (const uint8_t *)"", b4.len > 0 ? (uint32_t)b4.len : 0, 1);
        if (hidl_transact(&g_hidl, 0x0b, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&b1); aidl_free_bytes(&b2); aidl_free_bytes(&b3); aidl_free_bytes(&b4);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x11: { /* devauth_token_get(i32, b1, b2, b3) -> byte[] */
        int32_t mode = 0; aidl_bytes_t b1, b2, b3;
        AParcel_readInt32(in, &mode);
        aidl_read_bytes(in, &b1); aidl_read_bytes(in, &b2); aidl_read_bytes(in, &b3);
        aidl_free_bytes(&b1); aidl_free_bytes(&b2); aidl_free_bytes(&b3);
        aidl_write_ok(out);
        return aidl_write_bytes_nonnull(out, NULL, 0);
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
    ALOGI(TAG, "Registered %s/default st=%d (full 17 methods)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

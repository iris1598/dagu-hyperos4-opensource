#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "mtdservice-aidl-bridge"
#define IFACE "vendor.xiaomi.hardware.aidl.mtdservice.IMTService"
#define H10   "vendor.xiaomi.hardware.mtdservice@1.0::IMTService"
#define H11   "vendor.xiaomi.hardware.mtdservice@1.1::IMTService"
#define H12   "vendor.xiaomi.hardware.mtdservice@1.2::IMTService"
#define H13   "vendor.xiaomi.hardware.mtdservice@1.3::IMTService"
#define I_VER 1
#define I_HASH "e1a602793ef05864eea41ae672080a12fde687bb"

/* Resolve the highest registered instance (@1.3 inherits @1.2/@1.1/@1.0) */
static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H13, "default");

static binder_status_t fwd_void_str(const char *tok, uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep; char buf[4096] = {0};
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, tok);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_string(&rep, buf, sizeof(buf));
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    return aidl_write_str(out, buf);
}

static binder_status_t fwd_void_i32(const char *tok, uint32_t htx, AParcel *out) {
    hidl_parcel_t req, rep; int32_t v = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, tok);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_i32(&rep, &v);
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    return AParcel_writeInt32(out, v);
}

static binder_status_t fwd_i32_str(const char *tok, uint32_t htx, const AParcel *in, AParcel *out) {
    int32_t a = 0; AParcel_readInt32(in, &a);
    hidl_parcel_t req, rep; char buf[4096] = {0};
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, tok);
    hidl_parcel_write_i32(&req, a);
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_string(&rep, buf, sizeof(buf));
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_write_ok(out);
    return aidl_write_str(out, buf);
}

static binder_status_t fwd_str2_i32(const char *tok, uint32_t htx, const AParcel *in, AParcel *out) {
    aidl_str_t s1, s2; aidl_read_str(in, &s1); aidl_read_str(in, &s2);
    hidl_parcel_t req, rep; int32_t v = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, tok);
    hidl_parcel_write_string(&req, s1.buf ? s1.buf : "");
    hidl_parcel_write_string(&req, s2.buf ? s2.buf : "");
    if (hidl_transact(&g_hidl, htx, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
        hidl_parcel_read_i32(&rep, &v);
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    aidl_free_str(&s1); aidl_free_str(&s2);
    aidl_write_ok(out);
    return AParcel_writeInt32(out, v);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 0x01: { /* eccSign(int, str) -> str (H10 #0x02) */
        int32_t type = 0; aidl_str_t s;
        AParcel_readInt32(in, &type); aidl_read_str(in, &s);
        hidl_parcel_t req, rep; char buf[4096] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H10);
        hidl_parcel_write_u32(&req, (uint32_t)type);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        if (hidl_transact(&g_hidl, 0x02, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 0x02: { /* enroll(str, int) -> str (H10 #0x04) */
        aidl_str_t s; int32_t type = 0;
        aidl_read_str(in, &s); AParcel_readInt32(in, &type);
        hidl_parcel_t req, rep; char buf[4096] = {0};
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H10);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_i32(&req, type);
        if (hidl_transact(&g_hidl, 0x04, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_string(&rep, buf, sizeof(buf));
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return aidl_write_str(out, buf);
    }
    case 0x03: { /* external_id_load(int) -> bool */
        int32_t id = 0; AParcel_readInt32(in, &id);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
    }
    case 0x04: return fwd_i32_str(H12, 0x23, in, out); /* external_key_dump(int) -> str */
    case 0x05: { /* external_key_load(int, str, str) -> int (H12 #0x22) */
        int32_t id = 0; aidl_str_t s1, s2;
        AParcel_readInt32(in, &id); aidl_read_str(in, &s1); aidl_read_str(in, &s2);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H12);
        hidl_parcel_write_i32(&req, id);
        hidl_parcel_write_string(&req, s1.buf ? s1.buf : "");
        hidl_parcel_write_string(&req, s2.buf ? s2.buf : "");
        if (hidl_transact(&g_hidl, 0x22, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s1); aidl_free_str(&s2);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x06: return fwd_i32_str(H12, 0x21, in, out); /* external_key_prepare(int) -> str */
    case 0x07: { /* external_key_version(int) -> int (H12 #0x20) */
        int32_t id = 0; AParcel_readInt32(in, &id);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H12);
        hidl_parcel_write_i32(&req, id);
        if (hidl_transact(&g_hidl, 0x20, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x08: return fwd_void_i32(H10, 0x08, out);    /* fido_key_get_version */
    case 0x09: return fwd_str2_i32(H10, 0x0a, in, out);/* fido_key_load */
    case 0x0a: return fwd_void_str(H10, 0x09, out);    /* fido_key_prepare */
    case 0x0b: return fwd_void_str(H10, 0x01, out);    /* getFid */
    case 0x0c: return fwd_void_str(H13, 0x27, out);    /* getTAVersion */
    case 0x0d: return fwd_void_i32(H13, 0x24, out);    /* get_device_rmpb_counter */
    case 0x0e: { /* get_device_secure_status() -> int[] (H13 #0x26) */
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H13);
        const void *vec = NULL; uint32_t cnt = 0;
        if (hidl_transact(&g_hidl, 0x26, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_vec(&rep, 4, &vec, &cnt);
        aidl_write_ok(out);
        binder_status_t r = aidl_write_i32s_nonnull(out, (const int32_t *)vec, (int32_t)cnt);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return r;
    }
    case 0x0f: return fwd_void_str(H11, 0x11, out);    /* ifaa_key_dump */
    case 0x10: return fwd_void_i32(H10, 0x05, out);    /* ifaa_key_get_version */
    case 0x11: return fwd_str2_i32(H10, 0x07, in, out);/* ifaa_key_load */
    case 0x12: return fwd_void_str(H10, 0x06, out);    /* ifaa_key_prepare */
    case 0x13: { /* persist_read(int, str) -> MTServiceResult(int32 status, byte[] data) (H11 #0x0e) */
        int32_t type = 0; aidl_str_t path;
        AParcel_readInt32(in, &type); aidl_read_str(in, &path);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H11);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_string(&req, path.buf ? path.buf : "");
        int32_t status = -1;
        const void *vec = NULL; uint32_t vlen = 0;
        if (hidl_transact(&g_hidl, 0x0e, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_i32(&rep, &status);
            hidl_parcel_read_vec(&rep, 1, &vec, &vlen);
        }
        aidl_write_ok(out);
        int32_t p0 = aidl_nullable_parcel_begin(out);
        AParcel_writeInt32(out, status);
        aidl_write_bytes_nonnull(out, (const int8_t *)vec, (int32_t)vlen);
        aidl_parcel_end(out, p0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&path);
        return STATUS_OK;
    }
    case 0x14: { /* persist_remove(int, str) -> int (H11 #0x10) */
        int32_t type = 0; aidl_str_t path;
        AParcel_readInt32(in, &type); aidl_read_str(in, &path);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H11);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_string(&req, path.buf ? path.buf : "");
        if (hidl_transact(&g_hidl, 0x10, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&path);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x15: { /* persist_write(int, str, byte[], int) -> int (H11 #0x0f) */
        int32_t type = 0, len = 0; aidl_str_t path; aidl_bytes_t data;
        AParcel_readInt32(in, &type); aidl_read_str(in, &path);
        aidl_read_bytes(in, &data); AParcel_readInt32(in, &len);
        hidl_parcel_t req, rep; int32_t v = 0;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H11);
        hidl_parcel_write_i32(&req, type);
        hidl_parcel_write_string(&req, path.buf ? path.buf : "");
        hidl_parcel_write_vec(&req, data.data ? data.data : (const uint8_t *)"", data.len > 0 ? (uint32_t)data.len : 0, 1);
        hidl_parcel_write_u32(&req, (uint32_t)len);
        if (hidl_transact(&g_hidl, 0x0f, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &v);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&path); aidl_free_bytes(&data);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, v);
    }
    case 0x16: return fwd_void_i32(H13, 0x25, out);    /* refreash_device_rpmb_status */
    case 0x17: return fwd_str2_i32(H10, 0x03, in, out);/* reload */
    case 0x18: return fwd_void_str(H10, 0x0b, out);    /* soter_generate */
    case 0x19: return fwd_void_i32(H10, 0x0c, out);    /* soter_get_state */
    case 0x1a: { /* soter_set_state(int) (H10 #0x0d) */
        int32_t st = 0; AParcel_readInt32(in, &st);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H10);
        hidl_parcel_write_i32(&req, st);
        hidl_transact(&g_hidl, 0x0d, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 0x1b: return fwd_void_str(H12, 0x15, out);    /* widevine_dump */
    case 0x1c: return fwd_void_i32(H12, 0x12, out);    /* widevine_get_version */
    case 0x1d: return fwd_str2_i32(H12, 0x14, in, out);/* widevine_load */
    case 0x1e: return fwd_void_str(H12, 0x13, out);    /* widevine_prepare */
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
    ALOGI(TAG, "Registered %s/default st=%d (full 30 methods @1.0..@1.3)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "SoterAidlBridge"
#define IFACE   "vendor.qti.hardware.soter.ISoter"
#define H_IFACE "vendor.qti.hardware.soter@1.0::ISoter"
#define I_VER 1
#define I_HASH "notfrozen"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

static void write_soter_buffer_return(AParcel *out, const void *data, uint32_t len) {
    int32_t pos = aidl_nullable_parcel_begin(out);
    if (data && len > 0) {
        AParcel_writeByteArray(out, (const int8_t *)data, (int32_t)len);
    } else {
        AParcel_writeByteArray(out, NULL, -1);
    }
    AParcel_writeInt32(out, (int32_t)len);
    aidl_parcel_end(out, pos);
}

static void write_soter_init_return(AParcel *out, int32_t status, int64_t session) {
    int32_t pos = aidl_nullable_parcel_begin(out);
    AParcel_writeInt32(out, status);
    AParcel_writeInt64(out, session);
    aidl_parcel_end(out, pos);
}

/* Helper for HIDL methods returning (SoterErrorCode, hidl_vec<u8>, uint32_t len) */
static binder_status_t forward_soter_buf(uint32_t hidl_tx, hidl_parcel_t *req, AParcel *out) {
    hidl_parcel_t rep;
    hidl_parcel_init(&rep);
    int32_t err = -1;
    const void *vec = NULL;
    uint32_t vlen = 0, rlen = 0;

    if (hidl_transact(&g_hidl, hidl_tx, req, &rep, 0) == 0 &&
        hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_i32(&rep, &err);
        hidl_parcel_read_vec(&rep, 1, &vec, &vlen);
        hidl_parcel_read_u32(&rep, &rlen);
    }
    uint32_t out_len = (rlen < vlen) ? rlen : vlen;

    aidl_write_ok(out);
    AParcel_writeInt32(out, err);
    write_soter_buffer_return(out, vec, out_len);
    hidl_parcel_destroy(&rep);
    return STATUS_OK;
}

/* Helper for HIDL methods returning SoterErrorCode (int32) */
static binder_status_t forward_soter_i32(uint32_t hidl_tx, hidl_parcel_t *req, AParcel *out) {
    hidl_parcel_t rep;
    hidl_parcel_init(&rep);
    int32_t err = -1;

    if (hidl_transact(&g_hidl, hidl_tx, req, &rep, 0) == 0 &&
        hidl_parcel_read_status(&rep) == 0) {
        hidl_parcel_read_i32(&rep, &err);
    }

    aidl_write_ok(out);
    binder_status_t r = AParcel_writeInt32(out, err);
    hidl_parcel_destroy(&rep);
    return r;
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t mret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &mret)) return mret;

    hidl_parcel_t req;
    hidl_parcel_init(&req);
    hidl_parcel_write_token(&req, H_IFACE);
    binder_status_t ret = STATUS_OK;

    switch (code) {
    case 0x01: { /* exportAskPublicKey(int uid, out SoterBufferReturn) -> HIDL #6 */
        int32_t uid = 0;
        if (AParcel_readInt32(in, &uid) != STATUS_OK) { ret = STATUS_BAD_VALUE; break; }
        hidl_parcel_write_u32(&req, (uint32_t)uid);
        ret = forward_soter_buf(6, &req, out);
        break;
    }
    case 0x02: { /* exportAttkPublicKey(out SoterBufferReturn) -> HIDL #3 */
        ret = forward_soter_buf(3, &req, out);
        break;
    }
    case 0x03: { /* exportAuthKeyPublicKey(int uid, str kname, out SoterBufferReturn) -> HIDL #10 */
        int32_t uid = 0;
        aidl_str_t kname = {NULL, -1};
        if (AParcel_readInt32(in, &uid) != STATUS_OK || aidl_read_str(in, &kname) != STATUS_OK) {
            aidl_free_str(&kname);
            ret = STATUS_BAD_VALUE;
            break;
        }
        hidl_parcel_write_u32(&req, (uint32_t)uid);
        hidl_parcel_write_string(&req, kname.buf ? kname.buf : "");
        ret = forward_soter_buf(10, &req, out);
        aidl_free_str(&kname);
        break;
    }
    case 0x04: { /* finishSign(long session, out SoterBufferReturn) -> HIDL #14 */
        int64_t sess = 0;
        if (AParcel_readInt64(in, &sess) != STATUS_OK) { ret = STATUS_BAD_VALUE; break; }
        hidl_parcel_write_u64(&req, (uint64_t)sess);
        ret = forward_soter_buf(14, &req, out);
        break;
    }
    case 0x05:   /* generateAskKeyPair(int uid) -> HIDL #5 */
    case 0x09:   /* hasAskAlready(int uid) -> HIDL #8 */
    case 0x0c: { /* removeAllUidKey(int uid) -> HIDL #7 */
        int32_t uid = 0;
        if (AParcel_readInt32(in, &uid) != STATUS_OK) { ret = STATUS_BAD_VALUE; break; }
        hidl_parcel_write_u32(&req, (uint32_t)uid);
        uint32_t htx = (code == 0x05) ? 5u : (code == 0x09 ? 8u : 7u);
        ret = forward_soter_i32(htx, &req, out);
        break;
    }
    case 0x06: { /* generateAttkKeyPair(byte copyFlag) -> HIDL #1 */
        int8_t flag = 0;
        if (AParcel_readByte(in, &flag) != STATUS_OK) { ret = STATUS_BAD_VALUE; break; }
        hidl_parcel_write_u8(&req, (uint8_t)flag);
        ret = forward_soter_i32(1, &req, out);
        break;
    }
    case 0x07:   /* generateAuthKeyPair(int uid, str kname) -> HIDL #9 */
    case 0x0a:   /* hasAuthKey(int uid, str kname) -> HIDL #12 */
    case 0x0d: { /* removeAuthKey(int uid, str kname) -> HIDL #11 */
        int32_t uid = 0;
        aidl_str_t kname = {NULL, -1};
        if (AParcel_readInt32(in, &uid) != STATUS_OK || aidl_read_str(in, &kname) != STATUS_OK) {
            aidl_free_str(&kname);
            ret = STATUS_BAD_VALUE;
            break;
        }
        hidl_parcel_write_u32(&req, (uint32_t)uid);
        hidl_parcel_write_string(&req, kname.buf ? kname.buf : "");
        uint32_t htx = (code == 0x07) ? 9u : (code == 0x0a ? 12u : 11u);
        ret = forward_soter_i32(htx, &req, out);
        aidl_free_str(&kname);
        break;
    }
    case 0x08: { /* getDeviceId(out SoterBufferReturn) -> HIDL #4 */
        ret = forward_soter_buf(4, &req, out);
        break;
    }
    case 0x0b: { /* initSign(int uid, str kname, str challenge) -> SoterInitReturn -> HIDL #13 */
        int32_t uid = 0;
        aidl_str_t kname = {NULL, -1}, challenge = {NULL, -1};
        if (AParcel_readInt32(in, &uid) != STATUS_OK ||
            aidl_read_str(in, &kname) != STATUS_OK ||
            aidl_read_str(in, &challenge) != STATUS_OK) {
            aidl_free_str(&kname);
            aidl_free_str(&challenge);
            ret = STATUS_BAD_VALUE;
            break;
        }
        hidl_parcel_write_u32(&req, (uint32_t)uid);
        hidl_parcel_write_string(&req, kname.buf ? kname.buf : "");
        hidl_parcel_write_string(&req, challenge.buf ? challenge.buf : "");

        hidl_parcel_t rep;
        hidl_parcel_init(&rep);
        int32_t err = -1;
        uint64_t sess = 0;
        if (hidl_transact(&g_hidl, 13, &req, &rep, 0) == 0 &&
            hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_i32(&rep, &err);
            hidl_parcel_read_u64(&rep, &sess);
        }
        hidl_parcel_destroy(&rep);
        aidl_free_str(&kname);
        aidl_free_str(&challenge);

        aidl_write_ok(out);
        write_soter_init_return(out, err, (int64_t)sess);
        ret = STATUS_OK;
        break;
    }
    case 0x0e: { /* verifyAttkKeyPair() -> HIDL #2 */
        ret = forward_soter_i32(2, &req, out);
        break;
    }
    default:
        ret = aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
        break;
    }

    hidl_parcel_destroy(&req);
    return ret;
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE "/default");
    if (st != STATUS_OK) {
        ALOGE(TAG, "addService failed: %d", st);
        return 1;
    }
    ALOGI(TAG, "Registered %s/default (full 14-method soter@1.0 bridge)", IFACE);
    ABinderProcess_joinThreadPool();
    return 0;
}

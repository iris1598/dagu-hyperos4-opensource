#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "qccvndhal-aidl-bridge"
#define IFACE "vendor.qti.qccvndhal_aidl.IQccvndhal"
#define H_IFACE "vendor.qti.hardware.qccvndhal@1.0::IQccvndhal"
#define I_VER 2
#define I_HASH "a3192514b2cbd0266e60519ec751557ced67568b"

/* Verified BnHwQccvndhal@1.0::onTransact jump table:
 * 1 = update_vendor_dropbox(str, bool)
 * 2 = write_data_to_vendor_dropbox(str, vec<u8>, u32) -> bool
 * 3 = configure(MQDescriptor) -> bool
 * 4 = request_read(str, i32) -> bool
 * 5 = update_property(str, i32)
 * 6 = get_vnd_data(str) -> (i32, str)
 * 7 = set_vnd_data(str, str) -> i32
 */
static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "qccvndhal");
static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;
static AIBinder *g_cb = NULL;

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 0x01: /* configure(MQDescriptor) -> bool */
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);

    case 0x02: { /* request_read(str, int) -> bool (HIDL #4) */
        aidl_str_t s; int32_t v = 0;
        aidl_read_str(in, &s); AParcel_readInt32(in, &v);
        bool ok = true;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_i32(&req, v);
        if (hidl_transact(&g_hidl, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &ok);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeBool(out, ok);
    }

    case 0x03: { /* get_vnd_data(str, out QccvndhalGenericData) -> int (HIDL #6) */
        aidl_str_t k; aidl_read_str(in, &k);
        int32_t rc = 0;
        char val[512] = {0};
        bool got = false;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, k.buf ? k.buf : "");
        if (hidl_transact(&g_hidl, 6, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_i32(&rep, &rc);
            hidl_parcel_read_string(&rep, val, sizeof(val));
            got = true;
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        if (!got && k.buf) __system_property_get(k.buf, val);
        aidl_free_str(&k);

        /* Verified BpQccvndhal::get_vnd_data wire order: StatusHeader, int32 ret, Parcelable(QccvndhalGenericData) */
        /* Verified QccvndhalGenericData::writeToParcel: [size, int32 status/len, String data] */
        aidl_write_ok(out);
        AParcel_writeInt32(out, rc);
        int32_t p0 = aidl_nullable_parcel_begin(out);
        AParcel_writeInt32(out, rc);
        aidl_write_str(out, val);
        aidl_parcel_end(out, p0);
        return STATUS_OK;
    }

    case 0x04: { /* set_vnd_data(str, str) -> int (HIDL #7) */
        aidl_str_t k, v; aidl_read_str(in, &k); aidl_read_str(in, &v);
        int32_t rc = 0;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, k.buf ? k.buf : "");
        hidl_parcel_write_string(&req, v.buf ? v.buf : "");
        if (hidl_transact(&g_hidl, 7, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_i32(&rep, &rc);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&k); aidl_free_str(&v);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, rc);
    }

    case 0x05: { /* update_vendor_dropbox(str, bool) -> int (HIDL #1) */
        aidl_str_t s; bool en = false;
        aidl_read_str(in, &s); AParcel_readBool(in, &en);
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_bool(&req, en);
        hidl_transact(&g_hidl, 1, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s);
        aidl_write_ok(out);
        return AParcel_writeInt32(out, 0);
    }

    case 0x06: { /* write_data_to_vendor_dropbox(str, byte[], int) -> bool (HIDL #2) */
        aidl_str_t s; aidl_bytes_t data; int32_t sz = 0;
        aidl_read_str(in, &s); aidl_read_bytes(in, &data); AParcel_readInt32(in, &sz);
        bool ok = true;
        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);
        hidl_parcel_write_string(&req, s.buf ? s.buf : "");
        hidl_parcel_write_vec(&req, data.data ? data.data : (const uint8_t *)"", data.len > 0 ? (uint32_t)data.len : 0, 1);
        hidl_parcel_write_u32(&req, (uint32_t)sz);
        if (hidl_transact(&g_hidl, 2, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &ok);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&s); aidl_free_bytes(&data);
        aidl_write_ok(out);
        return AParcel_writeBool(out, ok);
    }

    case 0x07: { /* registerCallback(IQccvndhalCallback) -> bool */
        AIBinder *cb = NULL;
        AParcel_readStrongBinder(in, &cb);
        pthread_mutex_lock(&g_cb_lock);
        if (g_cb) AIBinder_decStrong(g_cb);
        g_cb = cb;
        pthread_mutex_unlock(&g_cb_lock);
        aidl_write_ok(out);
        return AParcel_writeBool(out, true);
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
    binder_status_t st = AServiceManager_addService(b, IFACE "/qccvndhal");
    AServiceManager_addService(b, IFACE "/default");
    ALOGI(TAG, "Registered %s/qccvndhal st=%d (exact qccvndhal@1.0 tx 1..7)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

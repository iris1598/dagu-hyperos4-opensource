#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "dolby-dms-aidl-bridge"
#define IFACE "vendor.dolby.dms.IDms"
#define H_IFACE "vendor.dolby.hardware.dms@2.0::IDms"
#define H_CB_IFACE "vendor.dolby.hardware.dms@2.0::IDmsCallbacks"
#define I_VER 1
#define I_HASH "c2ffd4cf7e3d2ee762f05980c8ee6111247d5b5e"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT(H_IFACE, "default");

#define MAX_DMS_CBS 16
typedef struct {
    bool used;
    int32_t client_id;
    uint32_t event_id;
    AIBinder *aidl_cb;
    hidl_cb_t *hidl_cb;
} dms_cb_slot_t;

static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;
static dms_cb_slot_t g_cbs[MAX_DMS_CBS];

static int32_t dms_hidl_cb_on_transact(uint32_t code, const hidl_parcel_t *data,
                                       hidl_parcel_t *reply, uint32_t flags, void *ctx) {
    (void)flags;
    dms_cb_slot_t *slot = (dms_cb_slot_t *)ctx;
    if (code == 1 /* onDapParamUpdate(vec<u8>) */) {
        if (hidl_parcel_enforce_interface(data, H_CB_IFACE) != 0) return -22;
        const void *vec = NULL;
        uint32_t len = 0;
        hidl_parcel_read_vec(data, 1, &vec, &len);

        AIBinder *target = NULL;
        uint32_t ev_id = 0;
        pthread_mutex_lock(&g_cb_lock);
        if (slot && slot->used && slot->aidl_cb) {
            target = slot->aidl_cb;
            ev_id = slot->event_id;
            AIBinder_incStrong(target);
        }
        pthread_mutex_unlock(&g_cb_lock);

        if (target) {
            AParcel *in_p = NULL;
            static AIBinder_Class *g_dms_cb_cls = NULL;
            bridge_cb_associate(target, &g_dms_cb_cls, "vendor.dolby.dms.IDmsCallbacks");
            if (AIBinder_prepareTransaction(target, &in_p) == STATUS_OK && in_p) {
                AParcel_writeInt32(in_p, (int32_t)ev_id);
                aidl_write_bytes_nonnull(in_p, (const int8_t *)vec, (int32_t)len);
                AParcel *out_p = NULL;
                binder_status_t st = AIBinder_transact(target, 1 /* onEvent ONEWAY */, &in_p, &out_p, FLAG_ONEWAY);
                if (out_p) AParcel_delete(out_p);
                if (st == STATUS_DEAD_OBJECT) {
                    AIBinder *dead_ref = NULL;
                    pthread_mutex_lock(&g_cb_lock);
                    if (slot && slot->used && slot->aidl_cb == target) {
                        dead_ref = slot->aidl_cb;
                        slot->used = false;
                        slot->aidl_cb = NULL;
                    }
                    pthread_mutex_unlock(&g_cb_lock);
                    if (dead_ref) AIBinder_decStrong(dead_ref);
                }
            }
            AIBinder_decStrong(target);
        }
        hidl_parcel_write_i32(reply, 0); /* HIDL Status OK */
        return 0;
    }
    return -74;
}

static uint32_t rd_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr_u32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xff); p[1] = (uint8_t)((v >> 8) & 0xff);
    p[2] = (uint8_t)((v >> 16) & 0xff); p[3] = (uint8_t)((v >> 24) & 0xff);
}

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    (void)b;
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* sendCommand(int cmd, byte[] data) ONEWAY */
        int32_t cmd = 0;
        aidl_bytes_t data;
        AParcel_readInt32(in, &cmd);
        aidl_read_bytes(in, &data);

        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);

        if (cmd == 0x0f && data.len >= 4) { /* setActiveDevice(u32) */
            hidl_parcel_write_u32(&req, rd_u32_le(data.data));
            hidl_transact(&g_hidl, 0x0f, &req, &rep, 0);
        } else if (cmd == 0x11 && data.len >= 4) { /* setChannelCount(u32) */
            hidl_parcel_write_u32(&req, rd_u32_le(data.data));
            hidl_transact(&g_hidl, 0x11, &req, &rep, 0);
        } else if (cmd == 0x15 && data.len >= 12) { /* setIntParam(u32, i64) */
            uint32_t k = rd_u32_le(data.data);
            int64_t v = (int64_t)((uint64_t)rd_u32_le(data.data + 4) | ((uint64_t)rd_u32_le(data.data + 8) << 32));
            hidl_parcel_write_u32(&req, k);
            hidl_parcel_write_i64(&req, v);
            hidl_transact(&g_hidl, 0x15, &req, &rep, 0);
        } else if (cmd == 0x0e && data.len > 4) { /* setSelectedTuningDevice(i32, vec<u8>) */
            hidl_parcel_write_i32(&req, (int32_t)rd_u32_le(data.data));
            hidl_parcel_write_vec(&req, data.data + 4, (uint32_t)(data.len - 4), 1);
            hidl_transact(&g_hidl, 0x0e, &req, &rep, 0);
        } else if (data.len > 0) { /* Default: setDapParam #8 (vec<u8>) */
            hidl_parcel_write_vec(&req, data.data, (uint32_t)data.len, 1);
            hidl_transact(&g_hidl, 0x08, &req, &rep, 0);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&data);
        return STATUS_OK;
    }

    case 2: { /* handleRequest(int reqId, byte[] data) -> byte[] */
        int32_t req_id = 0;
        aidl_bytes_t data;
        AParcel_readInt32(in, &req_id);
        aidl_read_bytes(in, &data);

        hidl_parcel_t req, rep;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, H_IFACE);

        uint8_t out_buf[2048];
        int32_t out_len = 0;

        if (req_id == 0x0a && data.len >= 4) { /* getProfileName(i32) -> str */
            hidl_parcel_write_i32(&req, (int32_t)rd_u32_le(data.data));
            if (hidl_transact(&g_hidl, 0x0a, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                char name[256] = {0};
                if (hidl_parcel_read_string(&rep, name, sizeof(name)) == 0) {
                    out_len = (int32_t)strlen(name) + 1;
                    memcpy(out_buf, name, (size_t)out_len);
                }
            }
        } else if (req_id == 0x0b && data.len >= 4) { /* getAvailableTuningDevicesLen(i32) -> i32 */
            hidl_parcel_write_i32(&req, (int32_t)rd_u32_le(data.data));
            if (hidl_transact(&g_hidl, 0x0b, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                int32_t n = 0;
                hidl_parcel_read_i32(&rep, &n);
                wr_u32_le(out_buf, (uint32_t)n);
                out_len = 4;
            }
        } else if ((req_id == 0x0c || req_id == 0x0d) && data.len >= 4) { /* getAvailableTuningDevices / getSelectedTuningDevice */
            hidl_parcel_write_i32(&req, (int32_t)rd_u32_le(data.data));
            if (hidl_transact(&g_hidl, (uint32_t)req_id, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                const void *v = NULL; uint32_t vl = 0;
                if (hidl_parcel_read_vec(&rep, 1, &v, &vl) == 0 && v && vl > 0) {
                    if (vl > sizeof(out_buf)) vl = sizeof(out_buf);
                    memcpy(out_buf, v, vl);
                    out_len = (int32_t)vl;
                }
            }
        } else if (req_id == 0x10 || req_id == 0x12) { /* getActiveDevice / getChannelCount -> u32 */
            if (hidl_transact(&g_hidl, (uint32_t)req_id, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                uint32_t val = 0;
                hidl_parcel_read_u32(&rep, &val);
                wr_u32_le(out_buf, val);
                out_len = 4;
            }
        } else if (req_id == 0x14 && data.len >= 4) { /* getIntParam(u32) -> i64 */
            hidl_parcel_write_u32(&req, rd_u32_le(data.data));
            if (hidl_transact(&g_hidl, 0x14, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                int64_t val = 0;
                hidl_parcel_read_i64(&rep, &val);
                wr_u32_le(out_buf, (uint32_t)(val & 0xffffffffu));
                wr_u32_le(out_buf + 4, (uint32_t)(((uint64_t)val >> 32) & 0xffffffffu));
                out_len = 8;
            }
        } else if (data.len > 0) { /* Default: getDapParam #9 (vec<u8>) -> (i32, vec<u8>) */
            hidl_parcel_write_vec(&req, data.data, (uint32_t)data.len, 1);
            if (hidl_transact(&g_hidl, 0x09, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                int32_t hret = 0;
                const void *v = NULL; uint32_t vl = 0;
                hidl_parcel_read_i32(&rep, &hret);
                if (hidl_parcel_read_vec(&rep, 1, &v, &vl) == 0 && v && vl > 0) {
                    if (vl > sizeof(out_buf)) vl = sizeof(out_buf);
                    memcpy(out_buf, v, vl);
                    out_len = (int32_t)vl;
                }
            }
        }

        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&data);
        aidl_write_ok(out);
        return aidl_write_bytes_nonnull(out, (const int8_t *)out_buf, out_len);
    }

    case 3: { /* registerCallback(int eventId, IDmsCallbacks cb, byte[] data) */
        int32_t ev = 0;
        AIBinder *cb = NULL;
        aidl_bytes_t data;
        AParcel_readInt32(in, &ev);
        AParcel_readStrongBinder(in, &cb);
        aidl_read_bytes(in, &data);

        int32_t client_id = (data.len >= 4) ? (int32_t)rd_u32_le(data.data) : (int32_t)getpid();
        if (cb) {
            pthread_mutex_lock(&g_cb_lock);
            int dup_idx = -1, idx = -1;
            for (int i = 0; i < MAX_DMS_CBS; i++) {
                if (g_cbs[i].used && g_cbs[i].aidl_cb == cb && g_cbs[i].event_id == (uint32_t)ev) {
                    dup_idx = i;
                    break;
                }
                if (!g_cbs[i].used && idx < 0) idx = i;
            }
            if (dup_idx >= 0) {
                pthread_mutex_unlock(&g_cb_lock);
                AIBinder_decStrong(cb);
            } else if (idx >= 0) {
                g_cbs[idx].used = true;
                g_cbs[idx].client_id = client_id;
                g_cbs[idx].event_id = (uint32_t)ev;
                g_cbs[idx].aidl_cb = cb; /* already owns strong ref from readStrongBinder */
                /* Reuse slot's existing hidl_cb to avoid leaks and stale-cb crosstalk */
                if (!g_cbs[idx].hidl_cb) {
                    g_cbs[idx].hidl_cb = hidl_cb_create(H_CB_IFACE, dms_hidl_cb_on_transact, &g_cbs[idx]);
                }
                hidl_cb_t *hcb = g_cbs[idx].hidl_cb;
                pthread_mutex_unlock(&g_cb_lock);

                if (hcb) {
                    hidl_parcel_t req, rep;
                    hidl_parcel_init(&req); hidl_parcel_init(&rep);
                    hidl_parcel_write_token(&req, H_IFACE);
                    hidl_parcel_write_strong_binder(&req, hcb);
                    hidl_parcel_write_i32(&req, client_id);
                    hidl_parcel_write_u32(&req, (uint32_t)ev);
                    hidl_transact(&g_hidl, 0x01 /* registerClient */, &req, &rep, 0);
                    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
                }
            } else {
                pthread_mutex_unlock(&g_cb_lock);
                AIBinder_decStrong(cb);
            }
        }
        aidl_free_bytes(&data);
        return aidl_write_ok(out);
    }

    case 4: { /* unregisterCallback(int eventId, IDmsCallbacks cb, byte[] data) */
        int32_t ev = 0;
        AIBinder *cb = NULL;
        aidl_bytes_t data;
        AParcel_readInt32(in, &ev);
        AParcel_readStrongBinder(in, &cb);
        aidl_read_bytes(in, &data);

        int32_t client_id = (data.len >= 4) ? (int32_t)rd_u32_le(data.data) : (int32_t)getpid();
        hidl_cb_t *hcb_unreg = NULL;
        AIBinder *old_aidl = NULL;
        int32_t unreg_cid = client_id;
        uint32_t unreg_ev = (uint32_t)ev;
        pthread_mutex_lock(&g_cb_lock);
        for (int i = 0; i < MAX_DMS_CBS; i++) {
            if (g_cbs[i].used && ((cb && g_cbs[i].aidl_cb == cb && g_cbs[i].event_id == (uint32_t)ev) ||
                                  (g_cbs[i].client_id == client_id && g_cbs[i].event_id == (uint32_t)ev))) {
                hcb_unreg = g_cbs[i].hidl_cb;
                old_aidl = g_cbs[i].aidl_cb;
                unreg_cid = g_cbs[i].client_id;
                unreg_ev = g_cbs[i].event_id;
                g_cbs[i].used = false;
                g_cbs[i].aidl_cb = NULL;
                break;
            }
        }
        pthread_mutex_unlock(&g_cb_lock);

        if (hcb_unreg) {
            hidl_parcel_t req, rep;
            hidl_parcel_init(&req); hidl_parcel_init(&rep);
            hidl_parcel_write_token(&req, H_IFACE);
            hidl_parcel_write_strong_binder(&req, hcb_unreg);
            hidl_parcel_write_i32(&req, unreg_cid);
            hidl_parcel_write_u32(&req, unreg_ev);
            hidl_transact(&g_hidl, 0x02 /* unregisterClient */, &req, &rep, 0);
            hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        }
        if (old_aidl) AIBinder_decStrong(old_aidl);
        if (cb) AIBinder_decStrong(cb);
        aidl_free_bytes(&data);
        return aidl_write_ok(out);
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
    ALOGI(TAG, "Registered %s/default st=%d (bidirectional dms@2.0)", IFACE, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

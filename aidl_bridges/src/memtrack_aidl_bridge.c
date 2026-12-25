#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "memtrack-aidl-bridge"
#define IFACE_MEMTRACK "android.hardware.memtrack.IMemtrack"
#define I_VER 1
#define I_HASH "25438132a462bf5b6f4334d966c95b70824e66c0"

static hidl_service_t g_hidl = HIDL_SERVICE_INIT("android.hardware.memtrack@1.0::IMemtrack", "default");

typedef struct {
    uint64_t sizeInBytes;
    uint32_t flags;
    uint32_t pad;
} hidl_memtrack_rec_t;

static binder_status_t on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, I_VER, I_HASH, &ret)) return ret;

    switch (code) {
    case 1: { /* getMemory(int pid, MemtrackType type) -> MemtrackRecord[] */
        int32_t pid = 0, type = 0;
        AParcel_readInt32(in, &pid);
        AParcel_readInt32(in, &type);

        hidl_parcel_t req, rep;
        hidl_parcel_init(&req);
        hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "android.hardware.memtrack@1.0::IMemtrack");
        hidl_parcel_write_i32(&req, pid);
        hidl_parcel_write_u32(&req, (uint32_t)type);

        int32_t rc = hidl_transact(&g_hidl, 1 /* getMemory */, &req, &rep, 0);
        aidl_write_ok(out);
        if (rc == 0 && hidl_parcel_read_status(&rep) == 0) {
            int32_t retval = -1;
            hidl_parcel_read_i32(&rep, &retval);
            const void *vec_data = NULL;
            uint32_t count = 0;
            if (retval == 0 && hidl_parcel_read_vec(&rep, sizeof(hidl_memtrack_rec_t), &vec_data, &count) == 0 && count > 0) {
                const hidl_memtrack_rec_t *recs = (const hidl_memtrack_rec_t *)vec_data;
                AParcel_writeInt32(out, (int32_t)count);
                for (uint32_t i = 0; i < count; i++) {
                    int32_t p = aidl_nullable_parcel_begin(out);
                    AParcel_writeInt32(out, (int32_t)recs[i].flags);
                    AParcel_writeInt64(out, (int64_t)recs[i].sizeInBytes);
                    aidl_parcel_end(out, p);
                }
            } else {
                AParcel_writeInt32(out, 0);
            }
        } else {
            AParcel_writeInt32(out, 0);
        }
        hidl_parcel_destroy(&req);
        hidl_parcel_destroy(&rep);
        return STATUS_OK;
    }
    case 2: { /* getGpuDeviceInfo() -> DeviceInfo[] */
        aidl_write_ok(out);
        AParcel_writeInt32(out, 1);
        int32_t p = aidl_nullable_parcel_begin(out);
        AParcel_writeInt32(out, 0);
        aidl_write_str(out, "kgsl-3d0");
        aidl_parcel_end(out, p);
        return STATUS_OK;
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *cls = AIBinder_Class_define(IFACE_MEMTRACK, bridge_default_create, bridge_default_destroy, on_transact);
    AIBinder *b = AIBinder_new(cls, NULL);
    AIBinder_markVintfStability(b);
    binder_status_t st = AServiceManager_addService(b, IFACE_MEMTRACK "/default");
    ALOGI(TAG, "Registered %s/default st=%d", IFACE_MEMTRACK, st);
    ABinderProcess_joinThreadPool();
    return 0;
}

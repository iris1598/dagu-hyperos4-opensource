#ifndef HIDL_CLIENT_H
#define HIDL_CLIENT_H

#include "bionic_bridge.h"

/* Opaque 256-byte buffer matching android::hardware::Parcel (VNDK 30) + scatter-gather arena */
#define HIDL_PARCEL_MAX_HDRS 24
typedef struct {
    uint64_t ptr;
    uint32_t size;
    uint32_t owns;
} hidl_vec_hdr_t; /* 16 bytes: matches hidl_string & hidl_vec<T> ABI */

typedef struct __attribute__((aligned(16))) {
    uint8_t opaque[256];
    hidl_vec_hdr_t hdrs[HIDL_PARCEL_MAX_HDRS];
    uint32_t hdr_count;
    void *owned_bufs[HIDL_PARCEL_MAX_HDRS];
    uint32_t owned_count;
} hidl_parcel_t;


typedef struct {
    const char *fqname;
    const char *instance;
    pthread_mutex_t lock;
    uint32_t handle;
    void *sp_binder; /* retains strong ref to BpHwBinder */
} hidl_service_t;

#define HIDL_SERVICE_INIT(fq, inst) { (fq), (inst), PTHREAD_MUTEX_INITIALIZER, 0, NULL }

/* Universal bidirectional HIDL -> AIDL callback object (subclasses VNDK30 BHwBinder) */
typedef int32_t (*hidl_cb_handler_t)(uint32_t code, const hidl_parcel_t *data,
                                     hidl_parcel_t *reply, uint32_t flags, void *ctx);

typedef struct __attribute__((aligned(16))) {
    uint8_t bhw_mem[128];   /* Live android::hardware::BHwBinder object (48B + margin) */
    const char *iface;      /* e.g. "vendor.xiaomi.hardware.keyboardnanoapp@1.0::INanoappCallback" */
    hidl_cb_handler_t fn;
    void *ctx;
} hidl_cb_t;

void hidl_init(void);
void hidl_parcel_init(hidl_parcel_t *p);
void hidl_parcel_destroy(hidl_parcel_t *p);

int32_t hidl_parcel_write_token(hidl_parcel_t *p, const char *iface);
int32_t hidl_parcel_write_i32(hidl_parcel_t *p, int32_t v);
int32_t hidl_parcel_write_u32(hidl_parcel_t *p, uint32_t v);
int32_t hidl_parcel_write_i64(hidl_parcel_t *p, int64_t v);
int32_t hidl_parcel_write_u64(hidl_parcel_t *p, uint64_t v);
int32_t hidl_parcel_write_f32(hidl_parcel_t *p, float v);
int32_t hidl_parcel_write_f64(hidl_parcel_t *p, double v);
int32_t hidl_parcel_write_u8(hidl_parcel_t *p, uint8_t v);
int32_t hidl_parcel_write_bool(hidl_parcel_t *p, bool v);
int32_t hidl_parcel_write_buffer(hidl_parcel_t *p, const void *buf, size_t len, size_t *out_handle);
int32_t hidl_parcel_write_embedded(hidl_parcel_t *p, const void *buf, size_t len,
                                   size_t *out_handle, size_t parent_handle, size_t parent_offset);
int32_t hidl_parcel_write_string(hidl_parcel_t *p, const char *s);
int32_t hidl_parcel_write_vec(hidl_parcel_t *p, const void *data, uint32_t count, size_t elem_size);
int32_t hidl_parcel_write_strong_binder(hidl_parcel_t *p, hidl_cb_t *cb);

int32_t hidl_parcel_read_i32(const hidl_parcel_t *p, int32_t *v);
int32_t hidl_parcel_read_u32(const hidl_parcel_t *p, uint32_t *v);
int32_t hidl_parcel_read_i64(const hidl_parcel_t *p, int64_t *v);
int32_t hidl_parcel_read_u64(const hidl_parcel_t *p, uint64_t *v);
int32_t hidl_parcel_read_f32(const hidl_parcel_t *p, float *v);
int32_t hidl_parcel_read_f64(const hidl_parcel_t *p, double *v);
int32_t hidl_parcel_read_u8(const hidl_parcel_t *p, uint8_t *v);
int32_t hidl_parcel_read_bool(const hidl_parcel_t *p, bool *v);
int32_t hidl_parcel_enforce_interface(const hidl_parcel_t *p, const char *iface);
int32_t hidl_parcel_read_buffer(const hidl_parcel_t *p, size_t len, size_t *out_handle, const void **out_ptr);
int32_t hidl_parcel_read_embedded(const hidl_parcel_t *p, size_t len, size_t *out_handle,
                                  size_t parent_handle, size_t parent_offset, const void **out_ptr);
int32_t hidl_parcel_read_status(const hidl_parcel_t *p);
int32_t hidl_parcel_read_string(const hidl_parcel_t *p, char *buf, size_t cap);
int32_t hidl_parcel_read_string_alloc(const hidl_parcel_t *p, char **out_str);
int32_t hidl_parcel_read_vec(const hidl_parcel_t *p, size_t elem_size, const void **out_data, uint32_t *out_count);

/* Create a live BHwBinder callback object to pass into remote HIDL services */
hidl_cb_t *hidl_cb_create(const char *iface, hidl_cb_handler_t fn, void *ctx);

/* Resolve & cache remote HIDL service handle via hwservicemanager (handle 0) */
uint32_t hidl_get_handle(hidl_service_t *svc);
void hidl_invalidate(hidl_service_t *svc);

/* Perform raw transaction on resolved service (auto-resolves, retries once on DEAD_OBJECT) */
int32_t hidl_transact(hidl_service_t *svc, uint32_t code, hidl_parcel_t *req, hidl_parcel_t *rep, uint32_t flags);

#endif /* HIDL_CLIENT_H */

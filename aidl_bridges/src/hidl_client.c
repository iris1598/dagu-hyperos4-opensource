#include "hidl_client.h"

/* Direct VNDK30 libhidlbase.so & libutils.so C++ mangled symbols */
extern void _ZN7android8hardware12ProcessState4selfEv(void);
extern void _ZN7android8hardware12ProcessState15startThreadPoolEv(void *ps);
extern void *_ZN7android8hardware14IPCThreadState4selfEv(void);
extern int32_t _ZN7android8hardware14IPCThreadState8transactEijRKNS0_6ParcelEPS2_j(
    void *ipc, int32_t handle, uint32_t code, const void *data, void *reply, uint32_t flags);

extern void _ZN7android8hardware9BHwBinderC1Ev(void *bhw);
extern void _ZNK7android7RefBase9incStrongEPKv(const void *refbase, const void *id);
extern void _ZNK7android7RefBase9decStrongEPKv(const void *refbase, const void *id);

extern void _ZN7android8hardware6ParcelC1Ev(void *p);
extern void _ZN7android8hardware6ParcelD1Ev(void *p);
extern int32_t _ZN7android8hardware6Parcel19writeInterfaceTokenEPKc(void *p, const char *iface);
extern int32_t _ZN7android8hardware6Parcel10writeInt32Ei(void *p, int32_t v);
extern int32_t _ZN7android8hardware6Parcel11writeUint32Ej(void *p, uint32_t v);
extern int32_t _ZN7android8hardware6Parcel10writeInt64El(void *p, int64_t v);
extern int32_t _ZN7android8hardware6Parcel11writeUint64Em(void *p, uint64_t v);
extern int32_t _ZN7android8hardware6Parcel10writeFloatEf(void *p, float v);
extern int32_t _ZN7android8hardware6Parcel11writeDoubleEd(void *p, double v);
extern int32_t _ZN7android8hardware6Parcel10writeUint8Eh(void *p, uint8_t v);
extern int32_t _ZN7android8hardware6Parcel11writeBufferEPKvmPm(void *p, const void *buf, size_t len, size_t *h);
extern int32_t _ZN7android8hardware6Parcel19writeEmbeddedBufferEPKvmPmmm(
    void *p, const void *buf, size_t len, size_t *h, size_t parent_h, size_t parent_off);
extern int32_t _ZN7android8hardware6Parcel17writeStrongBinderERKNS_2spINS0_7IBinderEEE(void *p, void *const *sp_ibinder);

extern int32_t _ZNK7android8hardware6Parcel9readInt32EPi(const void *p, int32_t *v);
extern int32_t _ZNK7android8hardware6Parcel10readUint32EPj(const void *p, uint32_t *v);
extern int32_t _ZNK7android8hardware6Parcel9readInt64EPl(const void *p, int64_t *v);
extern int32_t _ZNK7android8hardware6Parcel10readUint64EPm(const void *p, uint64_t *v);
extern int32_t _ZNK7android8hardware6Parcel9readFloatEPf(const void *p, float *v);
extern int32_t _ZNK7android8hardware6Parcel10readDoubleEPd(const void *p, double *v);
extern int32_t _ZNK7android8hardware6Parcel9readUint8EPh(const void *p, uint8_t *v);
extern int32_t _ZNK7android8hardware6Parcel8readBoolEPb(const void *p, bool *v);
extern bool    _ZNK7android8hardware6Parcel16enforceInterfaceEPKc(const void *p, const char *iface);
extern int32_t _ZNK7android8hardware6Parcel10readBufferEmPmPPKv(const void *p, size_t len, size_t *h, const void **ptr);
extern int32_t _ZNK7android8hardware6Parcel18readEmbeddedBufferEmPmmmPPKv(
    const void *p, size_t len, size_t *h, size_t parent_h, size_t parent_off, const void **ptr);
extern int32_t _ZNK7android8hardware6Parcel16readStrongBinderEPNS_2spINS0_7IBinderEEE(const void *p, void **sp_out);

/* Call android::hardware::ProcessState::self() using AArch64 x8 indirect return ABI */
static void *call_hidl_process_state_self(void) {
    void *sp_slot = NULL;
    register void *x8_reg __asm__("x8") = &sp_slot;
    __asm__ volatile(
        "bl _ZN7android8hardware12ProcessState4selfEv\n"
        : "+r"(x8_reg), "=m"(sp_slot)
        :
        : "x0","x1","x2","x3","x4","x5","x6","x7","x9","x10","x11","x12","x13","x14","x15","x16","x17","x30","memory"
    );
    return sp_slot;
}

void hidl_init(void) {
    void *ps = call_hidl_process_state_self();
    if (ps) {
        _ZN7android8hardware12ProcessState15startThreadPoolEv(ps);
    }
}

void hidl_parcel_init(hidl_parcel_t *p) {
    memset(p, 0, sizeof(*p));
    _ZN7android8hardware6ParcelC1Ev(p->opaque);
}

void hidl_parcel_destroy(hidl_parcel_t *p) {
    _ZN7android8hardware6ParcelD1Ev(p->opaque);
    for (uint32_t i = 0; i < p->owned_count && i < HIDL_PARCEL_MAX_HDRS; i++) {
        free(p->owned_bufs[i]);
        p->owned_bufs[i] = NULL;
    }
    p->owned_count = 0;
    p->hdr_count = 0;
}

int32_t hidl_parcel_write_token(hidl_parcel_t *p, const char *iface) {
    return _ZN7android8hardware6Parcel19writeInterfaceTokenEPKc(p->opaque, iface);
}
int32_t hidl_parcel_write_i32(hidl_parcel_t *p, int32_t v) { return _ZN7android8hardware6Parcel10writeInt32Ei(p->opaque, v); }
int32_t hidl_parcel_write_u32(hidl_parcel_t *p, uint32_t v) { return _ZN7android8hardware6Parcel11writeUint32Ej(p->opaque, v); }
int32_t hidl_parcel_write_i64(hidl_parcel_t *p, int64_t v) { return _ZN7android8hardware6Parcel10writeInt64El(p->opaque, v); }
int32_t hidl_parcel_write_u64(hidl_parcel_t *p, uint64_t v) { return _ZN7android8hardware6Parcel11writeUint64Em(p->opaque, v); }
int32_t hidl_parcel_write_f32(hidl_parcel_t *p, float v) { return _ZN7android8hardware6Parcel10writeFloatEf(p->opaque, v); }
int32_t hidl_parcel_write_f64(hidl_parcel_t *p, double v) { return _ZN7android8hardware6Parcel11writeDoubleEd(p->opaque, v); }
int32_t hidl_parcel_write_u8(hidl_parcel_t *p, uint8_t v) { return _ZN7android8hardware6Parcel10writeUint8Eh(p->opaque, v); }
int32_t hidl_parcel_write_bool(hidl_parcel_t *p, bool v) { return _ZN7android8hardware6Parcel10writeUint8Eh(p->opaque, v ? 1 : 0); }

int32_t hidl_parcel_write_buffer(hidl_parcel_t *p, const void *buf, size_t len, size_t *out_handle) {
    return _ZN7android8hardware6Parcel11writeBufferEPKvmPm(p->opaque, buf, len, out_handle);
}

int32_t hidl_parcel_write_embedded(hidl_parcel_t *p, const void *buf, size_t len,
                                   size_t *out_handle, size_t parent_handle, size_t parent_offset) {
    return _ZN7android8hardware6Parcel19writeEmbeddedBufferEPKvmPmmm(
        p->opaque, buf, len, out_handle, parent_handle, parent_offset);
}

int32_t hidl_parcel_write_string(hidl_parcel_t *p, const char *s) {
    if (!s) s = "";
    if (p->hdr_count >= HIDL_PARCEL_MAX_HDRS || p->owned_count >= HIDL_PARCEL_MAX_HDRS)
        return -ENOMEM;
    uint32_t len = (uint32_t)strlen(s);
    char *copy = (char *)malloc((size_t)len + 1);
    if (!copy) return -ENOMEM;
    memcpy(copy, s, (size_t)len + 1);
    p->owned_bufs[p->owned_count++] = copy;

    hidl_vec_hdr_t *hdr = &p->hdrs[p->hdr_count++];
    hdr->ptr = 0;
    hdr->size = len;
    hdr->owns = 1;

    size_t parent = 0, child = 0;
    int32_t rc = hidl_parcel_write_buffer(p, hdr, sizeof(*hdr), &parent);
    if (rc != 0) return rc;
    return hidl_parcel_write_embedded(p, copy, (size_t)len + 1, &child, parent, 0);
}

int32_t hidl_parcel_write_vec(hidl_parcel_t *p, const void *data, uint32_t count, size_t elem_size) {
    if (p->hdr_count >= HIDL_PARCEL_MAX_HDRS || p->owned_count >= HIDL_PARCEL_MAX_HDRS)
        return -ENOMEM;
    size_t nbytes = (size_t)count * elem_size;
    void *copy = malloc(nbytes > 0 ? nbytes : 1);
    if (!copy) return -ENOMEM;
    if (nbytes > 0 && data) memcpy(copy, data, nbytes);
    else ((uint8_t *)copy)[0] = 0;
    p->owned_bufs[p->owned_count++] = copy;

    hidl_vec_hdr_t *hdr = &p->hdrs[p->hdr_count++];
    hdr->ptr = 0;
    hdr->size = count;
    hdr->owns = 1;

    size_t parent = 0, child = 0;
    int32_t rc = hidl_parcel_write_buffer(p, hdr, sizeof(*hdr), &parent);
    if (rc != 0) return rc;
    return hidl_parcel_write_embedded(p, copy, nbytes, &child, parent, 0);
}

int32_t hidl_parcel_write_strong_binder(hidl_parcel_t *p, hidl_cb_t *cb) {
    void *ptr = cb ? (void *)cb->bhw_mem : NULL;
    return _ZN7android8hardware6Parcel17writeStrongBinderERKNS_2spINS0_7IBinderEEE(p->opaque, &ptr);
}

int32_t hidl_parcel_read_i32(const hidl_parcel_t *p, int32_t *v) { return _ZNK7android8hardware6Parcel9readInt32EPi(p->opaque, v); }
int32_t hidl_parcel_read_u32(const hidl_parcel_t *p, uint32_t *v) { return _ZNK7android8hardware6Parcel10readUint32EPj(p->opaque, v); }
int32_t hidl_parcel_read_i64(const hidl_parcel_t *p, int64_t *v) { return _ZNK7android8hardware6Parcel9readInt64EPl(p->opaque, v); }
int32_t hidl_parcel_read_u64(const hidl_parcel_t *p, uint64_t *v) { return _ZNK7android8hardware6Parcel10readUint64EPm(p->opaque, v); }
int32_t hidl_parcel_read_f32(const hidl_parcel_t *p, float *v) { return _ZNK7android8hardware6Parcel9readFloatEPf(p->opaque, v); }
int32_t hidl_parcel_read_f64(const hidl_parcel_t *p, double *v) { return _ZNK7android8hardware6Parcel10readDoubleEPd(p->opaque, v); }
int32_t hidl_parcel_read_u8(const hidl_parcel_t *p, uint8_t *v) { return _ZNK7android8hardware6Parcel9readUint8EPh(p->opaque, v); }
int32_t hidl_parcel_read_bool(const hidl_parcel_t *p, bool *v) { return _ZNK7android8hardware6Parcel8readBoolEPb(p->opaque, v); }
int32_t hidl_parcel_enforce_interface(const hidl_parcel_t *p, const char *iface) {
    return _ZNK7android8hardware6Parcel16enforceInterfaceEPKc(p->opaque, iface) ? 0 : -1;
}

int32_t hidl_parcel_read_buffer(const hidl_parcel_t *p, size_t len, size_t *out_handle, const void **out_ptr) {
    return _ZNK7android8hardware6Parcel10readBufferEmPmPPKv(p->opaque, len, out_handle, out_ptr);
}

int32_t hidl_parcel_read_embedded(const hidl_parcel_t *p, size_t len, size_t *out_handle,
                                  size_t parent_handle, size_t parent_offset, const void **out_ptr) {
    return _ZNK7android8hardware6Parcel18readEmbeddedBufferEmPmmmPPKv(
        p->opaque, len, out_handle, parent_handle, parent_offset, out_ptr);
}

int32_t hidl_parcel_read_status(const hidl_parcel_t *p) {
    int32_t ex = 0;
    int32_t rc = hidl_parcel_read_i32(p, &ex);
    if (rc != 0) return rc;
    return ex; /* 0 == OK */
}

int32_t hidl_parcel_read_string(const hidl_parcel_t *p, char *buf, size_t cap) {
    if (cap == 0) return -EINVAL;
    buf[0] = '\0';
    size_t parent = 0, child = 0;
    const void *hdr_ptr = NULL;
    int32_t rc = hidl_parcel_read_buffer(p, sizeof(hidl_vec_hdr_t), &parent, &hdr_ptr);
    if (rc != 0 || !hdr_ptr) return rc ? rc : -EINVAL;
    hidl_vec_hdr_t hdr;
    memcpy(&hdr, hdr_ptr, sizeof(hdr));
    const void *str_ptr = NULL;
    rc = hidl_parcel_read_embedded(p, (size_t)hdr.size + 1, &child, parent, 0, &str_ptr);
    if (rc != 0 || !str_ptr) return rc ? rc : -EINVAL;
    size_t n = hdr.size;
    if (n >= cap) n = cap - 1;
    memcpy(buf, str_ptr, n);
    buf[n] = '\0';
    return 0;
}

int32_t hidl_parcel_read_string_alloc(const hidl_parcel_t *p, char **out_str) {
    *out_str = NULL;
    size_t parent = 0, child = 0;
    const void *hdr_ptr = NULL;
    int32_t rc = hidl_parcel_read_buffer(p, sizeof(hidl_vec_hdr_t), &parent, &hdr_ptr);
    if (rc != 0 || !hdr_ptr) return rc ? rc : -EINVAL;
    hidl_vec_hdr_t hdr;
    memcpy(&hdr, hdr_ptr, sizeof(hdr));
    const void *str_ptr = NULL;
    rc = hidl_parcel_read_embedded(p, (size_t)hdr.size + 1, &child, parent, 0, &str_ptr);
    if (rc != 0 || !str_ptr) return rc ? rc : -EINVAL;
    char *s = (char *)malloc((size_t)hdr.size + 1);
    if (!s) return -ENOMEM;
    memcpy(s, str_ptr, hdr.size);
    s[hdr.size] = '\0';
    *out_str = s;
    return 0;
}

int32_t hidl_parcel_read_vec(const hidl_parcel_t *p, size_t elem_size, const void **out_data, uint32_t *out_count) {
    *out_data = NULL;
    *out_count = 0;
    size_t parent = 0, child = 0;
    const void *hdr_ptr = NULL;
    int32_t rc = hidl_parcel_read_buffer(p, sizeof(hidl_vec_hdr_t), &parent, &hdr_ptr);
    if (rc != 0 || !hdr_ptr) return rc ? rc : -EINVAL;
    hidl_vec_hdr_t hdr;
    memcpy(&hdr, hdr_ptr, sizeof(hdr));
    const void *data_ptr = NULL;
    rc = hidl_parcel_read_embedded(p, (size_t)hdr.size * elem_size, &child, parent, 0, &data_ptr);
    if (rc != 0) return rc;
    *out_data = data_ptr;
    *out_count = hdr.size;
    return 0;
}

/* =========================================================================
 * Universal Bidirectional HIDL Callback Host (VNDK30 BHwBinder subclass)
 * ========================================================================= */
static void *g_cb_vtable_storage[32];
static bool g_cb_vtable_ready = false;
static pthread_mutex_t g_cb_vt_lock = PTHREAD_MUTEX_INITIALIZER;

/* Invokes std::function<void(Parcel&)> passed by BHwBinder::transact in x5 if non-null */
static void invoke_hidl_reply_cb(void *std_fn, hidl_parcel_t *reply) {
    if (!std_fn || !reply) return;
    /* libc++ std::function: offset +32 holds __f_ (pointer to __base, NULL if empty) */
    void *f_ptr = *(void **)((uint8_t *)std_fn + 32);
    if (!f_ptr) return;
    /* __base vtable slot 6 (offset +48) is operator()(Parcel&) */
    void **vt = *(void ***)f_ptr;
    void (*call_op)(void *, void *) = (void (*)(void *, void *))vt[6];
    if (call_op) call_op(f_ptr, reply->opaque);
}

static int32_t hidl_cb_on_transact_trampoline(void *self, uint32_t code,
                                              const void *data_p, void *reply_p,
                                              uint32_t flags, void *std_fn_cb) {
    hidl_cb_t *cb = (hidl_cb_t *)self;
    const hidl_parcel_t *data = (const hidl_parcel_t *)data_p;
    hidl_parcel_t *reply = (hidl_parcel_t *)reply_p;

    /* Standard HIDL IBase meta-transactions */
    /* NOTE: reply_p is a 128-byte android::hardware::Parcel owned by libhidlbase, NOT an 840-byte
     * hidl_parcel_t! Never call hidl_parcel_write_string/write_vec on reply; use stack-local headers. */
    if (code == 256136003u /* interfaceDescriptor */) {
        if (reply) {
            const char *desc = cb->iface ? cb->iface : "android.hidl.base@1.0::IBase";
            uint32_t dlen = (uint32_t)strlen(desc);
            hidl_vec_hdr_t hdr = { 0, dlen, 1 };
            size_t parent = 0, child = 0;
            hidl_parcel_write_i32(reply, 0);
            hidl_parcel_write_buffer(reply, &hdr, sizeof(hdr), &parent);
            hidl_parcel_write_embedded(reply, desc, (size_t)dlen + 1, &child, parent, 0);
            invoke_hidl_reply_cb(std_fn_cb, reply);
        }
        return 0;
    }
    if (code == 256067662u /* interfaceChain */) {
        if (reply) {
            const char *chain[2] = { cb->iface ? cb->iface : "android.hidl.base@1.0::IBase", "android.hidl.base@1.0::IBase" };
            hidl_parcel_write_i32(reply, 0);
            hidl_vec_hdr_t outer = { 0, 2, 1 };
            size_t oh = 0, eh = 0, sh = 0;
            hidl_parcel_write_buffer(reply, &outer, sizeof(outer), &oh);
            hidl_vec_hdr_t elems[2] = {
                { 0, (uint32_t)strlen(chain[0]), 1 },
                { 0, (uint32_t)strlen(chain[1]), 1 },
            };
            hidl_parcel_write_embedded(reply, elems, sizeof(elems), &eh, oh, 0);
            hidl_parcel_write_embedded(reply, chain[0], elems[0].size + 1, &sh, eh, 0);
            hidl_parcel_write_embedded(reply, chain[1], elems[1].size + 1, &sh, eh, sizeof(hidl_vec_hdr_t));
            invoke_hidl_reply_cb(std_fn_cb, reply);
        }
        return 0;
    }
    if (code == 256921159u /* ping */ || code == 256462420u /* notifySyspropsChanged */) {
        if (reply && !(flags & FLAG_ONEWAY)) {
            hidl_parcel_write_i32(reply, 0);
            invoke_hidl_reply_cb(std_fn_cb, reply);
        }
        return 0;
    }

    int32_t rc = 0;
    if (cb->fn) {
        rc = cb->fn(code, data, reply, flags, cb->ctx);
    }
    if (reply && !(flags & FLAG_ONEWAY)) {
        invoke_hidl_reply_cb(std_fn_cb, reply);
    }
    return rc;
}

hidl_cb_t *hidl_cb_create(const char *iface, hidl_cb_handler_t fn, void *ctx) {
    hidl_cb_t *cb = (hidl_cb_t *)calloc(1, sizeof(*cb));
    if (!cb) return NULL;
    cb->iface = iface;
    cb->fn = fn;
    cb->ctx = ctx;

    /* Run real VNDK30 android::hardware::BHwBinder::BHwBinder() */
    _ZN7android8hardware9BHwBinderC1Ev(cb->bhw_mem);

    /* Clone runtime primary vtable (preserving [-3..-1] vbase/offset/RTTI header) and hook slot 11 (+88 = onTransact) */
    pthread_mutex_lock(&g_cb_vt_lock);
    if (!g_cb_vtable_ready) {
        void **orig_vptr = *(void ***)cb->bhw_mem;
        memcpy(g_cb_vtable_storage, orig_vptr - 4, 24 * sizeof(void *));
        /* Slot 11 (offset +88 bytes from vptr) is BHwBinder::onTransact */
        g_cb_vtable_storage[4 + 11] = (void *)hidl_cb_on_transact_trampoline;
        g_cb_vtable_ready = true;
    }
    pthread_mutex_unlock(&g_cb_vt_lock);

    *(void **)cb->bhw_mem = &g_cb_vtable_storage[4];

    /* Keep 1 strong reference on RefBase subobject (offset +0x20 verified in BHwBinder::C1Ev) */
    _ZNK7android7RefBase9incStrongEPKv(cb->bhw_mem + 0x20, cb);
    return cb;
}

static uint32_t hidl_resolve_locked(hidl_service_t *svc) {
    if (svc->handle != 0) return svc->handle;
    hidl_parcel_t req, rep;
    hidl_parcel_init(&req);
    hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, "android.hidl.manager@1.0::IServiceManager");
    hidl_parcel_write_string(&req, svc->fqname);
    hidl_parcel_write_string(&req, svc->instance ? svc->instance : "default");

    void *ipc = _ZN7android8hardware14IPCThreadState4selfEv();
    int32_t rc = _ZN7android8hardware14IPCThreadState8transactEijRKNS0_6ParcelEPS2_j(
        ipc, 0 /* hwservicemanager */, 1 /* get */, req.opaque, rep.opaque, 0);
    uint32_t handle = 0;
    if (rc == 0) {
        int32_t st = hidl_parcel_read_status(&rep);
        if (st == 0) {
            void *sp_b = NULL;
            if (_ZNK7android8hardware6Parcel16readStrongBinderEPNS_2spINS0_7IBinderEEE(rep.opaque, &sp_b) == 0 && sp_b) {
                /* BpHwBinder::mHandle is at offset +8 on AArch64 VNDK30 libhidlbase */
                handle = *(uint32_t *)((uint8_t *)sp_b + 8);
                svc->sp_binder = sp_b;
                svc->handle = handle;
            }
        }
    }
    hidl_parcel_destroy(&req);
    hidl_parcel_destroy(&rep);
    return handle;
}

uint32_t hidl_get_handle(hidl_service_t *svc) {
    pthread_mutex_lock(&svc->lock);
    uint32_t h = hidl_resolve_locked(svc);
    pthread_mutex_unlock(&svc->lock);
    return h;
}

void hidl_invalidate(hidl_service_t *svc) {
    void *old_sp = NULL;
    pthread_mutex_lock(&svc->lock);
    svc->handle = 0;
    old_sp = svc->sp_binder;
    svc->sp_binder = NULL;
    pthread_mutex_unlock(&svc->lock);
    if (old_sp) {
        /* Itanium C++ ABI: IBinder's virtual base RefBase offset sits at vptr[-3]. */
        const ptrdiff_t *vptr = *(const ptrdiff_t *const *)old_sp;
        if (vptr) {
            ptrdiff_t vbo = vptr[-3];
            if (vbo >= 16 && vbo <= 256) {
                _ZNK7android7RefBase9decStrongEPKv((const uint8_t *)old_sp + vbo, old_sp);
            }
        }
    }
}

int32_t hidl_transact(hidl_service_t *svc, uint32_t code, hidl_parcel_t *req, hidl_parcel_t *rep, uint32_t flags) {
    uint32_t h = hidl_get_handle(svc);
    if (h == 0) return STATUS_NAME_NOT_FOUND;
    void *ipc = _ZN7android8hardware14IPCThreadState4selfEv();
    int32_t rc = _ZN7android8hardware14IPCThreadState8transactEijRKNS0_6ParcelEPS2_j(
        ipc, (int32_t)h, code, req->opaque, rep->opaque, flags);
    if (rc == STATUS_DEAD_OBJECT) {
        hidl_invalidate(svc);
        h = hidl_get_handle(svc);
        if (h != 0) {
            rc = _ZN7android8hardware14IPCThreadState8transactEijRKNS0_6ParcelEPS2_j(
                ipc, (int32_t)h, code, req->opaque, rep->opaque, flags);
        }
    }
    return rc;
}

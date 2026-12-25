#include "bionic_bridge.h"
#include "hidl_client.h"

#define TAG "misys-aidl-bridge"
#define IFACE_CORE "vendor.xiaomi.hardware.misys.core.IMiSysCore"
#define HASH_CORE  "603c35ccdc2e5807ecf191320230571c2da68518"
#define IFACE_IMPL "vendor.xiaomi.hardware.misys.common.IMiSysImpl"
#define HASH_IMPL  "89ea0007b0ca52d0b01833b7b78a2762062d9267"
#define H_VCAM_CB  "vendor.xiaomi.hardware.misys@2.0::IVCameraCallback"

static hidl_service_t g_m1 = HIDL_SERVICE_INIT("vendor.xiaomi.hardware.misys@1.0::IMiSys", "default");
static hidl_service_t g_m2 = HIDL_SERVICE_INIT("vendor.xiaomi.hardware.misys@2.0::IMiSys", "default");
static hidl_service_t g_m3 = HIDL_SERVICE_INIT("vendor.xiaomi.hardware.misys@3.0::IMiSys", "default");
static hidl_service_t g_m4 = HIDL_SERVICE_INIT("vendor.xiaomi.hardware.misys@4.0::IMiSys", "default");

static pthread_mutex_t g_vcam_lock = PTHREAD_MUTEX_INITIALIZER;
static AIBinder *g_vcam_aidl_cb = NULL;
static hidl_cb_t *g_vcam_hidl_cb = NULL;

static int32_t on_hidl_vcam_cb(uint32_t code, const hidl_parcel_t *data,
                               hidl_parcel_t *reply, uint32_t flags, void *ctx) {
    (void)reply; (void)flags; (void)ctx;
    if (hidl_parcel_enforce_interface(data, H_VCAM_CB) != 0 || code != 1) return 0;
    int32_t st_val = 0;
    hidl_parcel_read_i32(data, &st_val);
    pthread_mutex_lock(&g_vcam_lock);
    AIBinder *cb = g_vcam_aidl_cb;
    if (cb) AIBinder_incStrong(cb);
    pthread_mutex_unlock(&g_vcam_lock);
    if (cb) {
        AParcel *in = NULL, *out = NULL;
        static AIBinder_Class *g_vcam_cb_cls = NULL;
        bridge_cb_associate(cb, &g_vcam_cb_cls, "vendor.xiaomi.hardware.misys.common.IVCameraCallback");
        if (AIBinder_prepareTransaction(cb, &in) == STATUS_OK && in) {
            AParcel_writeInt32(in, st_val);
            AIBinder_transact(cb, 1 /* stateChangeTo */, &in, &out, FLAG_ONEWAY);
            if (out) AParcel_delete(out);
        }
        AIBinder_decStrong(cb);
    }
    return 0;
}

static int64_t hidl_get_partition_size(const char *path, const char *name) {
    hidl_parcel_t req, rep;
    int64_t sz = 0;
    hidl_parcel_init(&req); hidl_parcel_init(&rep);
    hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@4.0::IMiSys");
    hidl_parcel_write_string(&req, path ? path : "");
    hidl_parcel_write_string(&req, name ? name : "");
    if (hidl_transact(&g_m4, 1, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
        const void *p = NULL; size_t h = 0;
        if (hidl_parcel_read_buffer(&rep, 16, &h, &p) == 0 && p) sz = *(const int64_t *)p;
    }
    hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
    return sz;
}

/* Reads Ashmem parcelable: (nonnull int32, parcel_size int32, ParcelFileDescriptor fd, int64 size) */
static bool read_ashmem_parcelable(const AParcel *in, int *out_fd, int64_t *out_sz) {
    *out_fd = -1; *out_sz = 0;
    int32_t nonnull = 0;
    if (AParcel_readInt32(in, &nonnull) != STATUS_OK || nonnull == 0) return false;
    int32_t start = AParcel_getDataPosition(in);
    int32_t psize = 0;
    if (AParcel_readInt32(in, &psize) != STATUS_OK || psize < 4) return false;
    AParcel_readParcelFileDescriptor(in, out_fd);
    AParcel_readInt64(in, out_sz);
    AParcel_setDataPosition(in, start + psize);
    return (*out_fd >= 0);
}

static void write_dir_file_list(const char *dir_path, AParcel *out) {
    typedef struct { char name[256]; int64_t size; int64_t mtime; } finfo_t;
    finfo_t *list = NULL;
    int32_t count = 0, cap = 0;
    if (dir_path && dir_path[0]) {
        DIR *d = opendir(dir_path);
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL && count < 512) {
                if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
                if (count >= cap) {
                    int32_t ncap = cap ? cap * 2 : 32;
                    finfo_t *nl = (finfo_t *)realloc(list, (size_t)ncap * sizeof(finfo_t));
                    if (!nl) break;
                    list = nl; cap = ncap;
                }
                char full[512];
                snprintf(full, sizeof(full), "%s/%s", dir_path, de->d_name);
                struct stat st;
                memset(&st, 0, sizeof(st));
                stat(full, &st);
                strncpy(list[count].name, de->d_name, 255);
                list[count].name[255] = '\0';
                list[count].size = st.st_size;
                list[count].mtime = st.st_mtim.tv_sec;
                count++;
            }
            closedir(d);
        }
    }
    aidl_write_ok(out);
    AParcel_writeInt32(out, count);
    for (int32_t i = 0; i < count; i++) {
        int32_t pos = aidl_nullable_parcel_begin(out);
        aidl_write_str(out, list[i].name);
        AParcel_writeInt64(out, list[i].size);
        AParcel_writeInt64(out, list[i].mtime);
        aidl_parcel_end(out, pos);
    }
    if (list) free(list);
}

static binder_status_t core_on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, 1, HASH_CORE, &ret)) return ret;

    switch (code) {
    case 1: { /* GetPartitionSize(path, name) -> int64 */
        aidl_str_t p, n;
        aidl_read_str(in, &p); aidl_read_str(in, &n);
        int64_t sz = hidl_get_partition_size(p.buf, n.buf);
        aidl_free_str(&p); aidl_free_str(&n);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, sz);
    }
    case 2: { /* ChmodFile(path, mode) */
        aidl_str_t p; int32_t mode = 0;
        aidl_read_str(in, &p); AParcel_readInt32(in, &mode);
        if (p.buf) chmod(p.buf, (mode_t)mode);
        aidl_free_str(&p);
        return aidl_write_ok(out);
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

static binder_status_t impl_on_transact(AIBinder *b, transaction_code_t code, const AParcel *in, AParcel *out) {
    binder_status_t ret = STATUS_OK;
    if (aidl_handle_meta(code, out, 3, HASH_IMPL, &ret)) return ret;

    hidl_parcel_t req, rep;
    switch (code) {
    case 1:   /* DirListFiles(path) -> FileInfo[] */
    case 0x16: { /* DirIntgrFiles(path) -> FileInfo[] */
        aidl_str_t p; aidl_read_str(in, &p);
        write_dir_file_list(p.buf, out);
        aidl_free_str(&p);
        return STATUS_OK;
    }
    case 2: { /* EraseFileOrDirectory -> m1 #4 */
        aidl_str_t p, f;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@1.0::IMiSys");
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, f.buf ? f.buf : "");
        hidl_transact(&g_m1, 4, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&f);
        return aidl_write_ok(out);
    }
    case 3: { /* MiSysReadFile(path, file) -> str (POSIX + m1 #3 fallback) */
        aidl_str_t p, f;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        char full[512], content[4096] = {0};
        if (p.buf && f.buf) {
            snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
            if (sysfs_read_str(full, content, sizeof(content)) < 0) {
                hidl_parcel_init(&req); hidl_parcel_init(&rep);
                hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@1.0::IMiSys");
                hidl_parcel_write_string(&req, p.buf);
                hidl_parcel_write_string(&req, f.buf);
                if (hidl_transact(&g_m1, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                    /* IReadResult { hidl_string data; IResultValue value; } */
                    size_t ph = 0, ch = 0; const void *rp = NULL, *sp = NULL;
                    if (hidl_parcel_read_buffer(&rep, 24, &ph, &rp) == 0 && rp) {
                        /* IReadResult { IResultValue value (@0); hidl_string data (@8); } */
                        hidl_vec_hdr_t sh; memcpy(&sh, (const uint8_t *)rp + 8, sizeof(sh));
                        if (sh.size > 0 && sh.size <= 1048576 && hidl_parcel_read_embedded(&rep, sh.size + 1, &ch, ph, 8, &sp) == 0 && sp) {
                            size_t n = sh.size < sizeof(content) - 1 ? sh.size : sizeof(content) - 1;
                            memcpy(content, sp, n); content[n] = '\0';
                        }
                    }
                }
                hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
            }
        }
        aidl_free_str(&p); aidl_free_str(&f);
        aidl_write_ok(out);
        return aidl_write_str(out, content);
    }
    case 4: { /* MiSysWriteFile -> m1 #2 */
        aidl_str_t p, f, d; int32_t len = 0; int8_t mode = 0;
        aidl_read_str(in, &p); aidl_read_str(in, &f); aidl_read_str(in, &d);
        AParcel_readInt32(in, &len); AParcel_readByte(in, &mode);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@1.0::IMiSys");
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, f.buf ? f.buf : "");
        hidl_parcel_write_string(&req, d.buf ? d.buf : "");
        hidl_parcel_write_u32(&req, (uint32_t)len);
        hidl_parcel_write_u8(&req, (uint8_t)mode);
        hidl_transact(&g_m1, 2, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&f); aidl_free_str(&d);
        return aidl_write_ok(out);
    }
    case 5: { /* IsExists -> m2 #4 + access() fallback */
        aidl_str_t p, f; bool ex = false;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, f.buf ? f.buf : "");
        if (hidl_transact(&g_m2, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
            hidl_parcel_read_bool(&rep, &ex);
        } else if (p.buf && f.buf) {
            char full[512]; snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
            ex = (access(full, F_OK) == 0);
        }
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&f);
        aidl_write_ok(out);
        return AParcel_writeBool(out, ex);
    }
    case 6: { /* MiSysCreateFolder -> m2 #1 */
        aidl_str_t p, f;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, f.buf ? f.buf : "");
        hidl_transact(&g_m2, 1, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&f);
        return aidl_write_ok(out);
    }
    case 7: { /* MiSysReadBuffer(path, file) -> byte[] (m2 #3 + direct read fallback) */
        aidl_str_t p, f;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        uint8_t *buf = NULL; int32_t blen = 0;
        if (p.buf && f.buf) {
            char full[512]; snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
            int fd = open(full, O_RDONLY | O_CLOEXEC);
            if (fd >= 0) {
                struct stat st;
                if (fstat(fd, &st) == 0 && st.st_size > 0 && st.st_size <= (4 * 1024 * 1024)) {
                    buf = (uint8_t *)malloc((size_t)st.st_size);
                    if (buf) {
                        ssize_t nr = read(fd, buf, (size_t)st.st_size);
                        if (nr > 0) blen = (int32_t)nr;
                    }
                }
                close(fd);
            }
            if (!buf) {
                hidl_parcel_init(&req); hidl_parcel_init(&rep);
                hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
                hidl_parcel_write_string(&req, p.buf);
                hidl_parcel_write_string(&req, f.buf);
                if (hidl_transact(&g_m2, 3, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                    size_t ph = 0, ch = 0; const void *rp = NULL, *dp = NULL;
                    if (hidl_parcel_read_buffer(&rep, 24, &ph, &rp) == 0 && rp) {
                        /* IBufferReadResult { IResultValue value (@0); vec<uint8_t> data (@8); } */
                        hidl_vec_hdr_t vh; memcpy(&vh, (const uint8_t *)rp + 8, sizeof(vh));
                        if (vh.size > 0 && vh.size <= (4 * 1024 * 1024) && hidl_parcel_read_embedded(&rep, vh.size, &ch, ph, 8, &dp) == 0 && dp) {
                            buf = (uint8_t *)malloc(vh.size);
                            if (buf) { memcpy(buf, dp, vh.size); blen = (int32_t)vh.size; }
                        }
                    }
                }
                hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
            }
        }
        aidl_free_str(&p); aidl_free_str(&f);
        aidl_write_ok(out);
        binder_status_t r = aidl_write_bytes_nonnull(out, (const int8_t *)buf, blen);
        if (buf) free(buf);
        return r;
    }
    case 8: { /* MiSysWriteBuffer -> m2 #2 */
        aidl_str_t p, f; aidl_bytes_t buf; int64_t len = 0;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        aidl_read_bytes(in, &buf); AParcel_readInt64(in, &len);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_parcel_write_string(&req, p.buf ? p.buf : "");
        hidl_parcel_write_string(&req, f.buf ? f.buf : "");
        hidl_parcel_write_vec(&req, buf.data, (uint32_t)(buf.len > 0 ? buf.len : 0), 1);
        hidl_parcel_write_u64(&req, (uint64_t)len);
        hidl_transact(&g_m2, 2, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&p); aidl_free_str(&f); aidl_free_bytes(&buf);
        return aidl_write_ok(out);
    }
    case 9: { /* SetVirtualCameraConfig(w, h, fps) -> m2 #5 */
        int32_t w = 0, h = 0; double fps = 0.0; bool rv = false;
        AParcel_readInt32(in, &w); AParcel_readInt32(in, &h); AParcel_readDouble(in, &fps);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_parcel_write_i32(&req, w); hidl_parcel_write_i32(&req, h); hidl_parcel_write_f64(&req, fps);
        if (hidl_transact(&g_m2, 5, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeBool(out, rv);
    }
    case 10:   /* ConnectVirtualCamera -> m2 #6 */
    case 11: { /* DisconnectVirtualCamera -> m2 #7 */
        bool rv = false;
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        if (hidl_transact(&g_m2, code == 10 ? 6 : 7, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_write_ok(out);
        return AParcel_writeBool(out, rv);
    }
    case 12: { /* OnFrameData(byte[], int) -> m2 #8 */
        aidl_bytes_t d; int32_t sz = 0; bool rv = false;
        aidl_read_bytes(in, &d); AParcel_readInt32(in, &sz);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_parcel_write_vec(&req, d.data, (uint32_t)(d.len > 0 ? d.len : 0), 1);
        hidl_parcel_write_i32(&req, sz);
        if (hidl_transact(&g_m2, 8, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0)
            hidl_parcel_read_bool(&rep, &rv);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_bytes(&d);
        aidl_write_ok(out);
        return AParcel_writeBool(out, rv);
    }
    case 13: { /* RegisterVCameraCallback(cb) -> m2 #9 */
        AIBinder *cb = NULL; AParcel_readStrongBinder(in, &cb);
        pthread_mutex_lock(&g_vcam_lock);
        if (g_vcam_aidl_cb) AIBinder_decStrong(g_vcam_aidl_cb);
        g_vcam_aidl_cb = cb;
        if (!g_vcam_hidl_cb) g_vcam_hidl_cb = hidl_cb_create(H_VCAM_CB, on_hidl_vcam_cb, NULL);
        hidl_cb_t *hcb = g_vcam_hidl_cb;
        pthread_mutex_unlock(&g_vcam_lock);
        if (hcb) {
            hidl_parcel_init(&req); hidl_parcel_init(&rep);
            hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
            hidl_parcel_write_strong_binder(&req, hcb);
            hidl_transact(&g_m2, 9, &req, &rep, 0);
            hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        }
        return aidl_write_ok(out);
    }
    case 14: { /* UnregisterVCameraCallback -> m2 #10 */
        pthread_mutex_lock(&g_vcam_lock);
        if (g_vcam_aidl_cb) { AIBinder_decStrong(g_vcam_aidl_cb); g_vcam_aidl_cb = NULL; }
        pthread_mutex_unlock(&g_vcam_lock);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@2.0::IMiSys");
        hidl_transact(&g_m2, 10, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        return aidl_write_ok(out);
    }
    case 15: { /* GetFileSize(path, name) -> int64 */
        aidl_str_t p, f; int64_t sz = 0;
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        if (p.buf && f.buf) {
            char full[512]; struct stat st;
            snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
            if (stat(full, &st) == 0) sz = st.st_size;
            else {
                hidl_parcel_init(&req); hidl_parcel_init(&rep);
                hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@3.0::IMiSys");
                hidl_parcel_write_string(&req, p.buf);
                hidl_parcel_write_string(&req, f.buf);
                if (hidl_transact(&g_m3, 4, &req, &rep, 0) == 0 && hidl_parcel_read_status(&rep) == 0) {
                    const void *ptr = NULL; size_t h = 0;
                    if (hidl_parcel_read_buffer(&rep, 16, &h, &ptr) == 0 && ptr) sz = *(const int64_t *)ptr;
                }
                hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
            }
        }
        aidl_free_str(&p); aidl_free_str(&f);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, sz);
    }
    case 0x10: { /* MiSysSetProp(key, val) -> m3 #6 */
        aidl_str_t k, v;
        aidl_read_str(in, &k); aidl_read_str(in, &v);
        hidl_parcel_init(&req); hidl_parcel_init(&rep);
        hidl_parcel_write_token(&req, "vendor.xiaomi.hardware.misys@3.0::IMiSys");
        hidl_parcel_write_string(&req, k.buf ? k.buf : "");
        hidl_parcel_write_string(&req, v.buf ? v.buf : "");
        hidl_transact(&g_m3, 6, &req, &rep, 0);
        hidl_parcel_destroy(&req); hidl_parcel_destroy(&rep);
        aidl_free_str(&k); aidl_free_str(&v);
        return aidl_write_ok(out);
    }
    case 0x11: { /* ReadFromFile(Ashmem, path, file) */
        int afd = -1; int64_t asz = 0; aidl_str_t p, f;
        bool ok = read_ashmem_parcelable(in, &afd, &asz);
        aidl_read_str(in, &p); aidl_read_str(in, &f);
        if (ok && afd >= 0 && asz > 0 && asz <= (64LL * 1024 * 1024) && p.buf && f.buf) {
            void *map = mmap(NULL, (size_t)asz, PROT_READ | PROT_WRITE, MAP_SHARED, afd, 0);
            if (map != MAP_FAILED) {
                char full[512]; snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
                int fd = open(full, O_RDONLY | O_CLOEXEC);
                if (fd >= 0) {
                    (void)read(fd, map, (size_t)asz);
                    close(fd);
                }
                munmap(map, (size_t)asz);
            }
        }
        if (afd >= 0) close(afd);
        aidl_free_str(&p); aidl_free_str(&f);
        return aidl_write_ok(out);
    }
    case 0x12: { /* WriteToFile(Ashmem, path, file, file_size) */
        int afd = -1; int64_t asz = 0, fsz = 0; aidl_str_t p, f;
        bool ok = read_ashmem_parcelable(in, &afd, &asz);
        aidl_read_str(in, &p); aidl_read_str(in, &f); AParcel_readInt64(in, &fsz);
        int64_t cap = (asz > fsz) ? asz : fsz;
        if (ok && afd >= 0 && fsz > 0 && cap > 0 && cap <= (64LL * 1024 * 1024) && p.buf && f.buf) {
            size_t msz = (size_t)cap;
            void *map = mmap(NULL, msz, PROT_READ, MAP_SHARED, afd, 0);
            if (map != MAP_FAILED) {
                char full[512]; snprintf(full, sizeof(full), "%s/%s", p.buf, f.buf);
                int fd = open(full, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
                if (fd >= 0) {
                    (void)write(fd, map, (size_t)fsz);
                    close(fd);
                }
                munmap(map, msz);
            }
        }
        if (afd >= 0) close(afd);
        aidl_free_str(&p); aidl_free_str(&f);
        return aidl_write_ok(out);
    }
    case 0x13: { /* GetPartitionSize */
        aidl_str_t p, n;
        aidl_read_str(in, &p); aidl_read_str(in, &n);
        int64_t sz = hidl_get_partition_size(p.buf, n.buf);
        aidl_free_str(&p); aidl_free_str(&n);
        aidl_write_ok(out);
        return AParcel_writeInt64(out, sz);
    }
    case 0x14: { /* MiSysCreateFolderMode(path, name, mode) */
        aidl_str_t p, n; int32_t mode = 0755;
        aidl_read_str(in, &p); aidl_read_str(in, &n); AParcel_readInt32(in, &mode);
        if (p.buf && n.buf) {
            char full[512]; snprintf(full, sizeof(full), "%s/%s", p.buf, n.buf);
            mkdir(full, (mode_t)mode);
            chmod(full, (mode_t)mode);
        }
        aidl_free_str(&p); aidl_free_str(&n);
        return aidl_write_ok(out);
    }
    case 0x15: { /* CopyFile(src, dst) */
        aidl_str_t s, d;
        aidl_read_str(in, &s); aidl_read_str(in, &d);
        if (s.buf && d.buf) {
            int rfd = open(s.buf, O_RDONLY | O_CLOEXEC);
            if (rfd >= 0) {
                int wfd = open(d.buf, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
                if (wfd >= 0) {
                    uint8_t tmp[8192]; ssize_t n;
                    while ((n = read(rfd, tmp, sizeof(tmp))) > 0) (void)write(wfd, tmp, (size_t)n);
                    close(wfd);
                }
                close(rfd);
            }
        }
        aidl_free_str(&s); aidl_free_str(&d);
        return aidl_write_ok(out);
    }
    default:
        return aidl_write_ex(out, EX_UNSUPPORTED_OPERATION);
    }
}

int main(void) {
    hidl_init();
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    AIBinder_Class *c_core = AIBinder_Class_define(IFACE_CORE, bridge_default_create, bridge_default_destroy, core_on_transact);
    AIBinder *b_core = AIBinder_new(c_core, NULL);
    AIBinder_markVintfStability(b_core);
    binder_status_t s1 = AServiceManager_addService(b_core, IFACE_CORE "/default");

    AIBinder_Class *c_impl = AIBinder_Class_define(IFACE_IMPL, bridge_default_create, bridge_default_destroy, impl_on_transact);
    AIBinder *b_impl = AIBinder_new(c_impl, NULL);
    AIBinder_markVintfStability(b_impl);
    binder_status_t s2 = AServiceManager_addService(b_impl, IFACE_IMPL "/default");

    ALOGI(TAG, "Registered FULL misys core=%d impl=%d", s1, s2);
    ABinderProcess_joinThreadPool();
    return 0;
}

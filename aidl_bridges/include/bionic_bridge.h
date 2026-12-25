#ifndef BIONIC_BRIDGE_H
#define BIONIC_BRIDGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>

typedef int64_t ssize_t;
typedef int64_t off_t;
typedef uint32_t mode_t;
typedef int32_t pid_t;
typedef uint32_t uid_t;
typedef uint32_t gid_t;
typedef int64_t time_t;
typedef int64_t suseconds_t;

struct timespec {
    time_t tv_sec;
    long tv_nsec;
};

/* Bionic AArch64 pthread_mutex_t is 40 bytes (10 x int32_t) */
typedef struct {
    int32_t __private[10];
} pthread_mutex_t;
#define PTHREAD_MUTEX_INITIALIZER {{0}}

typedef long pthread_t;

/* Bionic errno */
extern int *__errno(void);
#define errno (*__errno())

#define EPERM   1
#define ENOENT  2
#define EINTR   4
#define EIO     5
#define EAGAIN  11
#define ENOMEM  12
#define EACCES  13
#define EBUSY   16
#define EEXIST  17
#define ENODEV  19
#define EINVAL  22
#define ENOSYS  38
#define ETIMEDOUT 110

#define O_RDONLY    00000000
#define O_WRONLY    00000001
#define O_RDWR      00000002
#define O_CREAT     00000100
#define O_TRUNC     00001000
#define O_APPEND    00002000
#define O_NONBLOCK  00004000
#define O_CLOEXEC   02000000

#define F_OK 0
#define R_OK 4
#define W_OK 2
#define X_OK 1

#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
#define CLOCK_BOOTTIME  7

/* Standard Bionic libc functions */
extern void *malloc(size_t size);
extern void *calloc(size_t nmemb, size_t size);
extern void *realloc(void *ptr, size_t size);
extern void free(void *ptr);
extern void *memcpy(void *dst, const void *src, size_t n);
extern void *memmove(void *dst, const void *src, size_t n);
extern void *memset(void *s, int c, size_t n);
extern int memcmp(const void *s1, const void *s2, size_t n);
extern size_t strlen(const char *s);
extern size_t strnlen(const char *s, size_t maxlen);
extern int strcmp(const char *s1, const char *s2);
extern int strncmp(const char *s1, const char *s2, size_t n);
extern char *strcpy(char *dst, const char *src);
extern char *strncpy(char *dst, const char *src, size_t n);
extern char *strchr(const char *s, int c);
extern char *strrchr(const char *s, int c);
extern char *strstr(const char *haystack, const char *needle);
extern char *strdup(const char *s);
extern long strtol(const char *nptr, char **endptr, int base);
extern long long strtoll(const char *nptr, char **endptr, int base);
extern unsigned long strtoul(const char *nptr, char **endptr, int base);
extern double strtod(const char *nptr, char **endptr);
extern int atoi(const char *nptr);
extern int snprintf(char *str, size_t size, const char *format, ...);
extern int vsnprintf(char *str, size_t size, const char *format, va_list ap);
extern int sscanf(const char *str, const char *format, ...);

extern int open(const char *pathname, int flags, ...);
extern ssize_t read(int fd, void *buf, size_t count);
extern ssize_t write(int fd, const void *buf, size_t count);
extern int close(int fd);
extern int ioctl(int fd, unsigned long request, ...);
extern int access(const char *pathname, int mode);
extern int unlink(const char *pathname);
extern int mkdir(const char *pathname, mode_t mode);
extern int chmod(const char *pathname, mode_t mode);
extern int rename(const char *oldpath, const char *newpath);
extern int dup(int oldfd);
extern int usleep(uint32_t usec);
extern unsigned int sleep(unsigned int seconds);
extern int nanosleep(const struct timespec *req, struct timespec *rem);
extern int clock_gettime(int clk_id, struct timespec *tp);
extern pid_t getpid(void);
extern void _exit(int status) __attribute__((noreturn));
extern void exit(int status) __attribute__((noreturn));

extern int pthread_mutex_lock(pthread_mutex_t *mutex);
extern int pthread_mutex_unlock(pthread_mutex_t *mutex);
extern int pthread_create(pthread_t *thread, const void *attr, void *(*start_routine)(void *), void *arg);
extern int pthread_detach(pthread_t thread);

/* Bionic system properties */
extern int __system_property_get(const char *name, char *value);
extern int __system_property_set(const char *key, const char *value);

/* Android liblog */
enum {
    ANDROID_LOG_VERBOSE = 2,
    ANDROID_LOG_DEBUG   = 3,
    ANDROID_LOG_INFO    = 4,
    ANDROID_LOG_WARN    = 5,
    ANDROID_LOG_ERROR   = 6,
};
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);

#define ALOGD(tag, fmt, ...) __android_log_print(ANDROID_LOG_DEBUG, tag, fmt, ##__VA_ARGS__)
#define ALOGI(tag, fmt, ...) __android_log_print(ANDROID_LOG_INFO,  tag, fmt, ##__VA_ARGS__)
#define ALOGW(tag, fmt, ...) __android_log_print(ANDROID_LOG_WARN,  tag, fmt, ##__VA_ARGS__)
#define ALOGE(tag, fmt, ...) __android_log_print(ANDROID_LOG_ERROR, tag, fmt, ##__VA_ARGS__)

/* =========================================================================
 * Android libbinder_ndk.so C API (API 29/30 LLNDK)
 * ========================================================================= */
typedef struct AIBinder AIBinder;
typedef struct AIBinder_Class AIBinder_Class;
typedef struct AParcel AParcel;
typedef struct AStatus AStatus;
typedef int32_t binder_status_t;
typedef int32_t binder_exception_t;
typedef uint32_t transaction_code_t;
typedef uint32_t binder_flags_t;

enum {
    STATUS_OK                 = 0,
    STATUS_UNKNOWN_ERROR      = (-2147483647 - 1),
    STATUS_NO_MEMORY          = -12,
    STATUS_INVALID_OPERATION  = -38,
    STATUS_BAD_VALUE          = -22,
    STATUS_BAD_TYPE           = (-2147483647 - 1) + 1,
    STATUS_NAME_NOT_FOUND     = -2,
    STATUS_PERMISSION_DENIED  = -1,
    STATUS_UNKNOWN_TRANSACTION= -74,
    STATUS_DEAD_OBJECT        = -32,
};

enum {
    EX_NONE                  = 0,
    EX_SECURITY              = -1,
    EX_BAD_PARCELABLE        = -2,
    EX_ILLEGAL_ARGUMENT      = -3,
    EX_NULL_POINTER          = -4,
    EX_ILLEGAL_STATE         = -5,
    EX_UNSUPPORTED_OPERATION = -7,
    EX_SERVICE_SPECIFIC      = -8,
    EX_PARCELABLE            = -9,
    EX_TRANSACTION_FAILED    = -129,
};

#define FIRST_CALL_TRANSACTION  0x00000001u
#define TX_GET_INTERFACE_VERSION 0x00ffffffu
#define TX_GET_INTERFACE_HASH    0x00fffffeu
#define FLAG_ONEWAY             0x00000001u

typedef void *(*AIBinder_Class_onCreate)(void *args);
typedef void (*AIBinder_Class_onDestroy)(void *userData);
typedef binder_status_t (*AIBinder_Class_onTransact)(AIBinder *binder, transaction_code_t code,
                                                     const AParcel *in, AParcel *out);
typedef bool (*AParcel_stringAllocator)(void *stringData, int32_t length, char **buffer);
typedef bool (*AParcel_byteArrayAllocator)(void *arrayData, int32_t length, int8_t **outBuffer);
typedef bool (*AParcel_int32ArrayAllocator)(void *arrayData, int32_t length, int32_t **outBuffer);
typedef bool (*AParcel_int64ArrayAllocator)(void *arrayData, int32_t length, int64_t **outBuffer);
typedef bool (*AParcel_floatArrayAllocator)(void *arrayData, int32_t length, float **outBuffer);
typedef bool (*AParcel_charArrayAllocator)(void *arrayData, int32_t length, uint16_t **outBuffer);
typedef bool (*AParcel_stringArrayAllocator)(void *arrayData, int32_t length);
typedef bool (*AParcel_stringArrayElementAllocator)(void *arrayData, size_t index, int32_t length, char **buffer);
typedef const char *(*AParcel_stringArrayElementGetter)(const void *arrayData, size_t index, int32_t *outLength);

extern AIBinder_Class *AIBinder_Class_define(const char *interfaceDescriptor,
    AIBinder_Class_onCreate onCreate, AIBinder_Class_onDestroy onDestroy,
    AIBinder_Class_onTransact onTransact);
extern AIBinder *AIBinder_new(const AIBinder_Class *clazz, void *args);
extern void AIBinder_markVintfStability(AIBinder *binder);
extern void AIBinder_incStrong(AIBinder *binder);
extern void AIBinder_decStrong(AIBinder *binder);
extern void *AIBinder_getUserData(AIBinder *binder);
extern bool AIBinder_associateClass(AIBinder *binder, const AIBinder_Class *clazz);
extern binder_status_t AIBinder_prepareTransaction(AIBinder *binder, AParcel **in);
extern binder_status_t AIBinder_transact(AIBinder *binder, transaction_code_t code,
    AParcel **in, AParcel **out, binder_flags_t flags);

extern binder_status_t AServiceManager_addService(AIBinder *binder, const char *instance);
extern AIBinder *AServiceManager_checkService(const char *instance);
extern AIBinder *AServiceManager_getService(const char *instance);
extern bool ABinderProcess_setThreadPoolMaxThreadCount(uint32_t numThreads);
extern void ABinderProcess_startThreadPool(void);
extern void ABinderProcess_joinThreadPool(void);

extern AStatus *AStatus_newOk(void);
extern AStatus *AStatus_fromExceptionCode(binder_exception_t exception);
extern AStatus *AStatus_fromExceptionCodeWithMessage(binder_exception_t exception, const char *message);
extern AStatus *AStatus_fromServiceSpecificError(int32_t serviceSpecific);
extern void AStatus_delete(AStatus *status);
extern bool AStatus_isOk(const AStatus *status);

extern void AParcel_delete(AParcel *parcel);
extern int32_t AParcel_getDataPosition(const AParcel *parcel);
extern binder_status_t AParcel_setDataPosition(const AParcel *parcel, int32_t position);
extern binder_status_t AParcel_writeStatusHeader(AParcel *parcel, const AStatus *status);
extern binder_status_t AParcel_readStatusHeader(const AParcel *parcel, AStatus **status);

extern binder_status_t AParcel_writeInt32(AParcel *parcel, int32_t value);
extern binder_status_t AParcel_writeUint32(AParcel *parcel, uint32_t value);
extern binder_status_t AParcel_writeInt64(AParcel *parcel, int64_t value);
extern binder_status_t AParcel_writeUint64(AParcel *parcel, uint64_t value);
extern binder_status_t AParcel_writeFloat(AParcel *parcel, float value);
extern binder_status_t AParcel_writeDouble(AParcel *parcel, double value);
extern binder_status_t AParcel_writeBool(AParcel *parcel, bool value);
extern binder_status_t AParcel_writeByte(AParcel *parcel, int8_t value);
extern binder_status_t AParcel_writeString(AParcel *parcel, const char *string, int32_t length);
extern binder_status_t AParcel_writeStrongBinder(AParcel *parcel, AIBinder *binder);
extern binder_status_t AParcel_writeParcelFileDescriptor(AParcel *parcel, int fd);
extern binder_status_t AParcel_writeByteArray(AParcel *parcel, const int8_t *arrayData, int32_t length);
extern binder_status_t AParcel_writeInt32Array(AParcel *parcel, const int32_t *arrayData, int32_t length);
extern binder_status_t AParcel_writeInt64Array(AParcel *parcel, const int64_t *arrayData, int32_t length);
extern binder_status_t AParcel_writeFloatArray(AParcel *parcel, const float *arrayData, int32_t length);
extern binder_status_t AParcel_writeCharArray(AParcel *parcel, const uint16_t *arrayData, int32_t length);
extern binder_status_t AParcel_writeStringArray(AParcel *parcel, const void *arrayData, int32_t length,
    AParcel_stringArrayElementGetter getter);

extern binder_status_t AParcel_readInt32(const AParcel *parcel, int32_t *value);
extern binder_status_t AParcel_readUint32(const AParcel *parcel, uint32_t *value);
extern binder_status_t AParcel_readInt64(const AParcel *parcel, int64_t *value);
extern binder_status_t AParcel_readUint64(const AParcel *parcel, uint64_t *value);
extern binder_status_t AParcel_readFloat(const AParcel *parcel, float *value);
extern binder_status_t AParcel_readDouble(const AParcel *parcel, double *value);
extern binder_status_t AParcel_readBool(const AParcel *parcel, bool *value);
extern binder_status_t AParcel_readByte(const AParcel *parcel, int8_t *value);
extern binder_status_t AParcel_readString(const AParcel *parcel, void *stringData, AParcel_stringAllocator allocator);
extern binder_status_t AParcel_readStrongBinder(const AParcel *parcel, AIBinder **binder);
extern binder_status_t AParcel_readParcelFileDescriptor(const AParcel *parcel, int *fd);
extern binder_status_t AParcel_readByteArray(const AParcel *parcel, void *arrayData, AParcel_byteArrayAllocator allocator);
extern binder_status_t AParcel_readInt32Array(const AParcel *parcel, void *arrayData, AParcel_int32ArrayAllocator allocator);
extern binder_status_t AParcel_readInt64Array(const AParcel *parcel, void *arrayData, AParcel_int64ArrayAllocator allocator);
extern binder_status_t AParcel_readFloatArray(const AParcel *parcel, void *arrayData, AParcel_floatArrayAllocator allocator);
extern binder_status_t AParcel_readCharArray(const AParcel *parcel, void *arrayData, AParcel_charArrayAllocator allocator);
extern binder_status_t AParcel_readStringArray(const AParcel *parcel, void *arrayData,
    AParcel_stringArrayAllocator allocator, AParcel_stringArrayElementAllocator elementAllocator);

/* =========================================================================
 * Inline AIDL Serialization Helpers
 * ========================================================================= */
static inline binder_status_t aidl_write_ok(AParcel *out) {
    return AParcel_writeInt32(out, 0); /* EX_NONE = 0 */
}

static inline binder_status_t aidl_write_ex(AParcel *out, binder_exception_t ex) {
    AStatus *st = AStatus_fromExceptionCode(ex);
    binder_status_t r = AParcel_writeStatusHeader(out, st);
    AStatus_delete(st);
    return r;
}

static inline binder_status_t aidl_write_str(AParcel *out, const char *s) {
    if (!s) return AParcel_writeString(out, NULL, -1);
    return AParcel_writeString(out, s, (int32_t)strlen(s));
}

static inline bool aidl_handle_meta(uint32_t code, AParcel *out, int32_t version, const char *hash, binder_status_t *ret) {
    if (code == TX_GET_INTERFACE_VERSION) {
        aidl_write_ok(out);
        *ret = AParcel_writeInt32(out, version);
        return true;
    }
    if (code == TX_GET_INTERFACE_HASH) {
        aidl_write_ok(out);
        *ret = aidl_write_str(out, hash ? hash : "notfrozen");
        return true;
    }
    return false;
}

/* Parcelable size-prefix helpers (for non-null parcelable body) */
static inline int32_t aidl_parcel_begin(AParcel *out) {
    int32_t pos = AParcel_getDataPosition(out);
    AParcel_writeInt32(out, 0); /* placeholder for size */
    return pos;
}

static inline void aidl_parcel_end(AParcel *out, int32_t start_pos) {
    int32_t end_pos = AParcel_getDataPosition(out);
    AParcel_setDataPosition(out, start_pos);
    AParcel_writeInt32(out, end_pos - start_pos);
    AParcel_setDataPosition(out, end_pos);
}

/* Nullable parcelable helper: writes non-null marker 1 + begins parcelable */
static inline int32_t aidl_nullable_parcel_begin(AParcel *out) {
    AParcel_writeInt32(out, 1);
    return aidl_parcel_begin(out);
}

/* Skip an incoming parcelable (reads non-null int32 + size and seeks past) */
static inline binder_status_t aidl_skip_parcelable(const AParcel *in) {
    int32_t nonnull = 0;
    binder_status_t r = AParcel_readInt32(in, &nonnull);
    if (r != STATUS_OK || nonnull == 0) return r;
    int32_t pos = AParcel_getDataPosition(in);
    int32_t sz = 0;
    r = AParcel_readInt32(in, &sz);
    if (r != STATUS_OK) return r;
    if (sz >= 4) AParcel_setDataPosition(in, pos + sz);
    return STATUS_OK;
}

/* String reader */
typedef struct {
    char *buf;
    int32_t len;
} aidl_str_t;

static inline bool _aidl_str_alloc(void *data, int32_t len, char **out_buf) {
    aidl_str_t *s = (aidl_str_t *)data;
    if (len < 0) {
        s->buf = NULL;
        s->len = -1;
        *out_buf = NULL;
        return true;
    }
    char *p = (char *)malloc((size_t)len + 1);
    if (!p) return false;
    p[len] = '\0';
    s->buf = p;
    s->len = len;
    *out_buf = p;
    return true;
}

static inline binder_status_t aidl_read_str(const AParcel *in, aidl_str_t *out) {
    out->buf = NULL;
    out->len = -1;
    return AParcel_readString(in, out, _aidl_str_alloc);
}

static inline void aidl_free_str(aidl_str_t *s) {
    if (s->buf) { free(s->buf); s->buf = NULL; }
    s->len = -1;
}

/* Byte array reader */
typedef struct {
    uint8_t *data;
    int32_t len;
} aidl_bytes_t;

static inline bool _aidl_bytes_alloc(void *arg, int32_t len, int8_t **out) {
    aidl_bytes_t *b = (aidl_bytes_t *)arg;
    if (len < 0) { b->data = NULL; b->len = -1; *out = NULL; return true; }
    uint8_t *p = (uint8_t *)malloc((size_t)len + 1);
    if (!p) return false;
    b->data = p; b->len = len; *out = (int8_t *)p;
    return true;
}

static inline binder_status_t aidl_read_bytes(const AParcel *in, aidl_bytes_t *out) {
    out->data = NULL; out->len = -1;
    return AParcel_readByteArray(in, out, _aidl_bytes_alloc);
}

static inline void aidl_free_bytes(aidl_bytes_t *b) {
    if (b->data) { free(b->data); b->data = NULL; }
    b->len = -1;
}

/* Int32 array reader */
typedef struct {
    int32_t *data;
    int32_t len;
} aidl_i32arr_t;

static inline bool _aidl_i32arr_alloc(void *arg, int32_t len, int32_t **out) {
    aidl_i32arr_t *a = (aidl_i32arr_t *)arg;
    if (len < 0) { a->data = NULL; a->len = -1; *out = NULL; return true; }
    int32_t *p = (int32_t *)malloc((size_t)(len > 0 ? len : 1) * sizeof(int32_t));
    if (!p) return false;
    a->data = p; a->len = len; *out = p;
    return true;
}

static inline binder_status_t aidl_read_i32arr(const AParcel *in, aidl_i32arr_t *out) {
    out->data = NULL; out->len = -1;
    return AParcel_readInt32Array(in, out, _aidl_i32arr_alloc);
}

static inline void aidl_free_i32arr(aidl_i32arr_t *a) {
    if (a->data) { free(a->data); a->data = NULL; }
    a->len = -1;
}

/* Simple sysfs read/write helpers */
static inline int sysfs_read_str(const char *path, char *buf, size_t cap) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    ssize_t n = read(fd, buf, cap - 1);
    close(fd);
    if (n < 0) return -1;
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) n--;
    buf[n] = '\0';
    return (int)n;
}

static inline int sysfs_read_int(const char *path, int32_t *val) {
    char buf[64];
    if (sysfs_read_str(path, buf, sizeof(buf)) <= 0) return -1;
    *val = (int32_t)strtol(buf, NULL, 10);
    return 0;
}

static inline int sysfs_read_i64(const char *path, int64_t *val) {
    char buf[64];
    if (sysfs_read_str(path, buf, sizeof(buf)) <= 0) return -1;
    *val = (int64_t)strtoll(buf, NULL, 10);
    return 0;
}

static inline int sysfs_write_str(const char *path, const char *val) {
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    size_t len = strlen(val);
    ssize_t n = write(fd, val, len);
    close(fd);
    return (n == (ssize_t)len) ? 0 : -1;
}

/* Default onCreate / onDestroy for stateless singletons */
static inline void *bridge_default_create(void *args) { return args; }
static inline void bridge_default_destroy(void *ud) { (void)ud; }


/* === Extended AArch64 Linux/Bionic POSIX ABI (stat, dirent, mmap, lseek) === */
#define BRIDGE_POSIX_EXT_H

#define PROT_READ   0x1
#define PROT_WRITE  0x2
#define MAP_SHARED  0x01
#define MAP_FAILED  ((void *)-1)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* AArch64 Linux/Bionic struct stat (128 bytes) */
struct stat {
    uint64_t st_dev;
    uint64_t st_ino;
    uint32_t st_mode;
    uint32_t st_nlink;
    uint32_t st_uid;
    uint32_t st_gid;
    uint64_t st_rdev;
    uint64_t __pad1;
    int64_t  st_size;
    int32_t  st_blksize;
    int32_t  __pad2;
    int64_t  st_blocks;
    struct timespec st_atim;
    struct timespec st_mtim;
    struct timespec st_ctim;
    uint32_t __unused4;
    uint32_t __unused5;
};

/* AArch64 Bionic struct dirent */
struct dirent {
    uint64_t d_ino;
    int64_t  d_off;
    uint16_t d_reclen;
    uint8_t  d_type;
    char     d_name[256];
};
typedef struct DIR DIR;

extern int stat(const char *path, struct stat *buf);
extern int fstat(int fd, struct stat *buf);
extern DIR *opendir(const char *name);
extern struct dirent *readdir(DIR *dirp);
extern int closedir(DIR *dirp);
extern off_t lseek(int fd, off_t offset, int whence);
extern void *mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset);
extern int munmap(void *addr, size_t length);


/* Dummy transact + helper to associate remote callback AIBinder with its class */
static binder_status_t bridge_cb_dummy_transact(AIBinder *b, transaction_code_t c,
                                                const AParcel *in, AParcel *out) {
    (void)b; (void)c; (void)in; (void)out;
    return STATUS_UNKNOWN_TRANSACTION;
}

static pthread_mutex_t _bridge_cb_cls_lock = PTHREAD_MUTEX_INITIALIZER;

static inline void bridge_cb_associate(AIBinder *cb, AIBinder_Class **cls_slot, const char *iface) {
    if (!cb || !cls_slot || !iface) return;
    AIBinder_Class *cls = __atomic_load_n(cls_slot, __ATOMIC_ACQUIRE);
    if (!cls) {
        pthread_mutex_lock(&_bridge_cb_cls_lock);
        cls = *cls_slot;
        if (!cls) {
            cls = AIBinder_Class_define(iface, bridge_default_create,
                                        bridge_default_destroy, bridge_cb_dummy_transact);
            __atomic_store_n(cls_slot, cls, __ATOMIC_RELEASE);
        }
        pthread_mutex_unlock(&_bridge_cb_cls_lock);
    }
    if (cls) AIBinder_associateClass(cb, cls);
}


/* Linux AArch64 Netlink UEvent + poll declarations for health_aidl_service */
#ifndef AF_NETLINK
#define AF_NETLINK 16
#define SOCK_DGRAM 2
#define SOCK_NONBLOCK 00004000
#define SOCK_CLOEXEC  02000000
#define NETLINK_KOBJECT_UEVENT 15
#define SOL_SOCKET 1
#define SO_RCVBUF 8
#define SO_RCVBUFFORCE 33
#define POLLIN 0x0001
typedef uint32_t socklen_t;
typedef uint16_t sa_family_t;
struct sockaddr {
    sa_family_t sa_family;
    char sa_data[14];
};
struct sockaddr_nl {
    sa_family_t nl_family;
    uint16_t nl_pad;
    uint32_t nl_pid;
    uint32_t nl_groups;
};
struct pollfd {
    int fd;
    short events;
    short revents;
};
extern int socket(int domain, int type, int protocol);
extern int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
extern int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen);
extern ssize_t recv(int sockfd, void *buf, size_t len, int flags);
extern int poll(struct pollfd *fds, unsigned long nfds, int timeout);
extern pid_t getpid(void);
extern int usleep(uint32_t usec);
#endif


/* Safe non-null array writers: NDK AParcel_write*Array(out, NULL, 0) serializes -1 (Java null)! */
static inline binder_status_t aidl_write_bytes_nonnull(AParcel *out, const void *data, int32_t len) {
    static const int8_t empty = 0;
    if (!data || len <= 0) return AParcel_writeByteArray(out, &empty, 0);
    return AParcel_writeByteArray(out, (const int8_t *)data, len);
}
static inline binder_status_t aidl_write_i32s_nonnull(AParcel *out, const int32_t *data, int32_t len) {
    static const int32_t empty = 0;
    if (!data || len <= 0) return AParcel_writeInt32Array(out, &empty, 0);
    return AParcel_writeInt32Array(out, data, len);
}
static inline binder_status_t aidl_write_i64s_nonnull(AParcel *out, const int64_t *data, int32_t len) {
    static const int64_t empty = 0;
    if (!data || len <= 0) return AParcel_writeInt64Array(out, &empty, 0);
    return AParcel_writeInt64Array(out, data, len);
}
static inline binder_status_t aidl_write_floats_nonnull(AParcel *out, const float *data, int32_t len) {
    static const float empty = 0.0f;
    if (!data || len <= 0) return AParcel_writeFloatArray(out, &empty, 0);
    return AParcel_writeFloatArray(out, data, len);
}
static inline binder_status_t aidl_write_chars_nonnull(AParcel *out, const uint16_t *data, int32_t len) {
    static const uint16_t empty = 0;
    if (!data || len <= 0) return AParcel_writeCharArray(out, &empty, 0);
    return AParcel_writeCharArray(out, data, len);
}

#endif /* BIONIC_BRIDGE_H */


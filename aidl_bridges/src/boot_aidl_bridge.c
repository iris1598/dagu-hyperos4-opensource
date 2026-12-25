/*
 * android.hardware.boot.IBootControl/default (AIDL V1) bridge for Xiaomi dagu
 * Delegates directly to Qualcomm /vendor/lib64/libboot_control_qti.so
 */
#include "bionic_bridge.h"

extern void *dlopen(const char *filename, int flags);
extern void *dlsym(void *handle, const char *symbol);
#define RTLD_LAZY 0x00001

#define TAG "BootControlAidlBridge"
#define IFACE_DESC "android.hardware.boot.IBootControl"
#define IFACE_INST "android.hardware.boot.IBootControl/default"
#define IFACE_VER  1
#define IFACE_HASH "2400346954240a5de495a1debc81429dd012d7b7"

/* AIDL V1 transaction codes verified from android.hardware.boot-V1-ndk.so */
enum {
    TX_GET_ACTIVE_BOOT_SLOT        = FIRST_CALL_TRANSACTION + 0,  /* 1 */
    TX_GET_CURRENT_SLOT            = FIRST_CALL_TRANSACTION + 1,  /* 2 */
    TX_GET_NUMBER_SLOTS            = FIRST_CALL_TRANSACTION + 2,  /* 3 */
    TX_GET_SNAPSHOT_MERGE_STATUS   = FIRST_CALL_TRANSACTION + 3,  /* 4 */
    TX_GET_SUFFIX                  = FIRST_CALL_TRANSACTION + 4,  /* 5 */
    TX_IS_SLOT_BOOTABLE            = FIRST_CALL_TRANSACTION + 5,  /* 6 */
    TX_IS_SLOT_MARKED_SUCCESSFUL   = FIRST_CALL_TRANSACTION + 6,  /* 7 */
    TX_MARK_BOOT_SUCCESSFUL        = FIRST_CALL_TRANSACTION + 7,  /* 8 */
    TX_SET_ACTIVE_BOOT_SLOT        = FIRST_CALL_TRANSACTION + 8,  /* 9 */
    TX_SET_SLOT_AS_UNBOOTABLE      = FIRST_CALL_TRANSACTION + 9,  /* 10 */
    TX_SET_SNAPSHOT_MERGE_STATUS   = FIRST_CALL_TRANSACTION + 10, /* 11 */
};

typedef void (*fn_init_t)(void);
typedef uint32_t (*fn_u32_v_t)(void);
typedef int32_t (*fn_i32_v_t)(void);
typedef int32_t (*fn_i32_u32_t)(uint32_t);
typedef const char *(*fn_cstr_u32_t)(uint32_t);
typedef bool (*fn_set_merge_t)(int32_t);
typedef int32_t (*fn_get_merge_t)(void);

static fn_init_t      p_init = NULL;
static fn_u32_v_t     p_get_current_slot = NULL;
static fn_u32_v_t     p_get_number_slots = NULL;
static fn_i32_u32_t   p_is_slot_bootable = NULL;
static fn_i32_u32_t   p_is_slot_marked_successful = NULL;
static fn_i32_v_t     p_mark_boot_successful = NULL;
static fn_i32_u32_t   p_set_active_boot_slot = NULL;
static fn_i32_u32_t   p_set_slot_as_unbootable = NULL;
static fn_cstr_u32_t  p_get_suffix = NULL;
static fn_get_merge_t p_get_merge_status = NULL;
static fn_set_merge_t p_set_merge_status = NULL;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int32_t g_active_slot = -1;
static int32_t g_merge_status_cache = 0;

static int32_t fallback_current_slot(void) {
    char suffix[64] = {0};
    if (__system_property_get("ro.boot.slot_suffix", suffix) > 0) {
        if (strcmp(suffix, "_b") == 0) return 1;
    }
    return 0;
}

static void init_qti_bootctrl(void) {
    void *h = dlopen("/vendor/lib64/libboot_control_qti.so", RTLD_LAZY);
    if (!h) {
        ALOGW(TAG, "dlopen libboot_control_qti.so failed; using sysprop fallback");
        g_active_slot = fallback_current_slot();
        return;
    }
    p_init                      = (fn_init_t)dlsym(h, "_Z16bootcontrol_initv");
    p_get_current_slot          = (fn_u32_v_t)dlsym(h, "_Z16get_current_slotv");
    p_get_number_slots          = (fn_u32_v_t)dlsym(h, "_Z16get_number_slotsv");
    p_is_slot_bootable          = (fn_i32_u32_t)dlsym(h, "_Z16is_slot_bootablej");
    p_is_slot_marked_successful = (fn_i32_u32_t)dlsym(h, "_Z25is_slot_marked_successfulj");
    p_mark_boot_successful      = (fn_i32_v_t)dlsym(h, "_Z20mark_boot_successfulv");
    p_set_active_boot_slot      = (fn_i32_u32_t)dlsym(h, "_Z20set_active_boot_slotj");
    p_set_slot_as_unbootable    = (fn_i32_u32_t)dlsym(h, "_Z22set_slot_as_unbootablej");
    p_get_suffix                = (fn_cstr_u32_t)dlsym(h, "_Z10get_suffixj");
    p_get_merge_status          = (fn_get_merge_t)dlsym(h, "_Z25get_snapshot_merge_statusv");
    p_set_merge_status          = (fn_set_merge_t)dlsym(h, "_Z25set_snapshot_merge_statusN7android8hardware4boot4V1_111MergeStatusE");

    if (p_init) p_init();
    g_active_slot = p_get_current_slot ? (int32_t)p_get_current_slot() : fallback_current_slot();
    ALOGI(TAG, "libboot_control_qti loaded: current_slot=%d num_slots=%u",
          g_active_slot, p_get_number_slots ? p_get_number_slots() : 2u);
}

static binder_status_t aidl_write_service_err(AParcel *out, int32_t code, const char *msg) {
    AStatus *st = AStatus_fromServiceSpecificError(code);
    (void)msg;
    binder_status_t r = AParcel_writeStatusHeader(out, st);
    AStatus_delete(st);
    return r;
}

static void *on_create(void *args) { return args; }
static void on_destroy(void *userData) { (void)userData; }

static binder_status_t on_transact(AIBinder *binder, transaction_code_t code,
                                   const AParcel *in, AParcel *out) {
    (void)binder;
    binder_status_t mret = STATUS_OK;
    if (aidl_handle_meta(code, out, IFACE_VER, IFACE_HASH, &mret)) return mret;

    pthread_mutex_lock(&g_lock);
    binder_status_t ret = STATUS_OK;

    switch (code) {
        case TX_GET_ACTIVE_BOOT_SLOT: {
            int32_t slot = (g_active_slot >= 0) ? g_active_slot
                           : (p_get_current_slot ? (int32_t)p_get_current_slot() : fallback_current_slot());
            aidl_write_ok(out);
            ret = AParcel_writeInt32(out, slot);
            break;
        }
        case TX_GET_CURRENT_SLOT: {
            int32_t slot = p_get_current_slot ? (int32_t)p_get_current_slot() : fallback_current_slot();
            aidl_write_ok(out);
            ret = AParcel_writeInt32(out, slot);
            break;
        }
        case TX_GET_NUMBER_SLOTS: {
            int32_t n = p_get_number_slots ? (int32_t)p_get_number_slots() : 2;
            aidl_write_ok(out);
            ret = AParcel_writeInt32(out, n);
            break;
        }
        case TX_GET_SNAPSHOT_MERGE_STATUS: {
            int32_t st = p_get_merge_status ? p_get_merge_status() : g_merge_status_cache;
            aidl_write_ok(out);
            ret = AParcel_writeInt32(out, st);
            break;
        }
        case TX_GET_SUFFIX: {
            int32_t slot = 0;
            AParcel_readInt32(in, &slot);
            const char *sfx = "";
            if (slot >= 0 && p_get_suffix) {
                const char *q = p_get_suffix((uint32_t)slot);
                if (q) sfx = q;
            } else if (slot == 0) {
                sfx = "_a";
            } else if (slot == 1) {
                sfx = "_b";
            }
            aidl_write_ok(out);
            ret = aidl_write_str(out, sfx);
            break;
        }
        case TX_IS_SLOT_BOOTABLE: {
            int32_t slot = 0;
            AParcel_readInt32(in, &slot);
            if (slot < 0 || slot >= (p_get_number_slots ? (int32_t)p_get_number_slots() : 2)) {
                ret = aidl_write_service_err(out, 100 /* INVALID_SLOT */, "invalid slot");
                break;
            }
            int32_t rc = p_is_slot_bootable ? p_is_slot_bootable((uint32_t)slot) : 1;
            if (rc < 0) {
                ret = aidl_write_service_err(out, 100, "invalid slot");
            } else {
                aidl_write_ok(out);
                ret = AParcel_writeBool(out, rc != 0);
            }
            break;
        }
        case TX_IS_SLOT_MARKED_SUCCESSFUL: {
            int32_t slot = 0;
            AParcel_readInt32(in, &slot);
            if (slot < 0 || slot >= (p_get_number_slots ? (int32_t)p_get_number_slots() : 2)) {
                ret = aidl_write_service_err(out, 100, "invalid slot");
                break;
            }
            int32_t rc = p_is_slot_marked_successful ? p_is_slot_marked_successful((uint32_t)slot) : 1;
            if (rc < 0) {
                ret = aidl_write_service_err(out, 100, "invalid slot");
            } else {
                aidl_write_ok(out);
                ret = AParcel_writeBool(out, rc != 0);
            }
            break;
        }
        case TX_MARK_BOOT_SUCCESSFUL: {
            int32_t rc = p_mark_boot_successful ? p_mark_boot_successful() : 0;
            if (rc == 0) ret = aidl_write_ok(out);
            else ret = aidl_write_service_err(out, 101 /* COMMAND_FAILED */, "markBootSuccessful failed");
            break;
        }
        case TX_SET_ACTIVE_BOOT_SLOT: {
            int32_t slot = 0;
            AParcel_readInt32(in, &slot);
            int32_t rc = p_set_active_boot_slot ? p_set_active_boot_slot((uint32_t)slot) : 0;
            if (rc == 0) {
                g_active_slot = slot;
                ret = aidl_write_ok(out);
            } else {
                ret = aidl_write_service_err(out, 100, "setActiveBootSlot failed");
            }
            break;
        }
        case TX_SET_SLOT_AS_UNBOOTABLE: {
            int32_t slot = 0;
            AParcel_readInt32(in, &slot);
            int32_t rc = p_set_slot_as_unbootable ? p_set_slot_as_unbootable((uint32_t)slot) : 0;
            if (rc == 0) ret = aidl_write_ok(out);
            else ret = aidl_write_service_err(out, 100, "setSlotAsUnbootable failed");
            break;
        }
        case TX_SET_SNAPSHOT_MERGE_STATUS: {
            int32_t st = 0;
            AParcel_readInt32(in, &st);
            /* libboot_control_qti.so returns C++ bool: true (1) = success, false (0) = failure */
            bool ok = p_set_merge_status ? p_set_merge_status(st) : true;
            if (ok) {
                g_merge_status_cache = st;
                ret = aidl_write_ok(out);
            } else {
                ret = aidl_write_service_err(out, 101, "setSnapshotMergeStatus failed");
            }
            break;
        }
        default:
            ret = STATUS_UNKNOWN_TRANSACTION;
            break;
    }

    pthread_mutex_unlock(&g_lock);
    return ret;
}

int main(void) {
    ALOGI(TAG, "Starting %s (AIDL V%d)", IFACE_INST, IFACE_VER);
    init_qti_bootctrl();
    ABinderProcess_setThreadPoolMaxThreadCount(2);
    ABinderProcess_startThreadPool();
    AIBinder_Class *clazz = AIBinder_Class_define(IFACE_DESC, on_create, on_destroy, on_transact);
    AIBinder *binder = AIBinder_new(clazz, NULL);
    AIBinder_markVintfStability(binder);
    binder_status_t st = AServiceManager_addService(binder, IFACE_INST);
    if (st != STATUS_OK) {
        ALOGE(TAG, "AServiceManager_addService(%s) failed: %d", IFACE_INST, st);
        return 1;
    }
    ALOGI(TAG, "Registered %s successfully", IFACE_INST);
    ABinderProcess_joinThreadPool();
    return 0;
}

#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach/mach.h>
#include <mach/vm_map.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (*dtor_fn)(void *);
typedef void (*delete_sub_fn)(void **);
typedef int (*free_surface_fn)(void *, void *, void *);

typedef struct {
    const char *name;
    uintptr_t vtable_vm;
    uintptr_t orig_vt0_vm;
    uintptr_t orig_vt1_vm;
    uintptr_t zero_insn_vm;
    uint8_t zero_insn[11];
    size_t slot_off;
    dtor_fn orig_vt0;
    dtor_fn orig_vt1;
} FixEntry;

static const uint8_t kExpectedUUID[16] = {
    0x00, 0x20, 0x40, 0x00, 0x02, 0x63, 0x40, 0x92,
    0xb4, 0x83, 0xcc, 0x25, 0x44, 0xd2, 0x63, 0x50
};

static const uint8_t kHelperPrologue[20] = {
    0x55, 0x48, 0x89, 0xe5, 0x48, 0x83, 0xec, 0x10,
    0x48, 0x89, 0x7d, 0xf8, 0x48, 0x8b, 0x45, 0xf8,
    0x48, 0x83, 0x38, 0x00
};

static const uint8_t kFreeSurfPrologue[20] = {
    0x55, 0x48, 0x89, 0xe5, 0x48, 0x83, 0xec, 0x20,
    0x48, 0x89, 0x7d, 0xf8, 0x48, 0x89, 0x75, 0xf0,
    0x48, 0x89, 0x55, 0xe8
};

static const uint8_t kHevcBadCheck[11] = {
    0x48, 0x8b, 0x45, 0xd0, 0xf6, 0x80, 0xae, 0x0b, 0x00, 0x00, 0x01
};

static const uint8_t kHevcAllocFlag[14] = {
    0x48, 0x8b, 0x85, 0x68, 0xff, 0xff, 0xff,
    0xc6, 0x80, 0xb8, 0x53, 0x00, 0x00, 0x01
};

static const uintptr_t kHelperVM      = 0x228290;
static const uintptr_t kFreeSurfVM    = 0x40f20;
static const uintptr_t kHevcVtableVM  = 0x75ce68;
static const uintptr_t kHevcVt0VM     = 0x22a8c0;
static const uintptr_t kHevcVt1VM     = 0x22a8e0;
static const uintptr_t kHevcBadChkVM  = 0x7759d;
static const uintptr_t kHevcFlagVM    = 0x137c49;
static const uintptr_t kHevcSubG12VM  = 0x758400;
static const uintptr_t kHevcSubBaseVM = 0x755bf0;

static FixEntry g_entries[4] = {
    {
        "H264", 0x75cd98, 0x227d10, 0x227d30, 0x227c09,
        {0x48, 0xc7, 0x80, 0xa8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        0x3a8, NULL, NULL
    },
    {
        "MPEG4VC1", 0x75cef8, 0x22f290, 0x22f2b0, 0x22f1e9,
        {0x48, 0xc7, 0x80, 0x60, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        0x160, NULL, NULL
    },
    {
        "MPEG2", 0x75cf88, 0x2312d0, 0x2312f0, 0x231239,
        {0x48, 0xc7, 0x80, 0x60, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        0x160, NULL, NULL
    },
    {
        "cap20", 0x75d0a8, 0x23bc00, 0x23bc20, 0x23bb39,
        {0x48, 0xc7, 0x80, 0xf8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        0x1f8, NULL, NULL
    },
};

static delete_sub_fn g_delete_sub = NULL;
static free_surface_fn g_free_surface = NULL;
static dtor_fn g_hevc_orig_vt0 = NULL;
static dtor_fn g_hevc_orig_vt1 = NULL;
static uintptr_t g_vabase = 0;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_patched = 0;

static int vlog_enabled(void) {
    const char *e = getenv("VALEAKFIX_LOG");
    return e && e[0] == '1';
}

static void cleanup_slot(const FixEntry *e, void *self) {
    if (!self) return;
    void **slot = (void **)((uint8_t *)self + e->slot_off);
    void *dec = *slot;
    if (!dec) return;
    void **vt = *(void ***)dec;
    if (vt && vt[7]) {
        ((void (*)(void *))vt[7])(dec);
    }
    if (vlog_enabled()) {
        fprintf(stderr, "[VALeakFix] cleanup %s self=%p dec=%p\n", e->name, self, dec);
    }
    g_delete_sub(slot);
    *slot = NULL;
}

static void cleanup_hevc_5250(void *self) {
    if (!self || !g_free_surface) return;
    uint8_t *dec = *(uint8_t **)((uint8_t *)self + 0x2e8);
    if (!dec) return;
    uintptr_t vtbl = *(uintptr_t *)dec;
    if (vtbl != g_vabase + kHevcSubG12VM && vtbl != g_vabase + kHevcSubBaseVM) return;
    if ((dec[0x53b8] & 1) && !(dec[0xbae] & 1)) {
        void *osif = *(void **)(dec + 0x10);
        if (osif) {
            if (vlog_enabled()) {
                fprintf(stderr, "[VALeakFix] cleanup HEVC_5250 self=%p dec=%p\n", self, dec);
            }
            g_free_surface(osif, dec + 0x5250, NULL);
        }
        dec[0x53b8] = 0;
    }
}

#define DEFINE_WRAPPERS(IDX) \
    static void wrap_vt0_##IDX(void *self) { \
        cleanup_slot(&g_entries[IDX], self); \
        g_entries[IDX].orig_vt0(self); \
    } \
    static void wrap_vt1_##IDX(void *self) { \
        cleanup_slot(&g_entries[IDX], self); \
        g_entries[IDX].orig_vt1(self); \
    }

DEFINE_WRAPPERS(0)
DEFINE_WRAPPERS(1)
DEFINE_WRAPPERS(2)
DEFINE_WRAPPERS(3)

static dtor_fn g_wrap_vt0[4] = { wrap_vt0_0, wrap_vt0_1, wrap_vt0_2, wrap_vt0_3 };
static dtor_fn g_wrap_vt1[4] = { wrap_vt1_0, wrap_vt1_1, wrap_vt1_2, wrap_vt1_3 };

static void wrap_hevc_vt0(void *self) {
    cleanup_hevc_5250(self);
    g_hevc_orig_vt0(self);
}

static void wrap_hevc_vt1(void *self) {
    cleanup_hevc_5250(self);
    g_hevc_orig_vt1(self);
}

static int check_uuid(const struct mach_header_64 *mh) {
    if (!mh || mh->magic != MH_MAGIC_64) return 0;
    const uint8_t *p = (const uint8_t *)(mh + 1);
    for (uint32_t i = 0; i < mh->ncmds; i++) {
        const struct load_command *lc = (const struct load_command *)p;
        if (lc->cmdsize < sizeof(struct load_command)) return 0;
        if (lc->cmd == LC_UUID && lc->cmdsize >= sizeof(struct uuid_command)) {
            const struct uuid_command *uc = (const struct uuid_command *)lc;
            return memcmp(uc->uuid, kExpectedUUID, 16) == 0;
        }
        p += lc->cmdsize;
    }
    return 0;
}

static void on_image_added(const struct mach_header *mh_raw, intptr_t slide) {
    if (!mh_raw || mh_raw->magic != MH_MAGIC_64) return;
    if (!check_uuid((const struct mach_header_64 *)mh_raw)) return;

    pthread_mutex_lock(&g_lock);
    if (g_patched) {
        pthread_mutex_unlock(&g_lock);
        return;
    }

    const uint8_t *base = (const uint8_t *)slide;
    if (memcmp(base + kHelperVM, kHelperPrologue, sizeof(kHelperPrologue)) != 0) {
        fprintf(stderr, "[VALeakFix] abort: helper prologue mismatch\n");
        pthread_mutex_unlock(&g_lock);
        return;
    }

    for (int i = 0; i < 4; i++) {
        FixEntry *e = &g_entries[i];
        uintptr_t *vt = (uintptr_t *)(base + e->vtable_vm);
        if (memcmp(base + e->zero_insn_vm, e->zero_insn, sizeof(e->zero_insn)) != 0 ||
            vt[0] != (uintptr_t)(base + e->orig_vt0_vm) ||
            vt[1] != (uintptr_t)(base + e->orig_vt1_vm)) {
            fprintf(stderr, "[VALeakFix] abort: %s verification mismatch\n", e->name);
            pthread_mutex_unlock(&g_lock);
            return;
        }
    }

    int hevc_ok =
        memcmp(base + kFreeSurfVM, kFreeSurfPrologue, sizeof(kFreeSurfPrologue)) == 0 &&
        memcmp(base + kHevcBadChkVM, kHevcBadCheck, sizeof(kHevcBadCheck)) == 0 &&
        memcmp(base + kHevcFlagVM, kHevcAllocFlag, sizeof(kHevcAllocFlag)) == 0 &&
        ((uintptr_t *)(base + kHevcVtableVM))[0] == (uintptr_t)(base + kHevcVt0VM) &&
        ((uintptr_t *)(base + kHevcVtableVM))[1] == (uintptr_t)(base + kHevcVt1VM);

    vm_size_t ps = vm_page_size;
    uintptr_t min_addr = (uintptr_t)(base + g_entries[0].vtable_vm) & ~(ps - 1);
    uintptr_t max_addr = ((uintptr_t)(base + g_entries[3].vtable_vm) + 2 * sizeof(uintptr_t) + ps - 1) & ~(ps - 1);
    vm_size_t len = (vm_size_t)(max_addr - min_addr);

    kern_return_t kr = vm_protect(mach_task_self(), min_addr, len, FALSE,
                                  VM_PROT_READ | VM_PROT_WRITE);
    if (kr != KERN_SUCCESS) {
        kr = vm_protect(mach_task_self(), min_addr, len, FALSE,
                        VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
    }
    if (kr != KERN_SUCCESS) {
        fprintf(stderr, "[VALeakFix] abort: vm_protect RW failed kr=0x%x\n", kr);
        pthread_mutex_unlock(&g_lock);
        return;
    }

    g_vabase = (uintptr_t)base;
    g_delete_sub = (delete_sub_fn)(base + kHelperVM);
    for (int i = 0; i < 4; i++) {
        FixEntry *e = &g_entries[i];
        uintptr_t *vt = (uintptr_t *)(base + e->vtable_vm);
        e->orig_vt0 = (dtor_fn)vt[0];
        e->orig_vt1 = (dtor_fn)vt[1];
        vt[0] = (uintptr_t)g_wrap_vt0[i];
        vt[1] = (uintptr_t)g_wrap_vt1[i];
    }

    if (hevc_ok) {
        uintptr_t *hvt = (uintptr_t *)(base + kHevcVtableVM);
        g_free_surface = (free_surface_fn)(base + kFreeSurfVM);
        g_hevc_orig_vt0 = (dtor_fn)hvt[0];
        g_hevc_orig_vt1 = (dtor_fn)hvt[1];
        hvt[0] = (uintptr_t)wrap_hevc_vt0;
        hvt[1] = (uintptr_t)wrap_hevc_vt1;
    } else {
        fprintf(stderr, "[VALeakFix] warn: HEVC 0x5250 guard mismatch, skipped HEVC patch\n");
    }

    kr = vm_protect(mach_task_self(), min_addr, len, FALSE, VM_PROT_READ);
    if (kr != KERN_SUCCESS) {
        fprintf(stderr, "[VALeakFix] warn: vm_protect RO failed kr=0x%x\n", kr);
    }

    g_patched = 1;
    if (vlog_enabled()) {
        fprintf(stderr, "[VALeakFix] patched 4+hevc(%d) vtables (base=%p)\n", hevc_ok, base);
    }
    pthread_mutex_unlock(&g_lock);
}

__attribute__((constructor))
static void valeakfix_init(void) {
    const char *dis = getenv("VALEAKFIX_DISABLE");
    if (dis && dis[0] == '1') return;
    _dyld_register_func_for_add_image(on_image_added);
}

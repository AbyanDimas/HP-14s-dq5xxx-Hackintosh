#include <mach/mach_types.h>
#include <libkern/libkern.h>

extern kern_return_t _start(kmod_info_t *ki, void *data);
extern kern_return_t _stop(kmod_info_t *ki, void *data);
extern kern_return_t HP14SAudioTapFix_kern_start(kmod_info_t *ki, void *data);
extern kern_return_t HP14SAudioTapFix_kern_stop(kmod_info_t *ki, void *data);

__attribute__((visibility("default"))) KMOD_EXPLICIT_DECL(local.hp14s.HP14SAudioTapFix, "1.0.0", _start, _stop)
__attribute__((visibility("default"))) kmod_start_func_t *_realmain = HP14SAudioTapFix_kern_start;
__attribute__((visibility("default"))) kmod_stop_func_t *_antimain = HP14SAudioTapFix_kern_stop;
__attribute__((visibility("default"))) int _kext_apple_cc = __APPLE_CC__;

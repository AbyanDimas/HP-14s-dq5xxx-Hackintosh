//
//  HP14SAudioTapFix.cpp
//  Minimal Lilu plugin that keeps AppleHDA's virtual loopback tap stream
//  (IOAudioStreamTap = 1) aligned with 48 kHz capture (e.g. TGLDmic), avoiding
//  44.1/48 kHz VoiceProcessorV3 / CoreAudio proxy overloads during calls.
//
//  Boot-args:
//    -hp14saudiotapoff      Disable plugin completely
//    -hp14saudiotapkeep44   Reorder 48 kHz first and append 44.1 kHz at the end
//                           (default: omit 44.1 kHz on tap stream when 48 kHz exists)
//

#include <Headers/plugin_start.hpp>
#include <Headers/kern_api.hpp>
#include <Headers/kern_util.hpp>
#include <Headers/kern_version.hpp>
#include <IOKit/IOLib.h>
#include <IOKit/IOLocks.h>
#include <kern/thread.h>
#include "AudioTapPolicy.hpp"

#define MODULE_SHORT "atf"

static const char *kKextIOAudioFamilyPath[] = {
    "/System/Library/Extensions/IOAudioFamily.kext/Contents/MacOS/IOAudioFamily"
};
static const char *kKextAppleHDAPath[] = {
    "/System/Library/Extensions/AppleHDA.kext/Contents/MacOS/AppleHDA"
};

static KernelPatcher::KextInfo kextIOAudioFamily {
    "com.apple.iokit.IOAudioFamily",
    kKextIOAudioFamilyPath,
    arrsize(kKextIOAudioFamilyPath),
    {true},
    {},
    KernelPatcher::KextInfo::Unloaded
};

static KernelPatcher::KextInfo kextAppleHDA {
    "com.apple.driver.AppleHDA",
    kKextAppleHDAPath,
    arrsize(kKextAppleHDAPath),
    {true},
    {},
    KernelPatcher::KextInfo::Unloaded
};

using t_publishVirtual = uint32_t (*)(void *engine, void *stream, void *fmt);
using t_addAvailFmt = uint32_t (*)(void *stream, const void *fmt, const void *ext,
                                   const AudioTapPolicy::SampleRate *minRate,
                                   const AudioTapPolicy::SampleRate *maxRate,
                                   const void *ioFuncList, uint32_t numIOFuncs);

static mach_vm_address_t orig_publishVirtual = 0;
static mach_vm_address_t orig_addAvailFmt = 0;
static bool gKeep44 = false;
static bool gHooksReady = false;
static bool gIoAudioRouted = false;
static bool gAppleHdaRouted = false;

static constexpr size_t kMaxSlots = 4;
static IOLock *gLock = nullptr;
static AudioTapPolicy::TapSessionState gSlots[kMaxSlots] {};

static uint32_t hooked_addAvailFmt(void *stream, const void *fmt, const void *ext,
                                   const AudioTapPolicy::SampleRate *minRate,
                                   const AudioTapPolicy::SampleRate *maxRate,
                                   const void *ioFuncList, uint32_t numIOFuncs) {
    if (gLock && gHooksReady && stream) {
        thread_t self = current_thread();
        IOLockLock(gLock);
        for (size_t i = 0; i < kMaxSlots; i++) {
            if (gSlots[i].active && gSlots[i].thread == self && gSlots[i].stream == stream) {
                bool forward = gSlots[i].onAddFormat(fmt, ext, minRate, maxRate, ioFuncList, numIOFuncs);
                IOLockUnlock(gLock);
                if (!forward) {
                    return 0; // kIOReturnSuccess
                }
                return FunctionCast(hooked_addAvailFmt, orig_addAvailFmt)(
                    stream, fmt, ext, minRate, maxRate, ioFuncList, numIOFuncs);
            }
        }
        IOLockUnlock(gLock);
    }
    return FunctionCast(hooked_addAvailFmt, orig_addAvailFmt)(
        stream, fmt, ext, minRate, maxRate, ioFuncList, numIOFuncs);
}

static uint32_t hooked_publishVirtual(void *engine, void *stream, void *fmt) {
    if (!gLock || !gHooksReady || !stream) {
        return FunctionCast(hooked_publishVirtual, orig_publishVirtual)(engine, stream, fmt);
    }

    thread_t self = current_thread();
    size_t slot = kMaxSlots;
    IOLockLock(gLock);
    for (size_t i = 0; i < kMaxSlots; i++) {
        if (!gSlots[i].active) {
            slot = i;
            gSlots[i].begin(self, stream, gKeep44);
            break;
        }
    }
    IOLockUnlock(gLock);

    uint32_t ret = FunctionCast(hooked_publishVirtual, orig_publishVirtual)(engine, stream, fmt);

    if (slot >= kMaxSlots) {
        return ret;
    }

    AudioTapPolicy::DeferredEntry replay[AudioTapPolicy::kMaxBuffered];
    size_t replayCount = 0;
    bool saw48 = false;

    IOLockLock(gLock);
    if (gSlots[slot].active && gSlots[slot].thread == self && gSlots[slot].stream == stream) {
        saw48 = gSlots[slot].saw48k;
        if (gSlots[slot].shouldReplayBuffered()) {
            replayCount = gSlots[slot].bufferedCount;
            for (size_t i = 0; i < replayCount; i++) {
                replay[i] = gSlots[slot].buffered[i];
            }
        }
        gSlots[slot].end();
    }
    IOLockUnlock(gLock);

    for (size_t i = 0; i < replayCount; i++) {
        FunctionCast(hooked_addAvailFmt, orig_addAvailFmt)(
            stream, replay[i].fmt.data, replay[i].ext.data,
            &replay[i].minRate, &replay[i].maxRate,
            replay[i].ioFuncList, replay[i].numIOFuncs);
    }
    SYSLOG(MODULE_SHORT, "tap stream formats adjusted: saw48k=%d replayed44k=%zu keep44=%d ret=0x%x",
           saw48 ? 1 : 0, replayCount, gKeep44 ? 1 : 0, ret);
    return ret;
}

static void onKextLoad(void *, KernelPatcher &patcher, size_t index, mach_vm_address_t address, size_t size) {
    if (index == kextIOAudioFamily.loadIndex && !gIoAudioRouted) {
        KernelPatcher::RouteRequest req(
            "__ZN13IOAudioStream18addAvailableFormatEPK20_IOAudioStreamFormatPK29_IOAudioStreamFormatExtensionPK18_IOAudioSampleRateS8_PKPFiPKvPvjjS2_PS_Ej",
            hooked_addAvailFmt, orig_addAvailFmt);
        if (patcher.routeMultiple(index, &req, 1, address, size)) {
            gIoAudioRouted = true;
            SYSLOG(MODULE_SHORT, "routed IOAudioStream::addAvailableFormat");
        } else {
            patcher.clearError();
            SYSLOG(MODULE_SHORT, "failed to route IOAudioStream::addAvailableFormat");
        }
    } else if (index == kextAppleHDA.loadIndex && !gAppleHdaRouted) {
        KernelPatcher::RouteRequest req(
            "__ZN14AppleHDAEngine39publishAvailableFormatsForVirtualStreamEP13IOAudioStreamP20_IOAudioStreamFormat",
            hooked_publishVirtual, orig_publishVirtual);
        if (patcher.routeMultiple(index, &req, 1, address, size)) {
            gAppleHdaRouted = true;
            SYSLOG(MODULE_SHORT, "routed AppleHDAEngine::publishAvailableFormatsForVirtualStream");
        } else {
            patcher.clearError();
            SYSLOG(MODULE_SHORT, "failed to route AppleHDAEngine::publishAvailableFormatsForVirtualStream");
        }
    }
    gHooksReady = gIoAudioRouted && gAppleHdaRouted;
}

static void pluginStart() {
    SYSLOG(MODULE_SHORT, "start");
    gKeep44 = checkKernelArgument("-hp14saudiotapkeep44");
    gLock = IOLockAlloc();
    if (!gLock) {
        SYSLOG(MODULE_SHORT, "failed to allocate lock");
        return;
    }
    lilu.onKextLoadForce(&kextIOAudioFamily, 1, onKextLoad);
    lilu.onKextLoadForce(&kextAppleHDA, 1, onKextLoad);
}

static const char *bootargOff[] { "-hp14saudiotapoff" };
static const char *bootargDebug[] { "-hp14saudiotapdbg" };
static const char *bootargBeta[] { "-hp14saudiotapbeta" };

PluginConfiguration ADDPR(config) {
    xStringify(PRODUCT_NAME),
    parseModuleVersion(xStringify(MODULE_VERSION)),
    LiluAPI::AllowNormal,
    bootargOff,
    arrsize(bootargOff),
    bootargDebug,
    arrsize(bootargDebug),
    bootargBeta,
    arrsize(bootargBeta),
    KernelVersion::Sonoma,
    KernelVersion::Sequoia,
    pluginStart
};

#pragma once

#include <stddef.h>
#include <stdint.h>

namespace AudioTapPolicy {

static constexpr size_t kMaxBuffered = 8;
static constexpr uint32_t kRate44100 = 44100U;
static constexpr uint32_t kRate48000 = 48000U;

struct FormatBytes {
    uint8_t data[24];
};

struct FormatExtBytes {
    uint8_t data[16];
};

struct SampleRate {
    uint32_t whole;
    uint32_t fraction;
};

struct DeferredEntry {
    FormatBytes fmt;
    FormatExtBytes ext;
    SampleRate minRate;
    SampleRate maxRate;
    const void *ioFuncList;
    uint32_t numIOFuncs;
};

struct TapSessionState {
    void *thread;
    void *stream;
    bool active;
    bool saw48k;
    bool keep44k;
    size_t bufferedCount;
    DeferredEntry buffered[kMaxBuffered];

    void begin(void *t, void *s, bool keep44) {
        thread = t;
        stream = s;
        active = true;
        saw48k = false;
        keep44k = keep44;
        bufferedCount = 0;
    }

    void end() {
        thread = nullptr;
        stream = nullptr;
        active = false;
        saw48k = false;
        bufferedCount = 0;
    }

    // Returns true if addAvailableFormat should be forwarded immediately;
    // returns false if the 44.1 kHz entry was deferred into buffered[].
    bool onAddFormat(const void *fmt24, const void *ext16,
                     const SampleRate *minRate, const SampleRate *maxRate,
                     const void *ioFuncList, uint32_t numIOFuncs) {
        if (!minRate || !maxRate || !fmt24 || !ext16) {
            return true;
        }
        if (minRate->whole == kRate48000 && maxRate->whole == kRate48000 &&
            minRate->fraction == 0 && maxRate->fraction == 0) {
            saw48k = true;
            return true;
        }
        if (minRate->whole == kRate44100 && maxRate->whole == kRate44100 &&
            minRate->fraction == 0 && maxRate->fraction == 0) {
            if (bufferedCount < kMaxBuffered) {
                DeferredEntry &e = buffered[bufferedCount++];
                for (size_t i = 0; i < 24; i++) e.fmt.data[i] = static_cast<const uint8_t *>(fmt24)[i];
                for (size_t i = 0; i < 16; i++) e.ext.data[i] = static_cast<const uint8_t *>(ext16)[i];
                e.minRate = *minRate;
                e.maxRate = *maxRate;
                e.ioFuncList = ioFuncList;
                e.numIOFuncs = numIOFuncs;
                return false;
            }
            // Buffer full: pass through rather than dropping silently.
            return true;
        }
        return true;
    }

    bool shouldReplayBuffered() const {
        return bufferedCount > 0 && (keep44k || !saw48k);
    }
};

} // namespace AudioTapPolicy

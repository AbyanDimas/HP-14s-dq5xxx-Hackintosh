#include "AudioTapPolicy.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    uint8_t fmt[24], ext[16];
    memset(fmt, 0xAA, sizeof(fmt));
    memset(ext, 0x55, sizeof(ext));
    AudioTapPolicy::SampleRate r44 {44100, 0}, r48 {48000, 0}, r96 {96000, 0};

    // Case 1: drop 44.1 kHz when 48 kHz exists (default)
    AudioTapPolicy::TapSessionState st;
    st.begin((void *)1, (void *)2, false);
    assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    assert(st.onAddFormat(fmt, ext, &r48, &r48, nullptr, 0));
    assert(st.onAddFormat(fmt, ext, &r96, &r96, nullptr, 0));
    assert(st.saw48k);
    assert(st.bufferedCount == 3);
    assert(!st.shouldReplayBuffered());
    st.end();

    // Case 2: keep44 reorders 48 kHz first and replays 44.1 kHz after
    st.begin((void *)1, (void *)2, true);
    assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    assert(st.onAddFormat(fmt, ext, &r48, &r48, nullptr, 0));
    assert(st.shouldReplayBuffered());
    assert(st.bufferedCount == 1);
    assert(st.buffered[0].minRate.whole == 44100);
    st.end();

    // Case 3: fail-safe replays 44.1 kHz when 48 kHz is absent
    st.begin((void *)1, (void *)2, false);
    assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    assert(st.shouldReplayBuffered());
    assert(st.bufferedCount == 1);
    st.end();

    // Case 4: overflow beyond kMaxBuffered passes through safely
    st.begin((void *)1, (void *)2, false);
    for (size_t i = 0; i < AudioTapPolicy::kMaxBuffered; i++) {
        assert(!st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    }
    assert(st.onAddFormat(fmt, ext, &r44, &r44, nullptr, 0));
    st.end();

    printf("PASS: test_tap_filter all 4 cases passed\n");
    return 0;
}

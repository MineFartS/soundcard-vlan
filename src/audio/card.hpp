// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#define MINIAUDIO_IMPLEMENTATION

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>

#include "lib/miniaudio/miniaudio.h"
#include "src/audio/constants.hpp"
#include "src/audio/pcm16.hpp"

namespace audio {

    using namespace std::chrono_literals;

    ma_device dac{};
    std::atomic<const PCM16*> tx_buf_{ nullptr };
    size_t tx_pos_ = 0;

    void callback(ma_device* /*dev*/, void* out, const void* /*in*/, ma_uint32 frames) {
        auto* dst = static_cast<int16_t*>(out);
        const PCM16* buf = tx_buf_.load(std::memory_order_acquire);

        if (!buf || tx_pos_ >= buf->size()) {
            std::memset(dst, 0, frames * sizeof(int16_t));
            if (buf) tx_buf_.store(nullptr, std::memory_order_release);
            return;
        }

        size_t n = std::min<size_t>(frames, buf->size() - tx_pos_);
        std::memcpy(dst, buf->data() + tx_pos_, n * sizeof(int16_t));
        if (n < frames) {
            std::memset(dst + n, 0, (frames - n) * sizeof(int16_t));
        }

        tx_pos_ += n;
        if (tx_pos_ >= buf->size()) {
            tx_buf_.store(nullptr, std::memory_order_release);
        }
    }

    void init() {
        ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
        cfg.playback.format   = ma_format_s16;
        cfg.playback.channels = 1;
        cfg.sampleRate        = SAMPLE_RATE;
        cfg.dataCallback      = callback;
        // TODO - Support devices other than default

        ma_device_init(nullptr, &cfg, &dac);
        ma_device_start(&dac);
    }

    void cleanup() {
        tx_buf_.store(nullptr, std::memory_order_release);
        ma_device_uninit(&dac);
    }

    void play(const PCM16& samples) {
        if (samples.empty()) return;

        tx_pos_ = 0;
        tx_buf_.store(&samples, std::memory_order_release);

        while (tx_buf_.load(std::memory_order_acquire) != nullptr) {
            std::this_thread::sleep_for(1ms);
        }
    }

} // namespace audio

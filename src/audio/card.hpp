// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#define MINIAUDIO_IMPLEMENTATION

#include <algorithm>
#include <atomic>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>

#include "lib/philh_myftp_biz/remap.h"
#include "lib/miniaudio/miniaudio.h"
#include "src/audio/constants.hpp"
#include "src/pcm16.hpp"

namespace audio {

    using dev_id = optional<ma_device_id>;

    int input_dev;
    int output_dev;

    ma_context ctx{};
    ma_device dac{};
    bool ctx_ready_ = false;
    bool dac_ready_ = false;

    std::atomic<const pcm16::Frame*> tx_buf_{ nullptr };
    std::atomic<size_t> tx_pos_{ 0 };

    pcm16::Queue rx_queue_(128);

    void callback(ma_device* /*dev*/, void* out, const void* in, ma_uint32 frames) {
        
        // Capture incoming microphone samples into the lock-free RX queue
        if (in && frames > 0) {
            const auto* src = static_cast<const int16_t*>(in);
            rx_queue_.try_enqueue(pcm16::Frame(src, src + frames));
        }

        // Play outgoing speaker samples from the active TX buffer
        auto* dst = static_cast<int16_t*>(out);
        const pcm16::Frame* buf = tx_buf_.load(std::memory_order_acquire);

        if (!buf) {
            std::memset(dst, 0, frames * sizeof(int16_t));
            return;
        }

        size_t pos = tx_pos_.load(std::memory_order_relaxed);
        if (pos >= buf->size()) {
            std::memset(dst, 0, frames * sizeof(int16_t));
            tx_buf_.store(nullptr, std::memory_order_release);
            return;
        }

        size_t n = std::min<size_t>(frames, buf->size() - pos);
        std::memcpy(dst, buf->data() + pos, n * sizeof(int16_t));
        if (n < frames) {
            std::memset(dst + n, 0, (frames - n) * sizeof(int16_t));
        }

        pos += n;
        tx_pos_.store(pos, std::memory_order_relaxed);
        if (pos >= buf->size()) {
            tx_buf_.store(nullptr, std::memory_order_release);
        }
    }

    dev_id _get_device(str name, int device, ma_device_info* infos, int count) {

        if (0 <= device && device < count)
            return infos[device].id;

        std::cerr << name << " device '" << device << "' not found. Available devices:\n";
        for (int i = 0; i < count; ++i) {
            std::cerr << "  [" << i << "] " << infos[i].name << "\n";
        }

        return nullopt;
    }

    void init() {

        ma_context_init(nullptr, 0, nullptr, &ctx);
        ctx_ready_ = true;

        ma_device_config cfg  = ma_device_config_init(ma_device_type_duplex);
        cfg.playback.format   = ma_format_s16;
        cfg.playback.channels = 1;
        cfg.capture.format    = ma_format_s16;
        cfg.capture.channels  = 1;
        cfg.sampleRate        = SAMPLE_RATE;
        cfg.dataCallback      = callback;

        ma_device_info* playback_infos = nullptr;
        ma_uint32 playback_count = 0;
        ma_device_info* capture_infos = nullptr;
        ma_uint32 capture_count = 0;
        ma_context_get_devices(&ctx, &playback_infos, &playback_count, &capture_infos, &capture_count);

        // Only look up specific device IDs when not using the system default
        dev_id play_id = _get_device("Playback", output_dev, playback_infos, static_cast<int>(playback_count));
        dev_id cap_id  = _get_device("Capture",  input_dev,  capture_infos,  static_cast<int>(capture_count));
        if (!play_id || !cap_id) {
            ma_context_uninit(&ctx);
            ctx_ready_ = false;
            return;
        }
        cfg.playback.pDeviceID = &(*play_id);
        cfg.capture.pDeviceID  = &(*cap_id);

        ma_device_init(&ctx, &cfg, &dac);
        ma_device_start(&dac);

        dac_ready_ = true;
        std::cout << "Audio duplex initialized: Out=[" << dac.playback.name
                  << "] In=[" << dac.capture.name << "]\n";
    }

    void cleanup() {
        tx_buf_.store(nullptr, std::memory_order_release);
        if (dac_ready_) {
            ma_device_uninit(&dac);
            dac_ready_ = false;
        }
        if (ctx_ready_) {
            ma_context_uninit(&ctx);
            ctx_ready_ = false;
        }
    }

    void play(const pcm16::Frame& samples) {
        if (!dac_ready_ || samples.empty()) return;

        tx_pos_.store(0, std::memory_order_relaxed);
        tx_buf_.store(&samples, std::memory_order_release);

        while (tx_buf_.load(std::memory_order_acquire) != nullptr) {
            thread::sleep_for(1ms);
        }
    }

    pcm16::Frame listen() {
        pcm16::Frame chunk;
        if (dac_ready_)
            rx_queue_.wait_dequeue(chunk);
        return chunk;
    }

} // namespace audio

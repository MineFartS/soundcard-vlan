// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#define MINIAUDIO_IMPLEMENTATION

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <thread>

#include "lib/philh_myftp_biz/stru.h"
#include "lib/philh_myftp_biz/remap.h"
#include "lib/miniaudio/miniaudio.h"
#include "src/audio/constants.hpp"
#include "src/audio/pcm16.hpp"

namespace audio {

    str device;

    ma_context ctx{};
    ma_device dac{};
    bool ctx_ready_ = false;
    bool dac_ready_ = false;
    std::atomic<const PCM16*> tx_buf_{ nullptr };
    std::atomic<size_t> tx_pos_{ 0 };

    void callback(ma_device* /*dev*/, void* out, const void* /*in*/, ma_uint32 frames) {
        auto* dst = static_cast<int16_t*>(out);
        const PCM16* buf = tx_buf_.load(std::memory_order_acquire);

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

    optional<ma_device_id> _get_device() {
        ma_device_info* playback_infos = nullptr;
        ma_uint32 playback_count = 0;

        ma_result res = ma_context_get_devices(&ctx, &playback_infos, &playback_count, nullptr, nullptr);
        if (res != MA_SUCCESS) {
            std::cerr << "Failed to enumerate playback devices: " << ma_result_description(res) << "\n";
            return nullopt;
        }

        for (ma_uint32 i = 0; i < playback_count; ++i) {
            if (stru::has_str_nc<str>(playback_infos[i].name, device)) {
                return playback_infos[i].id;
            }
        }

        std::cerr << "Playback device '" << device << "' not found. Available devices:\n";
        for (ma_uint32 i = 0; i < playback_count; ++i) {
            std::cerr << "  [" << i << "] " << playback_infos[i].name << "\n";
        }

        return nullopt;
    }

    void init() {
        ma_result res = ma_context_init(nullptr, 0, nullptr, &ctx);
        if (res != MA_SUCCESS) {
            std::cerr << "Failed to initialize audio context: " << ma_result_description(res) << "\n";
            return;
        }
        ctx_ready_ = true;

        ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
        cfg.playback.format   = ma_format_s16;
        cfg.playback.channels = 1;
        cfg.sampleRate        = SAMPLE_RATE;
        cfg.dataCallback      = callback;

        // Only look up a specific device ID when not using the system default
        optional<ma_device_id> dev_id;
        if (device != "default") {
            dev_id = _get_device();
            if (!dev_id) {
                ma_context_uninit(&ctx);
                ctx_ready_ = false;
                return;
            }
            cfg.playback.pDeviceID = &(*dev_id);
        }

        res = ma_device_init(&ctx, &cfg, &dac);
        if (res != MA_SUCCESS) {
            std::cerr << "Failed to initialize audio device: " << ma_result_description(res) << "\n";
            ma_context_uninit(&ctx);
            ctx_ready_ = false;
            return;
        }

        res = ma_device_start(&dac);
        if (res != MA_SUCCESS) {
            std::cerr << "Failed to start audio device: " << ma_result_description(res) << "\n";
            ma_device_uninit(&dac);
            ma_context_uninit(&ctx);
            ctx_ready_ = false;
            return;
        }

        dac_ready_ = true;
        std::cout << "Audio device initialized: " << dac.playback.name << "\n";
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

    void play(const PCM16& samples) {
        if (!dac_ready_ || samples.empty()) return;

        tx_pos_.store(0, std::memory_order_relaxed);
        tx_buf_.store(&samples, std::memory_order_release);

        while (tx_buf_.load(std::memory_order_acquire) != nullptr) {
            thread::sleep_for(1ms);
        }
    }

} // namespace audio

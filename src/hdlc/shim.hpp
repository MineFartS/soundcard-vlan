// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstring>
#include <cstdint>
#include <thread>
#include <chrono>

#define MINIAUDIO_IMPLEMENTATION
#include "lib/miniaudio/miniaudio.h"

extern "C" {
    #include "lib/direwolf/audio.h"
    #include "lib/direwolf/gen_tone.h"
    #include "lib/direwolf/hdlc_send.h"
}

static ma_pcm_rb g_rb;
static ma_device g_device;

// Batches single-byte writes from Dire Wolf into s16 frames before ring-buffer commit
static uint8_t g_pcm_byte_buf[1024];
static size_t  g_pcm_byte_len = 0;

// Sink called by gen_tone.c for each generated 16-bit PCM byte (little-endian)
extern "C" int audio_put(int a, int c) {
    (void)a;
    g_pcm_byte_buf[g_pcm_byte_len++] = static_cast<uint8_t>(c);
    if (g_pcm_byte_len == sizeof(g_pcm_byte_buf)) {
        audio_flush(a);
    }
    return 0;
}

// Flushes staged PCM bytes to the ring buffer; blocks briefly if playback lags behind
extern "C" int audio_flush(int a) {
    (void)a;
    size_t offset = 0;

    while (offset < g_pcm_byte_len) {
        ma_uint32 frames_to_write = static_cast<ma_uint32>((g_pcm_byte_len - offset) / sizeof(int16_t));
        if (frames_to_write == 0) break;

        void* pMapped = nullptr;
        ma_pcm_rb_acquire_write(&g_rb, &frames_to_write, &pMapped);

        if (frames_to_write > 0) {
            std::memcpy(pMapped, g_pcm_byte_buf + offset, frames_to_write * sizeof(int16_t));
            ma_pcm_rb_commit_write(&g_rb, frames_to_write);
            offset += frames_to_write * sizeof(int16_t);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    g_pcm_byte_len = 0;
    return 0;
}

// Required stub for Dire Wolf DSP modules
extern "C" void text_color_set(int c) { (void)c; }

// Lock-free OS audio callback; outputs silence when the ring buffer is empty
static void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    (void)pDevice;
    (void)pInput;

    int16_t* out = static_cast<int16_t*>(pOutput);
    ma_uint32 read_total = 0;

    while (read_total < frameCount) {
        ma_uint32 to_read = frameCount - read_total;
        void* pMapped = nullptr;
        ma_pcm_rb_acquire_read(&g_rb, &to_read, &pMapped);

        if (to_read == 0) break;

        std::memcpy(out + read_total, pMapped, to_read * sizeof(int16_t));
        ma_pcm_rb_commit_read(&g_rb, to_read);
        read_total += to_read;
    }

    if (read_total < frameCount) {
        std::memset(out + read_total, 0, (frameCount - read_total) * sizeof(int16_t));
    }
}

// Configures Bell 202 AFSK (1200 baud, 1200/2200 Hz) and starts 44.1 kHz mono playback
void init_direwolf_audio() {
    struct audio_s cfg{};
    cfg.adev[0].defined         = 1;
    cfg.adev[0].samples_per_sec = 44100;
    cfg.adev[0].num_channels    = 1;
    cfg.adev[0].bits_per_sample = 16;

    cfg.chan_medium[0]        = MEDIUM_RADIO;
    cfg.achan[0].modem_type   = MODEM_AFSK;
    cfg.achan[0].mark_freq    = 1200;
    cfg.achan[0].space_freq   = 2200;
    cfg.achan[0].baud         = 1200;

    gen_tone_init(&cfg, 50, 0); // 50% amplitude to avoid clipping

    ma_pcm_rb_init(ma_format_s16, 1, 44100 * 2, nullptr, nullptr, &g_rb);

    ma_device_config dev_cfg  = ma_device_config_init(ma_device_type_playback);
    dev_cfg.playback.format   = ma_format_s16;
    dev_cfg.playback.channels = 1;
    dev_cfg.sampleRate        = 44100;
    dev_cfg.dataCallback      = data_callback;

    ma_device_init(nullptr, &dev_cfg, &g_device);
    ma_device_start(&g_device);
}


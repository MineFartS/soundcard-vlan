// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>
#include <unistd.h>

#include "lib/libmodem/bitstream.h"
#include "lib/libmodem/demodulator.h"
#include "lib/libmodem/libmodem.hpp"
#include "lib/tncattach/tncattach.hpp"

#include "src/audio/card.hpp"
#include "src/audio/constants.hpp"
#include "src/audio/pcm16.hpp"
#include "src/frame/kiss.hpp"
#include "src/kiss/log.hpp"
#include "src/kiss/types.hpp"

namespace rx {

    using _queue = audio::rx_queue_;

    // Demodulates incoming PCM16 audio into HDLC bits, verifies AX.25 CRC, and writes to TAP.
    inline void run_mic() {

        libmodem::afsk_demodulator demodulator(
            audio::MARK_FREQ_HZ,
            audio::SPACE_FREQ_HZ,
            audio::BAUD_RATE,
            audio::SAMPLE_RATE
        );

        libmodem::ax25::bitstream_decoder hdlc_decoder;

        audio::PCM16 chunk;
        while (true) {

            // Block indefinitely until a PCM16 chunk is enqueued.
            queue_.wait_dequeue(chunk);

            std::vector<double> norm_samples;
            norm_samples.reserve(chunk.size());
            for (int16_t s : chunk) {
                norm_samples.push_back(static_cast<double>(s) / 32768.0);
            }

            std::vector<uint8_t> bits = demodulator.demodulate(norm_samples);
            auto frames = hdlc_decoder.decode(bits);

            for (auto& ax25_with_fcs : frames) {
                if (ax25_with_fcs.size() <= 2) continue;

                const size_t payload_len = ax25_with_fcs.size() - 2;
                auto expected_crc = libmodem::ax25::compute_crc_using_lut(
                    ax25_with_fcs.begin(),
                    ax25_with_fcs.begin() + payload_len
                );

                if (ax25_with_fcs[payload_len]     != expected_crc[0] ||
                    ax25_with_fcs[payload_len + 1] != expected_crc[1]) {
                    continue;
                }

                kiss::AX25 raw_packet(
                    ax25_with_fcs.begin(),
                    ax25_with_fcs.begin() + payload_len
                );

                frame::Kiss kiss_frame(raw_packet.data(), raw_packet.size());
                kiss::log_frame("RX", kiss_frame, raw_packet);

                if (tncattach::attached_if >= 0) {
                    ssize_t written = write(tncattach::attached_if, raw_packet.data(), raw_packet.size());
                    (void)written;
                }
            }
        }
    }

    // Spawns the background audio reception and demodulation thread.
    inline void run() {
        std::thread mic(run_mic);
        mic.detach();
    }

} // namespace rx

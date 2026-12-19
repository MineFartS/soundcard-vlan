// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>
#include <cmath>

#include "lib/readerwriterqueue/readerwriterqueue.h"
#include "lib/libmodem/bitstream.h"
#include "lib/libmodem/modulator.h"
#include "src/audio/constants.hpp"
#include "src/kiss/types.hpp"

namespace audio {

    using PCM16 = std::vector<int16_t>;

    using Queue = moodycamel::BlockingReaderWriterQueue<PCM16>;

    // Converts an unwrapped AX.25 frame (without FCS) into 16-bit signed PCM Bell 202 AFSK audio.
    inline PCM16 pcm16(kiss::AX25 ax25_bytes) {
        if (ax25_bytes.empty()) return {};

        // 1. Append 2-byte AX.25 CRC-16-CCITT FCS (tncattach KISS frames do not include FCS)
        auto crc = libmodem::ax25::compute_crc_using_lut(ax25_bytes.begin(), ax25_bytes.end());
        ax25_bytes.push_back(crc[0]);
        ax25_bytes.push_back(crc[1]);

        // 2. Build NRZI-encoded HDLC bitstream (flags + LSB bits + bit-stuffing + NRZI)
        std::vector<uint8_t> bitstream = libmodem::ax25::encode_bitstream(
            ax25_bytes,
            PREAMBLE_FLAGS,
            POSTAMBLE_FLAGS
        );

        // 3. Modulate bitstream into 16-bit PCM Bell 202 AFSK audio
        libmodem::dds_afsk_modulator_double_adapter modulator(
            MARK_FREQ_HZ,
            SPACE_FREQ_HZ,
            BAUD_RATE,
            SAMPLE_RATE
        );

        PCM16 pcm;
        pcm.reserve(bitstream.size() * (SAMPLE_RATE / BAUD_RATE + 1));

        for (uint8_t bit : bitstream) {
            auto samples = modulator.modulate_doubles(bit);
            for (double s : samples) {
                double clamped = std::clamp(s, -1.0, 1.0);
                pcm.push_back(static_cast<int16_t>(std::lrint(clamped * 24000.0)));
            }
        }

        return pcm;
    }

} // namespace audio

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/libmodem/bitstream.h"
#include "lib/libmodem/modulator.h"

#include "src/audio/constants.hpp"
#include "src/audio/pcm16.hpp"

namespace ax25 {

    using Raw = std::vector<uint8_t>;

    class Frame : public Raw { public:
        
        template <typename... Args>
        Frame(Args... args) : Raw(args...) {
            // Append 2-byte AX.25 CRC-16-CCITT FCS (tncattach KISS frames do not include FCS)
            auto crc = libmodem::ax25::compute_crc_using_lut(begin(), end());
            push_back(crc[0]);
            push_back(crc[1]);
        }

        // Converts an unwrapped AX.25 frame (without FCS) into 16-bit signed PCM Bell 202 AFSK audio.
        audio::PCM16 pcm16() {
            if (empty()) return {};

            // 2. Build NRZI-encoded HDLC bitstream (flags + LSB bits + bit-stuffing + NRZI)
            std::vector<uint8_t> bitstream = libmodem::ax25::encode_bitstream(
                *this,
                audio::PREAMBLE_FLAGS,
                audio::POSTAMBLE_FLAGS
            );

            // 3. Modulate bitstream into 16-bit PCM Bell 202 AFSK audio
            libmodem::dds_afsk_modulator_double_adapter modulator(
                audio::MARK_FREQ_HZ,
                audio::SPACE_FREQ_HZ,
                audio::BAUD_RATE,
                audio::SAMPLE_RATE
            );

            audio::PCM16 pcm;
            pcm.reserve(bitstream.size() * (audio::SAMPLE_RATE / audio::BAUD_RATE + 1));

            for (uint8_t bit : bitstream) {
                auto samples = modulator.modulate_doubles(bit);
                for (double s : samples) {
                    double clamped = std::clamp(s, -1.0, 1.0);
                    pcm.push_back(static_cast<int16_t>(std::lrint(clamped * 24000.0)));
                }
            }

            return pcm;
        }


    };

}

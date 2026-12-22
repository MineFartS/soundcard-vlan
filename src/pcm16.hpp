// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "lib/readerwriterqueue/readerwriterqueue.h"

#include "lib/libmodem/bitstream.h"
#include "lib/libmodem/demodulator.h"
#include "lib/libmodem/libmodem.hpp"

#include "src/audio/constants.hpp"

namespace ax25 { class Frame; }

namespace pcm16 {

    using Raw = std::vector<int16_t>;
    
    class Frame : public Raw { public:
        
        template <typename... Args>
        Frame(Args... args) : Raw(args...) {
            // NOP
        }

        void add_sample(double sample) {
            double clamped = std::clamp(sample, -1.0, 1.0);
            long scaled = std::lrint(clamped * 24000.0);
            int16_t pcm_val = static_cast<int16_t>(scaled);
            Raw::push_back(pcm_val);
        }

        std::vector<ax25::Frame> ax25() const {
            if (empty()) return {};

            libmodem::sinc_corr_afsk_demodulator demodulator(
                audio::MARK_FREQ_HZ,
                audio::SPACE_FREQ_HZ,
                audio::BAUD_RATE,
                audio::SAMPLE_RATE,
                1.2, /* prefilter_baud */
                2.0, /* filter_sym_lengths */
                0.75, /* sinc_bw */
                2.0, /* sinc_rw */
                0.008, /* dfb_alpha_mark */
                0.005, /* dfb_alpha_space */
                0.05 /* pll_alpha */
            );

            libmodem::ax25::bitstream_state hdlc_state;
            std::vector<ax25::Frame> ax25_frames;
            std::array<uint8_t, 4096> bit_buf{};
            std::vector<uint8_t> ax25_with_fcs;
            ax25_with_fcs.reserve(512);

            for (int16_t s : *this) {

                uint8_t bit = 0;

                if (!demodulator.try_demodulate((static_cast<double>(s) / 32768.0), bit))
                    continue;

                // NRZI-decodes, detects 0x7E flags, unstuffs bits, and packs into bytes
                auto [_, frame_complete] = libmodem::ax25::try_decode_bitstream_bare(
                    bit,
                    hdlc_state,
                    bit_buf.begin(),
                    bit_buf.end(),
                    std::back_inserter(ax25_with_fcs)
                );

                if (frame_complete) {

                    if (!hdlc_state.aborted && ax25_with_fcs.size() > 2) {
                        
                        const size_t payload_len = ax25_with_fcs.size() - 2;

                        auto expected_crc = libmodem::ax25::compute_crc_using_lut(
                            ax25_with_fcs.begin(),
                            ax25_with_fcs.begin() + payload_len
                        );

                        if (ax25_with_fcs[payload_len]     == expected_crc[0] &&
                            ax25_with_fcs[payload_len + 1] == expected_crc[1]
                        ) ax25_frames.emplace_back(
                            ax25_with_fcs.begin(),
                            ax25_with_fcs.begin() + payload_len
                        );

                    }

                    ax25_with_fcs.clear();
                
                }
                
            }

            return ax25_frames;
        }

    
    };

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame>;

} // namespace audio

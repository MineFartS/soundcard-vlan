// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/readerwriterqueue/readerwriterqueue.h"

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
    
    };

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame>;

} // namespace audio

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/libmodem/bitstream.h"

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

    };

}

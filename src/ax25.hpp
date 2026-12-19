// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

namespace ax25 {

    using Raw = std::vector<uint8_t>;

    class Frame : public Raw { public:
        
        template <typename... Args>
        Frame(Args... args) : Raw(args...) {}

    };

}

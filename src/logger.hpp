// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <string_view>
#include <iostream>
#include <cstddef>
#include <iomanip>
#include <sstream>

#include "src/audio/constants.hpp"
#include "src/kiss.hpp"

namespace logger {

    using Raw = std::vector<uint8_t>;

    // Logs a formatted packet summary with KISS/AX.25 byte counts, optional PCM duration, and hex dump.
    inline void frame(
        std::string_view dir,
        const Raw& kiss_frame,
        const Raw& ax25_frame,
        size_t pcm_samples = 0
    ) {
        std::ostringstream oss;
        oss << "[" << dir << "] KISS=" << kiss_frame.size() << "B"
            << " | AX25=" << ax25_frame.size() << "B";

        if (pcm_samples > 0) {
            const double duration_ms =
                (static_cast<double>(pcm_samples) / audio::SAMPLE_RATE) * 1000.0;
            oss << " | PCM=" << pcm_samples << " samples ("
                << std::fixed << std::setprecision(1) << duration_ms << " ms)";
        }

        oss << " | Hex: " << std::hex << std::uppercase << std::setfill('0');
        for (size_t i = 0; i < kiss_frame.size(); ++i) {
            oss << std::setw(2) << static_cast<int>(kiss_frame.data()[i]) << ' ';
        }

        std::cout << oss.str() << "\n\n" << std::flush;
    }

} // namespace kiss

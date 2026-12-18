// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

namespace audio {

    inline constexpr double MARK_FREQ_HZ    = 1200.0;
    inline constexpr double SPACE_FREQ_HZ   = 2200.0;
    inline constexpr int    BAUD_RATE       = 1200;
    inline constexpr int    SAMPLE_RATE     = 48000;
    inline constexpr int    PREAMBLE_FLAGS  = 38;
    inline constexpr int    POSTAMBLE_FLAGS = 2;

} // namespace audio

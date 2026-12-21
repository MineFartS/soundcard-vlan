// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/readerwriterqueue/readerwriterqueue.h"

namespace audio {

    using PCM16 = std::vector<int16_t>;

    using Queue = moodycamel::BlockingReaderWriterQueue<PCM16>;

} // namespace audio

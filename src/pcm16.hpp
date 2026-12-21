// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/readerwriterqueue/readerwriterqueue.h"

namespace pcm16 {

    using Frame = std::vector<int16_t>;

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame>;

} // namespace audio

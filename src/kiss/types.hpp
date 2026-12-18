// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>

#include "lib/readerwriterqueue/readerwriterqueue.h"

namespace kiss {

    struct Frame;
    using Queue = moodycamel::BlockingReaderWriterQueue<Frame*>;

    using AX25 = std::vector<uint8_t>;

}

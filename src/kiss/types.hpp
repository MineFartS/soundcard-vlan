// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <vector>
#include <memory>

#include "lib/readerwriterqueue/readerwriterqueue.h"

namespace kiss {

    struct Frame;
    using Frame_ptr = std::unique_ptr<Frame>;

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame_ptr>;

    using AX25 = std::vector<uint8_t>;

}

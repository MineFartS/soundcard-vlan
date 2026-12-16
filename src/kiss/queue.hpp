// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include "lib/readerwriterqueue/readerwriterqueue.h"

namespace kiss {

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame>;

}

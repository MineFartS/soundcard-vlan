// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include "src/hdlc/shim.hpp"

extern "C" {
    #include "lib/direwolf/hdlc_send.h"
}

namespace hdlc {

    void init() {
        ::init_direwolf_audio();
    }

    void send(const uint8_t* data, size_t len) {
        if (!data || len == 0) return;

        auto* ptr = const_cast<unsigned char*>(data);
        int size  = static_cast<int>(len);

        hdlc_send_flags(0, 40, 0, nullptr);    // ~260ms preamble flags
        hdlc_send_frame(0, ptr, size, 0);      // Payload + CRC + bit-stuffing
        hdlc_send_flags(0, 5, 1, nullptr);     // Postamble flags + flush audio
    }

}

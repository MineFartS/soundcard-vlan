// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <thread>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/audio/card.hpp"
#include "src/logger.hpp"

namespace rx {

    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wunused-result"

    // Demodulates incoming PCM16 audio into HDLC bits, verifies AX.25 CRC, and writes to TAP.
    inline void run_mic() {

        while (true) {

            // Block indefinitely until a PCM16 chunk is enqueued.
            pcm16::Frame chunk = audio::listen();

            for (auto& raw_packet : chunk.ax25()) {

                logger::frame("RX", raw_packet, raw_packet);

                if (tncattach::attached_if >= 0) {
                    (void)write(
                        tncattach::attached_if,
                        raw_packet.data(),
                        raw_packet.size()
                    );
                }
                
            }
        }
    }

    #pragma GCC diagnostic pop

    std::thread _thread;

    inline void start() {
        _thread = std::thread(run_mic);
    }

    inline void join() {
        _thread.join();
    }

} // namespace rx

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/audio/card.hpp"
#include "src/frame/kiss.hpp"
#include "src/logger.hpp"
#include "src/pcm16.hpp"

namespace rx {

    // Demodulates incoming PCM16 audio into HDLC bits, verifies AX.25 CRC, and writes to TAP.
    inline void run_mic() {

        while (true) {

            // Block indefinitely until a PCM16 chunk is enqueued.
            pcm16::Frame chunk = audio::listen();

            for (auto& raw_packet : chunk.ax25()) {

                frame::Kiss kiss_frame(raw_packet.data(), raw_packet.size());
                logger::frame("RX", kiss_frame, raw_packet);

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

    // Spawns the background audio reception and demodulation thread.
    inline void run() {
        std::thread mic(run_mic);
        mic.detach();
    }

} // namespace rx

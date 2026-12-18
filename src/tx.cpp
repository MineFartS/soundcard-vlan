// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <utility>
#include <memory>
#include <thread>
#include <string>
#include <iostream>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/kiss/frame.hpp"
#include "src/kiss/types.hpp"

namespace tx {

    std::string device;

    kiss::Queue _queue(64);

    // Continuously waits for KISS frames and passes them to the modem transmitter.
    void run_spk() {
        kiss::Frame_ptr frame;
        while (true) {

            // Block indefinitely until a KissFrame is enqueued.
            _queue.wait_dequeue(frame);

            // TODO: Modulate `kiss_bytes` into float audio samples
            
            const uint8_t* kiss_bytes = frame->data();
            for (size_t i = 0; i < frame->size(); ++i) {
                std::cout << kiss_bytes[i];
            }

        }
    }

    // Blocking loop that reads outgoing packets from TUN and moves KissFrames into the queue.
    void run_tap() {
        uint8_t buf[2048];
        while (true) {
 
            // Read a raw frame from the virtual TAP interface; exit on EOF/error or skip undersized packets.
            ssize_t n = read(tncattach::attached_if, buf, sizeof(buf));
            if (n <= 0) break;
            if (n < 24) continue;
            
            // Construct and move the KissFrame into the lock-free queue.
            kiss::Frame_ptr frame = std::make_unique<kiss::Frame>(buf, static_cast<size_t>(n));
            _queue.enqueue(std::move(frame));

        }
    }

    // Spawns the background audio transmission thread listening on the provided pipe file descriptor.
    void run() {
        using std::thread;
        thread spk = std::thread(run_spk);
        thread tap = std::thread(run_tap);
        spk.join();
        tap.join();
    }
    
}

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <thread>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/kiss/frame.hpp"
#include "src/kiss/queue.hpp"

namespace audio {
namespace tx {

    kiss::Queue _queue(64);

    // Background worker thread dedicated to reading KISS frames and driving modem transmission.
    static std::thread _spk_thread;
    static std::thread _tap_thread;

    // Handles outgoing KISS-framed bytes from the virtual network interface.
    // Currently runs in loopback mode by feeding bytes straight back into the demodulator.
    void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
        // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
        for (size_t i = 0; i < len; ++i) {
            net::iface::on_demodulated_byte(kiss_bytes[i]);
        }
    }

    // Continuously waits for KISS frames and passes them to the modem transmitter.
    void run_spk() {
        kiss::Frame frame;
        while (true) {

            // Block indefinitely until a KissFrame is enqueued.
            _queue.wait_dequeue(frame);

            modem_transmit_bytes(frame.data(), frame.size());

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
            _queue.enqueue(kiss::Frame(buf, static_cast<size_t>(n)));

        }
    }

    // Spawns the background audio transmission thread listening on the provided pipe file descriptor.
    void run() {
        _spk_thread = std::thread(run_spk);
        _tap_thread = std::thread(run_tap);
        _spk_thread.join();
        _tap_thread.join();
    }
    
}}

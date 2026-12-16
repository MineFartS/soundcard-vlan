// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <thread>
#include <unistd.h>

#include "src/kiss/frame.hpp"

namespace audio {
namespace tx {

    // Background worker thread dedicated to reading KISS frames and driving modem transmission.
    static std::thread _thread;

    // Handles outgoing KISS-framed bytes from the virtual network interface.
    // Currently runs in loopback mode by feeding bytes straight back into the demodulator.
    void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
        // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
        for (size_t i = 0; i < len; ++i) {
            net::iface::on_demodulated_byte(kiss_bytes[i]);
        }
    }

    // Continuously waits for KISS frames and passes them to the modem transmitter.
    void run() {
        kiss::Frame frame;
        while (true) {

            // Block indefinitely until a KissFrame is enqueued.
            net::iface::tx_queue.wait_dequeue(frame);

            // An empty frame acts as the shutdown signal from stop().
            if (frame.empty()) break;

            modem_transmit_bytes(frame.data(), frame.size());

        }
    }

    // Spawns the background audio transmission thread listening on the provided pipe file descriptor.
    void start() {
        _thread = std::thread(run);
    }

    // Waits for the transmission worker thread to finish
    void join() {
        if (_thread.joinable())
            _thread.join();
    }

    // Waits for the transmission worker thread to finish execution before shutting down.
    void stop() {
        // Push an empty sentinel frame to unblock wait_dequeue() immediately.
        net::iface::tx_queue.enqueue(kiss::Frame{});
        join();
    }
    
}}

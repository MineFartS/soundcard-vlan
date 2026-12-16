// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <thread>
#include <unistd.h>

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

    // Continuously reads KISS-encoded bytes from the IPC pipe and passes them to the modem transmitter.
    void run(int kiss_read_fd) {
        uint8_t kiss_out_buf[4096];
        while (true) {
            // Block until KISS data arrives from the network thread; exit loop if the pipe closes or errors.
            ssize_t n = read(kiss_read_fd, kiss_out_buf, sizeof(kiss_out_buf));
            if (n <= 0) break;

            // Forward the raw KISS byte buffer to the audio modulation / transmission handler.
            modem_transmit_bytes(kiss_out_buf, static_cast<size_t>(n));
        }
    }

    // Spawns the background audio transmission thread listening on the provided pipe file descriptor.
    void start(int kiss_read_fd) {
        _thread = std::thread(run, kiss_read_fd);
    }

    // Waits for the transmission worker thread to finish execution before shutting down.
    void stop() {
        if (_thread.joinable())
            _thread.join();
    }
    
}}

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <unistd.h>

// Hooks implemented in main.cpp / modem
extern std::atomic<bool> running;
void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len);

namespace audio {
namespace tx {

    static std::thread _thread;

    void run(int kiss_read_fd) {
        uint8_t kiss_out_buf[4096];
        while (running) {
            ssize_t n = read(kiss_read_fd, kiss_out_buf, sizeof(kiss_out_buf));
            if (n <= 0) break;
            modem_transmit_bytes(kiss_out_buf, static_cast<size_t>(n));
        }
    }

    void start(int kiss_read_fd) {
        _thread = std::thread(run, kiss_read_fd);
    }

    void stop() {
        if (_thread.joinable())
            _thread.join();
    }
    
}}


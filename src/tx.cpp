// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <utility>
#include <memory>
#include <thread>
#include <string>
#include <chrono>
#include <iostream>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/audio/card.hpp"
#include "src/audio/pcm16.hpp"
#include "src/kiss/frame.hpp"
#include "src/kiss/types.hpp"

namespace tx {

    using namespace std::chrono_literals;

    std::string device;

    kiss::Queue _queue(64);

    // Continuously waits for KISS frames and passes them to the modem transmitter.
    void run_spk() {
        kiss::Frame_ptr frame;
        while (true) {

            // Block indefinitely until a KissFrame is enqueued.
            _queue.wait_dequeue(frame);

            // Log the byte count and hex dump of the outgoing KISS-encoded frame.
            std::cout << "TX (" << frame->size() << " bytes): ";
            for (size_t i = 0; i < frame->size(); ++i) {
                std::printf("%02X ", frame->data()[i]);
            }
            std::cout << "\n" << std::flush;

            // Strip KISS framing (FEND/FESC/command byte) to extract the raw AX.25 payload.
            kiss::AX25 _ax25 = frame->ax25();

            // Append CRC-16 FCS, bit-stuff into an HDLC bitstream, and modulate into 1200/2200 Hz AFSK PCM samples.
            audio::PCM16 _pcm16 = audio::pcm16(_ax25);

            // Stream the modulated audio samples to the soundcard and block until playback finishes.
            audio::play(_pcm16);

        }
    }

    // Blocking loop that reads outgoing packets from TUN and moves KissFrames into the queue.
    void run_tap() {
        uint8_t buf[2048];
        while (true) {
 
            // Read a raw frame from the virtual TAP interface; exit on EOF/error.
            ssize_t n = read(tncattach::attached_if, buf, sizeof(buf));
            if (n <= 0) break;
            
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

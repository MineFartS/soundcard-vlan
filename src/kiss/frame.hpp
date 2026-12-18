// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"
#include "src/kiss/types.hpp"

extern "C" {
    #include "lib/direwolf/kiss_frame.h"
}

namespace kiss {
class Frame { public:

    std::vector<uint8_t> buffer_;

    // Default constructor creates an empty frame.
    Frame() = default;

    // Encodes raw packet bytes into a KISS-escaped frame upon construction.
    Frame(uint8_t* raw_data, size_t len) {

        // Create an anonymous in-memory file descriptor (Linux 3.17+).
        int mem_fd = memfd_create("kiss_frame", MFD_CLOEXEC);
        if (mem_fd < 0) return;

        // Force tncattach's encoder to write the KISS-framed bytes into our RAM buffer.
        tncattach::kiss_write_frame(mem_fd, raw_data, len);

        // Query the written byte count, rewind to start, and read the bytes into our vector.
        off_t frame_size = lseek(mem_fd, 0, SEEK_END);
        if (frame_size > 0) {
            buffer_.resize(static_cast<size_t>(frame_size));
            lseek(mem_fd, 0, SEEK_SET);
            ssize_t r = ::read(mem_fd, buffer_.data(), buffer_.size());
            if (r < 0) buffer_.clear();
        }

        // Close the temporary memfd to free the RAM immediately.
        close(mem_fd);

    }

    // Returns a pointer to the encoded KISS frame bytes.
    const uint8_t* data() const {
        return buffer_.data();
    }

    // Returns the total byte length of the encoded KISS frame.
    size_t size() const {
        return buffer_.size();
    }

    // Returns true if no frame data is currently stored.
    bool empty() const {
        return buffer_.empty();
    }

    AX25 ax25() const {
        if (size() < 3) return {}; // Need at least FEND + cmd + FEND

        AX25 out(size()); // Dire Wolf guarantees output <= input length
        
        // kiss_unwrap strips FENDs and unescapes FESC, returning byte count
        int unwrapped_len = kiss_unwrap(
            const_cast<unsigned char*>(data()), 
            static_cast<int>(size()), 
            out.data()
        );

        // Must have at least 1 command byte + AX.25 data, and command must be Data (0x00)
        if (unwrapped_len <= 1 || (out[0] & 0x0F) != 0x00) {
            return {};
        }

        // Drop the leading KISS command byte (out[0]) and trim to actual AX.25 length
        return AX25(out.begin() + 1, out.begin() + unwrapped_len);
    }
    
};
}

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
    
};
}

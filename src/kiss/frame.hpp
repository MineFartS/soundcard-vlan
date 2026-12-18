// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>

#include "lib/libmodem/formatter.h"
#include "lib/tncattach/tncattach.hpp"
#include "src/kiss/types.hpp"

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

    // Unwraps KISS framing and returns the raw AX.25 frame bytes (without FCS).
    AX25 ax25() const {
        libmodem::kiss::decoder decoder;
        if (!decoder.decode(buffer_.begin(), buffer_.end())) {
            return {};
        }

        for (const auto& f : decoder.frames()) {
            // Lower nibble 0x00 = Data Frame (ignores port nibble in upper 4 bits)
            if ((f.command_byte & 0x0F) == static_cast<uint8_t>(libmodem::kiss::command::data_frame)) {
                return AX25(f.data.begin(), f.data.end());
            }
        }
        return {};
    }
    
};
}

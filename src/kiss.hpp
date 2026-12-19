// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

#include "lib/libmodem/libmodem.hpp"
#include "src/ax25.hpp"

namespace kiss {

    class Frame { public:

        std::vector<uint8_t> buffer_;

        // Default constructor creates an empty frame.
        Frame() = default;

        // Encodes raw packet bytes into a KISS-escaped frame upon construction.
        Frame(const uint8_t* raw_data, size_t len) {
            if (!raw_data || len == 0) return;

            // Reserve worst-case size (every byte escaped + 2 FENDs + 1 command byte)
            buffer_.reserve(len * 2 + 3);

            libmodem::kiss::encode(
                static_cast<uint8_t>(libmodem::kiss::command::data_frame),
                raw_data,
                raw_data + len,
                std::back_inserter(buffer_)
            );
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
        ax25::Frame ax25() const {
            libmodem::kiss::decoder decoder;
            if (!decoder.decode(buffer_.begin(), buffer_.end())) {
                return {};
            }

            for (const auto& f : decoder.frames()) {
                // Lower nibble 0x00 = Data Frame (ignores port nibble in upper 4 bits)
                if ((f.command_byte & 0x0F) == static_cast<uint8_t>(libmodem::kiss::command::data_frame)) {
                    return ax25::Frame(f.data.begin(), f.data.end());
                }
            }
            return {};
        }
        
    };

    using Frame_ptr = std::unique_ptr<Frame>;

    using Queue = moodycamel::BlockingReaderWriterQueue<Frame_ptr>;

}

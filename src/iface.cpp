// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <stdint.h>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#include <linux/if_tun.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>

#include "lib/tncattach/tncattach.hpp"

#include "src/kiss/frame.hpp"
#include "src/kiss/queue.hpp"

namespace iface_ {

    // Stores the configured IPv4 address and subnet mask for the virtual interface.
    std::string ipaddr;
    std::string netmask;

    // Initializes the virtual TAP network interface.
    bool init() {
        namespace tnc = tncattach;

        // Copy the configured IP address and netmask into tncattach's static C-string buffers.
        strncpy(tnc::ipv4_buf, ipaddr.c_str(), sizeof(tnc::ipv4_buf) - 1);
        strncpy(tnc::netmask_buf, netmask.c_str(), sizeof(tnc::netmask_buf) - 1);

        // Open and configure the kernel TAP device (requires root / CAP_NET_ADMIN privileges).
        tnc::attached_if = tnc::open_tap();
        if (tnc::attached_if < 0) {
            std::cerr << "Failed to open TUN interface (did you run with sudo?)\n";
            return false;
        }

        // Log the active interface network configuration to standard output.
        std::cout << "Interface up at " << ipaddr
                << " (netmask " << netmask << ", MTU " << tnc::mtu << ")\n";
        
        return true;
    }

    // Feeds a single incoming byte from the audio demodulator into the KISS frame reassembler.
    void on_demodulated_byte(uint8_t byte) {
        tncattach::kiss_serial_read(byte);
    }

    // Tears down the virtual network interface and closes both ends of the KISS IPC socket pair.
    void cleanup() {
        tncattach::cleanup();
    }

}

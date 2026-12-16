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
namespace tnc = tncattach;

namespace net {
namespace iface {

    // Stores the configured IPv4 address and subnet mask for the virtual interface.
    std::string ipaddr;
    std::string netmask;

    // Bidirectional UNIX socket pair used to pass KISS-framed data between network and audio threads.
    int kiss_pipe[2] = {-1, -1};

    // Initializes the KISS IPC pipe and brings up the virtual TAP network interface.
    bool init() {

        // Copy the configured IP address and netmask into tncattach's static C-string buffers.
        strncpy(tnc::ipv4_buf, ipaddr.c_str(), sizeof(tnc::ipv4_buf) - 1);
        strncpy(tnc::netmask_buf, netmask.c_str(), sizeof(tnc::netmask_buf) - 1);

        // Create an unnamed UNIX domain socket pair to act as a serial-like KISS byte stream.
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, kiss_pipe) != 0) {
            perror("socketpair");
            return false;
        }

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

    // Blocking loop that reads outgoing packets from the TAP device and forwards them as KISS frames.
    void run() {
        uint8_t buf[2048];
        while (true) {
            
            // Read a raw frame from the virtual TAP interface; exit on EOF/error or skip undersized packets.
            ssize_t n = read(tnc::attached_if, buf, sizeof(buf));
            if (n <= 0) break;
            if (n < 24) continue;

            // Inspect the IP version nibble (offset past the 4-byte TUN/TAP header) and drop IPv6 traffic.
            uint8_t ip_version = (buf[4] >> 4) & 0x0F;
            if (ip_version == 6) continue;

            // Encapsulate the IPv4 frame into KISS format and write it into the IPC pipe for transmission.
            tnc::kiss_write_frame(kiss_pipe[0], buf, n);

        }
    }

    // Feeds a single incoming byte from the audio demodulator into the KISS frame reassembler.
    void on_demodulated_byte(uint8_t byte) {
        tnc::kiss_serial_read(byte);
    }

    // Tears down the virtual network interface and closes both ends of the KISS IPC socket pair.
    void cleanup() {
        tnc::cleanup();
        if (kiss_pipe[0] >= 0) { close(kiss_pipe[0]); kiss_pipe[0] = -1; }
        if (kiss_pipe[1] >= 0) { close(kiss_pipe[1]); kiss_pipe[1] = -1; }
    }

}}

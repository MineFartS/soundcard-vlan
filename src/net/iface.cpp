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

    std::string ipaddr;
    std::string netmask;

    int kiss_pipe[2] = {-1, -1};

    bool init() {

        strncpy(tnc::ipv4_buf, ipaddr.c_str(), sizeof(tnc::ipv4_buf) - 1);
        strncpy(tnc::netmask_buf, netmask.c_str(), sizeof(tnc::netmask_buf) - 1);

        if (socketpair(AF_UNIX, SOCK_STREAM, 0, kiss_pipe) != 0) {
            perror("socketpair");
            return false;
        }

        tnc::attached_if = tnc::open_tap();
        if (tnc::attached_if < 0) {
            std::cerr << "Failed to open TUN interface (did you run with sudo?)\n";
            return false;
        }

        std::cout << "Interface up at " << ipaddr
                << " (netmask " << netmask << ", MTU " << tnc::mtu << ")\n";
        
        return true;
    }

    int read_input(uint8_t* buf, size_t len) {
        ssize_t n = read(tnc::attached_if, buf, len);
        return static_cast<int>(n);        
    }

    void write_output(uint8_t* buf, size_t len) {
        tnc::kiss_write_frame(kiss_pipe[0], buf, len);
    }

    void run() {
        uint8_t buf[2048];
        while (running) {
            
            int n = read_input(buf, sizeof(buf));
            if (n <= 0) break;
            if (n < 24) continue;

            uint8_t ip_version = (buf[4] >> 4) & 0x0F;
            if (ip_version == 6) continue;

            write_output(buf, n);

        }
    }

    void on_demodulated_byte(uint8_t byte) {
        tnc::kiss_serial_read(byte);
    }

    void cleanup() {
        tnc::cleanup();
        if (kiss_pipe[0] >= 0) { close(kiss_pipe[0]); kiss_pipe[0] = -1; }
        if (kiss_pipe[1] >= 0) { close(kiss_pipe[1]); kiss_pipe[1] = -1; }
    }

}}

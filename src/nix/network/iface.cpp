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

#include "src/base/network/iface.hpp"

#include "src/nix/network/tncattach.cpp"
#include "src/nix/audio/tx.cpp"

class Iface : public _Iface { public:
    using _Iface::_Iface;

    int kiss_pipe[2] = {-1, -1};

    bool init() override {

        strncpy(ipv4_buf, ipaddr.c_str(), sizeof(ipv4_buf) - 1);
        strncpy(netmask_buf, netmask.c_str(), sizeof(netmask_buf) - 1);

        if (socketpair(AF_UNIX, SOCK_STREAM, 0, kiss_pipe) != 0) {
            perror("socketpair");
            return false;
        }

        attached_if = open_tap();
        if (attached_if < 0) {
            std::cerr << "Failed to open TUN interface (did you run with sudo?)\n";
            this->cleanup();
            return false;
        }

        std::cout << "Interface up at " << ipaddr
                << " (netmask " << netmask << ", MTU " << mtu << ")\n";
        
        return true;
    }

    int read_input(uint8_t* buf, size_t len) override {
        ssize_t n = read(attached_if, buf, len);
        return static_cast<int>(n);        
    }

    void write_output(uint8_t* buf, size_t len) override {
        kiss_write_frame(kiss_pipe[0], buf, len);
    }

    void on_demodulated_byte(uint8_t byte) override {
        kiss_serial_read(byte);
    }

    void cleanup() override {
        if (attached_if >= 0) { close_tap(attached_if); attached_if = -1; }
        if (kiss_pipe[0] >= 0) { close(kiss_pipe[0]); kiss_pipe[0] = -1; }
        if (kiss_pipe[1] >= 0) { close(kiss_pipe[1]); kiss_pipe[1] = -1; }
    }

};

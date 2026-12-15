// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <stdint.h>
#include <atomic>
#include <string>

// Implemented in main.cpp
extern std::atomic<bool> running;

class _Iface { public:

    virtual ~_Iface() = default;

    int mtu = 576;

    std::string ipaddr;
    std::string netmask;

    _Iface(
        std::string ipaddr,
        std::string netmask
    ) {
        this->ipaddr = ipaddr;
        this->netmask = netmask;
    }

    virtual int read_input(uint8_t* buf, size_t len) = 0;

    virtual void write_output(uint8_t* buf, size_t len) = 0;

    virtual bool init() = 0;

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

    virtual void cleanup() = 0;

    virtual void on_demodulated_byte(uint8_t byte) = 0;

};

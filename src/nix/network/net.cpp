// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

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

#include "src/nix/network/tncattach.cpp"
#include "src/nix/audio/tx.cpp"

// Hooks implemented in main.cpp
extern std::atomic<bool> running;
void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len);

extern inline void net_cleanup();

namespace network {
    using std::string;

    static int kiss_pipe[2] = {-1, -1};

    bool init(
        const string& ip_arg,
        const string& mask_arg,
        int mtu_val
    ) {
        strncpy(ipv4_buf, ip_arg.c_str(), sizeof(ipv4_buf) - 1);
        strncpy(netmask_buf, mask_arg.c_str(), sizeof(netmask_buf) - 1);
        mtu = mtu_val;

        if (socketpair(AF_UNIX, SOCK_STREAM, 0, kiss_pipe) != 0) {
            perror("socketpair");
            return false;
        }

        attached_if = open_tap();
        if (attached_if < 0) {
            std::cerr << "Failed to open TUN interface (did you run with sudo?)\n";
            net_cleanup();
            return false;
        }

        std::cout << "Interface " << if_name << " up at " << ipv4_addr
                << " (netmask " << netmask << ", MTU " << mtu << ")\n";
        
        return true;
    }

    void run() {
        uint8_t tun_rx_buf[2048];
        while (running) {
            ssize_t n = read(attached_if, tun_rx_buf, sizeof(tun_rx_buf));
            if (n <= 0) break;

            if (n < 24) continue;
            uint8_t ip_version = (tun_rx_buf[4] >> 4) & 0x0F;
            if (noipv6 && ip_version == 6) continue;

            kiss_write_frame(kiss_pipe[0], tun_rx_buf, static_cast<int>(n));
        }
    }

    void on_demodulated_byte(uint8_t byte) {
        kiss_serial_read(byte);
    }

    void stop() {
        if (attached_if >= 0) { close_tap(attached_if); attached_if = -1; }
        if (kiss_pipe[0] >= 0) { close(kiss_pipe[0]); kiss_pipe[0] = -1; }
        if (kiss_pipe[1] >= 0) { close(kiss_pipe[1]); kiss_pipe[1] = -1; }
    }

}

extern "C" void cleanup(void) {
    net_cleanup();
}


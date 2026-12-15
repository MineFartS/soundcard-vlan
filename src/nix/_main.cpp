// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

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

extern "C" {
    #include "lib/tncattach/Constants.h"
    #include "lib/tncattach/TAP.c"
    #include "lib/tncattach/KISS.c"
}

// Globals required by unmodified TAP.c and KISS.c
bool verbose = true;
bool daemonize = false;
bool noipv6 = true;
bool set_ipv4 = true;
bool set_ipv6 = false;
bool set_linklocal = false;
bool set_netmask = true;
bool noup = false;

int mtu = 576;
int device_type = IF_TUN;
int attached_if = -1;

char if_name[IFNAMSIZ] = {0};
char ipv4_buf[64] = {0};
char netmask_buf[64] = {0};
char ipv6_buf[64] = {0};

char* ipv4_addr = ipv4_buf;
char* netmask = netmask_buf;
char* ipv6_addr = ipv6_buf;
long ipv6_prefixLen = 64;

// Hooks implemented in main.cpp
extern std::atomic<bool> running;
void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len);

static int kiss_pipe[2] = {-1, -1};
static std::thread audio_tx_thread;

extern void net_cleanup() {
    running = false;
    if (attached_if >= 0) { close_tap(attached_if); attached_if = -1; }
    if (kiss_pipe[0] >= 0) { close(kiss_pipe[0]); kiss_pipe[0] = -1; }
    if (kiss_pipe[1] >= 0) { close(kiss_pipe[1]); kiss_pipe[1] = -1; }
    if (audio_tx_thread.joinable()) audio_tx_thread.join();
}

extern bool net_init(const std::string& ip_arg, const std::string& mask_arg, int mtu_val) {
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

inline void net_run_loop() {
    audio_tx_thread = std::thread([]() {
        uint8_t kiss_out_buf[4096];
        while (running) {
            ssize_t n = read(kiss_pipe[1], kiss_out_buf, sizeof(kiss_out_buf));
            if (n <= 0) break;
            modem_transmit_bytes(kiss_out_buf, static_cast<size_t>(n));
        }
    });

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

extern "C" void cleanup(void) {
    net_cleanup();
}

inline void on_demodulated_byte(uint8_t byte) {
    kiss_serial_read(byte);
}

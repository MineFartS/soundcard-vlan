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

#include "src/base/network/iface.hpp"

#include "src/win/network/tncattach.cpp"
#include "src/win/audio/tx.cpp"

class Iface : public _Iface { public:
    using _Iface::_Iface;

    SOCKET kiss_pipe[2] = {INVALID_SOCKET, INVALID_SOCKET};

    // Windows replacement for POSIX socketpair(AF_UNIX, SOCK_STREAM, 0, sv)
    static bool create_win_socketpair(SOCKET sv[2]) {
        
        SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listener == INVALID_SOCKET) return false;

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0; // Let OS pick an ephemeral port

        if (bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
            listen(listener, 1) == SOCKET_ERROR) {
            closesocket(listener);
            return false;
        }

        int addr_len = sizeof(addr);
        getsockname(listener, reinterpret_cast<sockaddr*>(&addr), &addr_len);

        sv[0] = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sv[0] == INVALID_SOCKET) {
            closesocket(listener);
            return false;
        }

        if (connect(sv[0], reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
            closesocket(sv[0]);
            closesocket(listener);
            return false;
        }

        sv[1] = accept(listener, nullptr, nullptr);
        closesocket(listener);

        if (sv[1] == INVALID_SOCKET) {
            closesocket(sv[0]);
            return false;
        }

        // Disable Nagle's algorithm for low-latency KISS framing
        int flag = 1;
        setsockopt(sv[0], IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&flag), sizeof(flag));
        setsockopt(sv[1], IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&flag), sizeof(flag));

        return true;
    }

    bool init() override {
        WSADATA wsa_data;
        if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
            std::cerr << "WSAStartup failed\n";
            return false;
        }

        strncpy_s(ipv4_buf, sizeof(ipv4_buf), ipaddr.c_str(), _TRUNCATE);
        strncpy_s(netmask_buf, sizeof(netmask_buf), netmask.c_str(), _TRUNCATE);

        if (!create_win_socketpair(kiss_pipe)) {
            std::cerr << "Failed to create loopback socketpair: " << WSAGetLastError() << "\n";
            WSACleanup();
            return false;
        }

        attached_if = open_tap();
        if (attached_if < 0) {
            std::cerr << "Failed to open TUN interface (did you run as Administrator?)\n";
            return false;
        }

        std::cout << "Interface " << if_name << " up at " << ipv4_addr
                  << " (netmask " << netmask << ", MTU " << mtu << ")\n";

        return true;
    }

    int read_input(uint8_t* buf, size_t len) override {
        while (true) {
            DWORD packet_size = 0;
            BYTE* packet = WintunReceivePacket(wintun_session, &packet_size);

            if (packet) {
                if (packet_size > len) {
                    // Buffer too small; drop packet or handle error
                    WintunReleaseReceivePacket(wintun_session, packet);
                    return -1; 
                }
                std::memcpy(buf, packet, packet_size);
                WintunReleaseReceivePacket(wintun_session, packet);
                return static_cast<int>(packet_size);
            }

            return -1;
        }
    }

    void write_output(uint8_t* buf, size_t len) override {
        BYTE* packet = WintunAllocateSendPacket(wintun_session, static_cast<DWORD>(len));
        if (!packet) return;

        std::memcpy(packet, buf, len);
        WintunSendPacket(wintun_session, packet);
    }

    void on_demodulated_byte(uint8_t byte) {
        // Note: Ensure kiss_serial_read in KISS.c calls write_tap() instead of POSIX write(attached_if, ...)
        kiss_serial_read(byte);
    }

    void cleanup() override {
        if (attached_if >= 0) {
            close_tap(attached_if);
            attached_if = -1;
        }
        if (kiss_pipe[0] != INVALID_SOCKET) {
            closesocket(kiss_pipe[0]);
            kiss_pipe[0] = INVALID_SOCKET;
        }
        if (kiss_pipe[1] != INVALID_SOCKET) {
            closesocket(kiss_pipe[1]);
            kiss_pipe[1] = INVALID_SOCKET;
        }
        WSACleanup();
    }
    
};

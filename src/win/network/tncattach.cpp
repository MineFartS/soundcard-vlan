// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdbool.h>
#include <stdint.h>
#include <cstdio>

#define IFNAMSIZ 16

extern "C" {
    #include "lib/tncattach/Constants.h"
    #include "lib/tncattach/KISS.c"
}
#include "src/win/network/wintun.cpp"

// Globals required by unmodified KISS.c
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

char if_name[IFNAMSIZ] = "soundcard0";
char ipv4_buf[64] = {0};
char netmask_buf[64] = {0};
char ipv6_buf[64] = {0};

char* ipv4_addr = ipv4_buf;
char* netmask = netmask_buf;
char* ipv6_addr = ipv6_buf;
long ipv6_prefixLen = 64;

static HANDLE read_wait_event = nullptr;

int open_tap() {

    // Create or open the adapter
    wintun_adapter = WintunCreateAdapter(L"MyTunnel", L"Wintun", nullptr);
    if (!wintun_adapter)
        return -1;

    // Start a session with a 4MB ring buffer (must be a power of 2, 128KB to 64MB)
    wintun_session = WintunStartSession(wintun_adapter, 0x400000);
    if (!wintun_session) {
        WintunCloseAdapter(wintun_adapter);
        wintun_adapter = nullptr;
        return -1;
    }

    read_wait_event = WintunGetReadWaitEvent(wintun_session);
    attached_if = 1;
    return attached_if;
}

int read_tap(uint8_t* buf, size_t len) {
    if (!wintun_session) return -1;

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

        if (GetLastError() == ERROR_NO_MORE_ITEMS) {
            // Wait until a packet arrives (emulates blocking ReadFile)
            WaitForSingleObject(read_wait_event, INFINITE);
        } else {
            return -1; // Session ended or fatal error
        }
    }
}

int write_tap(const uint8_t* buf, size_t len) {
    if (!wintun_session) return -1;

    BYTE* packet = WintunAllocateSendPacket(wintun_session, static_cast<DWORD>(len));
    if (!packet)
        return -1; // Ring buffer full or invalid size

    std::memcpy(packet, buf, len);
    WintunSendPacket(wintun_session, packet);
    return static_cast<int>(len);
}

void close_tap(int /*fd*/) {
    if (wintun_session) {
        WintunEndSession(wintun_session);
        wintun_session = nullptr;
    }
    if (wintun_adapter) {
        WintunCloseAdapter(wintun_adapter);
        wintun_adapter = nullptr;
    }
    if (wintun_dll) {
        FreeLibrary(wintun_dll);
        wintun_dll = nullptr;
    }
}


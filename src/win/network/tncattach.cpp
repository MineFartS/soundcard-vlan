// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdbool.h>
#include <stdint.h>
#include <cstdio>

#define IFNAMSIZ 16

extern "C" {
    #include "lib/tncattach/tncattach.c"
}
#include "src/win/network/wintun.cpp"

char if_name[IFNAMSIZ] = "soundcard0";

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


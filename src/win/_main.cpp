// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <random>

#include "lib/wintun/wintun.h"

// Hooks implemented in main.cpp
extern std::atomic<bool> running;
void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len);
void on_demodulated_byte(uint8_t byte);

static WINTUN_CREATE_ADAPTER_FUNC* WintunCreateAdapter = nullptr;
static WINTUN_CLOSE_ADAPTER_FUNC* WintunCloseAdapter = nullptr;
static WINTUN_GET_ADAPTER_LUID_FUNC* WintunGetAdapterLUID = nullptr;
static WINTUN_START_SESSION_FUNC* WintunStartSession = nullptr;
static WINTUN_END_SESSION_FUNC* WintunEndSession = nullptr;
static WINTUN_GET_READ_WAIT_EVENT_FUNC* WintunGetReadWaitEvent = nullptr;
static WINTUN_RECEIVE_PACKET_FUNC* WintunReceivePacket = nullptr;
static WINTUN_RELEASE_RECEIVE_PACKET_FUNC* WintunReleaseReceivePacket = nullptr;
static WINTUN_ALLOCATE_SEND_PACKET_FUNC* WintunAllocateSendPacket = nullptr;
static WINTUN_SEND_PACKET_FUNC* WintunSendPacket = nullptr;

static HMODULE wintun_dll = nullptr;
static WINTUN_ADAPTER_HANDLE wintun_adapter = nullptr;
static WINTUN_SESSION_HANDLE wintun_session = nullptr;

constexpr uint8_t FEND  = 0xC0;
constexpr uint8_t FESC  = 0xDB;
constexpr uint8_t TFEND = 0xDC;
constexpr uint8_t TFESC = 0xDD;
constexpr uint8_t CMD_DATA = 0x00;

inline uint8_t netmask_to_prefix(const std::string& mask_str) {
    struct in_addr mask_addr {};
    if (inet_pton(AF_INET, mask_str.c_str(), &mask_addr) != 1) return 24;
    uint32_t m = ntohl(mask_addr.s_addr);
    uint8_t prefix = 0;
    while (m & 0x80000000) {
        prefix++;
        m <<= 1;
    }
    return prefix;
}

template <typename T>
inline void load_proc(HMODULE mod, const char* name, T& out_fn) {
    out_fn = reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(mod, name)));
    if (!out_fn) 
        std::cerr << "Missing export: " << name << "\n";
}

inline bool load_wintun() {
    using namespace std;

    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));

    HGLOBAL res_data = LoadResource(nullptr, res);
    DWORD res_size = SizeofResource(nullptr, res);
    const void* raw_bytes = LockResource(res_data);

    wchar_t temp_dir[MAX_PATH];
    GetTempPathW(MAX_PATH, temp_dir);

    wstringstream ss;
    ss << temp_dir << hex << setw(8) << setfill(L'0') << random_device{}() << L".dll";
    wstring dll_path = ss.str();

    HANDLE file = CreateFileW(
        dll_path.c_str(), 
        GENERIC_WRITE, FILE_SHARE_READ, nullptr,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr
    );

    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(file, raw_bytes, res_size, &written, nullptr);
        CloseHandle(file);
    }

    wintun_dll = LoadLibraryW(dll_path.c_str());
    if (!wintun_dll) {
        cerr << "Failed to load wintun.dll (err=" << GetLastError() << ")\n";
        return false;
    }

    load_proc(wintun_dll, "WintunCreateAdapter", WintunCreateAdapter);
    load_proc(wintun_dll, "WintunCloseAdapter", WintunCloseAdapter);
    load_proc(wintun_dll, "WintunGetAdapterLUID", WintunGetAdapterLUID);
    load_proc(wintun_dll, "WintunStartSession", WintunStartSession);
    load_proc(wintun_dll, "WintunEndSession", WintunEndSession);
    load_proc(wintun_dll, "WintunGetReadWaitEvent", WintunGetReadWaitEvent);
    load_proc(wintun_dll, "WintunReceivePacket", WintunReceivePacket);
    load_proc(wintun_dll, "WintunReleaseReceivePacket", WintunReleaseReceivePacket);
    load_proc(wintun_dll, "WintunAllocateSendPacket", WintunAllocateSendPacket);
    load_proc(wintun_dll, "WintunSendPacket", WintunSendPacket);

    return true;
}

inline bool configure_ip(NET_LUID luid, const std::string& ip_str, const std::string& mask_str, ULONG mtu) {
    MIB_UNICASTIPADDRESS_ROW ip_row;
    InitializeUnicastIpAddressEntry(&ip_row);
    ip_row.InterfaceLuid = luid;
    ip_row.Address.si_family = AF_INET;
    ip_row.OnLinkPrefixLength = netmask_to_prefix(mask_str);
    ip_row.DadState = IpDadStatePreferred;

    if (inet_pton(AF_INET, ip_str.c_str(), &ip_row.Address.Ipv4.sin_addr) != 1) {
        std::cerr << "Invalid IPv4 address: " << ip_str << "\n";
        return false;
    }

    DWORD err = CreateUnicastIpAddressEntry(&ip_row);
    if (err != NO_ERROR && err != ERROR_OBJECT_ALREADY_EXISTS) {
        std::cerr << "Failed to assign IPv4 address (Error " << err << ")\n";
        return false;
    }

    MIB_IPINTERFACE_ROW if_row;
    InitializeIpInterfaceEntry(&if_row);
    if_row.Family = AF_INET;
    if_row.InterfaceLuid = luid;
    if (GetIpInterfaceEntry(&if_row) == NO_ERROR) {
        if_row.NlMtu = mtu;
        if_row.SitePrefixLength = 0;
        SetIpInterfaceEntry(&if_row);
    }
    return true;
}

inline void kiss_encode_and_tx(const uint8_t* pkt, size_t len) {
    std::vector<uint8_t> frame;
    frame.reserve(len * 2 + 3);
    frame.push_back(FEND);
    frame.push_back(CMD_DATA);
    for (size_t i = 0; i < len; ++i) {
        if (pkt[i] == FEND) {
            frame.push_back(FESC);
            frame.push_back(TFEND);
        } else if (pkt[i] == FESC) {
            frame.push_back(FESC);
            frame.push_back(TFESC);
        } else {
            frame.push_back(pkt[i]);
        }
    }
    frame.push_back(FEND);
    modem_transmit_bytes(frame.data(), frame.size());
}

extern void net_cleanup() {
    running = false;
    if (wintun_session) { WintunEndSession(wintun_session); wintun_session = nullptr; }
    if (wintun_adapter) { WintunCloseAdapter(wintun_adapter); wintun_adapter = nullptr; }
    if (wintun_dll) { FreeLibrary(wintun_dll); wintun_dll = nullptr; }
}

extern bool net_init(const std::string& ip_arg, const std::string& mask_arg, int mtu_val) {
    if (!load_wintun()) return false;

    GUID adapter_guid = { 0xdeadbeef, 0x1234, 0x5678, { 0x9a, 0xbc, 0xde, 0xf0, 0x11, 0x22, 0x33, 0x44 } };
    wintun_adapter = WintunCreateAdapter(L"soundcard-vlan", L"Wintun", &adapter_guid);
    if (!wintun_adapter) {
        std::cerr << "Failed to create Wintun adapter (Error " << GetLastError()
                << "). Did you run as Administrator?\n";
        net_cleanup();
        return false;
    }

    NET_LUID luid{};
    WintunGetAdapterLUID(wintun_adapter, &luid);
    if (!configure_ip(luid, ip_arg, mask_arg, static_cast<ULONG>(mtu_val))) {
        net_cleanup();
        return false;
    }

    wintun_session = WintunStartSession(wintun_adapter, 0x400000);
    if (!wintun_session) {
        std::cerr << "Failed to start Wintun session.\n";
        net_cleanup();
        return false;
    }

    std::cout << "Interface 'soundcard-vlan' up at " << ip_arg
            << " (netmask " << mask_arg << ", MTU " << mtu_val << ")\n";
    return true;
}

inline void net_run_loop() {
    HANDLE read_event = WintunGetReadWaitEvent(wintun_session);
    while (running) {
        DWORD packet_size = 0;
        BYTE* packet = WintunReceivePacket(wintun_session, &packet_size);
        if (packet) {
            if (packet_size >= 20 && ((packet[0] >> 4) & 0x0F) == 4) {
                kiss_encode_and_tx(packet, packet_size);
            }
            WintunReleaseReceivePacket(wintun_session, packet);
        } else if (GetLastError() == ERROR_NO_MORE_ITEMS) {
            WaitForSingleObject(read_event, 100);
        } else {
            break;
        }
    }
}

inline void on_demodulated_byte(uint8_t sbyte) {
    static bool in_frame = false;
    static bool escape = false;
    static uint8_t cmd = 0xFE;
    static std::vector<uint8_t> rx_buf;

    if (in_frame && sbyte == FEND && cmd == CMD_DATA) {
        in_frame = false;
        if (rx_buf.size() >= 20 && wintun_session) {
            BYTE* out_pkt = WintunAllocateSendPacket(wintun_session, static_cast<DWORD>(rx_buf.size()));
            if (out_pkt) {
                std::memcpy(out_pkt, rx_buf.data(), rx_buf.size());
                WintunSendPacket(wintun_session, out_pkt);
            }
        }
    } else if (sbyte == FEND) {
        in_frame = true;
        cmd = 0xFE;
        escape = false;
        rx_buf.clear();
    } else if (in_frame && rx_buf.size() < 2048) {
        if (rx_buf.empty() && cmd == 0xFE) {
            cmd = sbyte & 0x0F;
        } else if (cmd == CMD_DATA) {
            if (sbyte == FESC) {
                escape = true;
            } else {
                if (escape) {
                    if (sbyte == TFEND) sbyte = FEND;
                    else if (sbyte == TFESC) sbyte = FESC;
                    escape = false;
                }
                rx_buf.push_back(sbyte);
            }
        }
    }
}

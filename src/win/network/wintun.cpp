// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <iostream>
#include <string>
#include <random>

#include "lib/wintun/wintun.h"

HMODULE wintun_dll = nullptr;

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

static WINTUN_ADAPTER_HANDLE wintun_adapter = nullptr;
static WINTUN_SESSION_HANDLE wintun_session = nullptr;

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


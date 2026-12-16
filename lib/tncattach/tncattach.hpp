// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <linux/if_tun.h>
#include <net/if.h>

// Wraps the C-based tncattach library inside a C++ namespace to avoid global symbol collisions.
namespace tncattach {

    // Include tncattach protocol constants, KISS framing declarations, and TAP interface headers.
    #include "lib/tncattach/Constants.h"
    #include "lib/tncattach/KISS.h"
    #include "lib/tncattach/TAP.h"

    // Default runtime flags configuring tncattach for foreground IPv4-only operation.
    bool verbose = true;
    bool daemonize = false;
    bool noipv6 = true;
    bool set_ipv4 = true;
    bool set_ipv6 = false;
    bool set_linklocal = false;
    bool set_netmask = true;
    bool noup = false;

    // Virtual network interface settings: operates as a Layer-3 TUN device with a 576-byte MTU.
    int device_type = IF_TUN;
    int attached_if = -1;
    int mtu = 576;

    // Buffer holding the OS-assigned virtual interface name (e.g., "tun0").
    char if_name[IFNAMSIZ] = {0};

    // Backing C-string storage for IPv4, netmask, and IPv6 address configuration.
    char ipv4_buf[64] = {0};
    char netmask_buf[64] = {0};
    char ipv6_buf[64] = {0};

    // Global pointers expected by tncattach's internal C functions, bound to the static buffers above.
    char* ipv4_addr = ipv4_buf;
    char* netmask = netmask_buf;
    char* ipv6_addr = ipv6_buf;
    long ipv6_prefixLen = 64;

    // Closes the active virtual TUN/TAP file descriptor if open and resets its handle.
    void cleanup() {
        if (attached_if >= 0) { 
            close_tap(attached_if);
            attached_if = -1;
        }
    }

    // Directly inline the tncattach C implementation files into the namespace scope.
    #include "lib/tncattach/KISS.c"
    #include "lib/tncattach/TAP.c"

}

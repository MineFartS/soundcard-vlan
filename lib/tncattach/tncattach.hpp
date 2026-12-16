// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <linux/if_tun.h>
#include <net/if.h>

namespace tncattach {

    #include "lib/tncattach/Constants.h"
    #include "lib/tncattach/KISS.h"
    #include "lib/tncattach/TAP.h"

    bool verbose = true;
    bool daemonize = false;
    bool noipv6 = true;
    bool set_ipv4 = true;
    bool set_ipv6 = false;
    bool set_linklocal = false;
    bool set_netmask = true;
    bool noup = false;

    int device_type = IF_TUN;
    int attached_if = -1;
    int mtu = 576;

    char if_name[IFNAMSIZ] = {0};

    char ipv4_buf[64] = {0};
    char netmask_buf[64] = {0};
    char ipv6_buf[64] = {0};

    char* ipv4_addr = ipv4_buf;
    char* netmask = netmask_buf;
    char* ipv6_addr = ipv6_buf;
    long ipv6_prefixLen = 64;

    void cleanup() {
        if (attached_if >= 0) { 
            close_tap(attached_if);
            attached_if = -1;
        }
    }

    #include "lib/tncattach/KISS.c"
    #include "lib/tncattach/TAP.c"

}

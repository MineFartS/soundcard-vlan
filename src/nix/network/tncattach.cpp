// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <linux/if_tun.h>
#include <net/if.h>

extern "C" {
    #include "lib/tncattach/tncattach.c"
    #include "lib/tncattach/TAP.c"
}

char if_name[IFNAMSIZ] = {0};


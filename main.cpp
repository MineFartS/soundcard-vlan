#include <atomic>
#include <cassert>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#include <linux/if_tun.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>

#include "argparse/argparse.hpp"

extern "C" {
    #include "tncattach/Constants.h"
    #include "tncattach/TAP.h"
    #include "tncattach/KISS.h"
}

using std::string;

// -------------------------------------------------------------------------
// Global variables required by unmodified TAP.c and KISS.c
// -------------------------------------------------------------------------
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

std::atomic<bool> running{true};
int kiss_pipe[2] = {-1, -1}; // [0] = written by kiss_write_frame, [1] = read by audio TX

extern "C" void cleanup(void) {
    running = false;
    if (attached_if >= 0) {
        close_tap(attached_if);
        attached_if = -1;
    }
    if (kiss_pipe[0] >= 0) close(kiss_pipe[0]);
    if (kiss_pipe[1] >= 0) close(kiss_pipe[1]);
}

void signal_handler(int) {
    cleanup();
    std::exit(0);
}

// -------------------------------------------------------------------------
// Your Audio Modem Hooks (Replace these bodies with miniaudio + DSP)
// -------------------------------------------------------------------------

void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
    // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
    // Loopback test for now:
    for (size_t i = 0; i < len; ++i) {
        kiss_serial_read(kiss_bytes[i]);
    }
}

int main(int argc, char** argv) {
    argparse::ArgumentParser program("soundcard-vlan", "0.0.0");

    program.add_argument("-i", "--ip")
        .default_value(string("10.93.0.1"))
        .help("IPv4 address for the virtual interface");

    program.add_argument("-n", "--netmask")
        .default_value(string("255.255.255.0"))
        .help("IPv4 subnet mask");

    program.add_argument("-d", "--device")
        .default_value(string("default"))
        .help("Audio input/output device name or index");

    try {
        program.parse_args(argc, argv);
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n\n" << program;
        return 1;
    }

    // Populate globals for unmodified TAP.c and KISS.c
    string ip_arg = program.get<string>("--ip");
    string mask_arg = program.get<string>("--netmask");
    string audio_dev = program.get<string>("--device");

    strncpy(ipv4_buf, ip_arg.c_str(), sizeof(ipv4_buf) - 1);
    strncpy(netmask_buf, mask_arg.c_str(), sizeof(netmask_buf) - 1);

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    int _sockpair = socketpair(AF_UNIX, SOCK_STREAM, 0, kiss_pipe);
    assert(_sockpair == 0);

    attached_if = open_tap();
    assert(attached_if >= 0);

    std::cout << "Interface " << if_name << " up at " << ipv4_addr
              << " (netmask " << netmask << ", MTU " << mtu
              << ", audio: " << audio_dev << ")\n";

    std::thread audio_tx_thread([&]() {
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

        // Unmodified TAP.c omits IFF_NO_PI, so Linux prepends a 4-byte PI header
        if (n < 24) continue;
        uint8_t ip_version = (tun_rx_buf[4] >> 4) & 0x0F;
        if (noipv6 && ip_version == 6) continue;

        kiss_write_frame(kiss_pipe[0], tun_rx_buf, static_cast<int>(n));
    }

    cleanup();
    if (audio_tx_thread.joinable()) audio_tx_thread.join();
    return 0;
}

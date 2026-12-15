// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <atomic>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

#include "lib/argparse/argparse.hpp"

#ifdef _WIN32
    #include "src/win/_main.cpp"

    extern bool net_init(
        const std::string& ip_arg, 
        const std::string& mask_arg, 
        int mtu_val
    );

    extern void net_cleanup();
    
#else
    #include "src/nix/network/net.cpp"

    constexpr auto net_init = &network::init;
    constexpr auto on_demodulated_byte = &network::on_demodulated_byte;

    inline void net_run_loop() {
        running = true;
        audio::tx::start(network::kiss_pipe[1]);
        network::run();
    }

    inline void net_cleanup() {
        running = false;
        audio::tx::stop();
        network::stop();
    }

#endif

using std::string;

std::atomic<bool> running{true};

void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
    // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
    // Loopback test for now:
    for (size_t i = 0; i < len; ++i) {
        on_demodulated_byte(kiss_bytes[i]);
    }
}

void signal_handler(int) {
    net_cleanup();
    std::exit(0);
}

int main(int argc, char** argv) {
    argparse::ArgumentParser program("soundcard-vlan", "0.1.0");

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

    string ip_arg = program.get<string>("--ip");
    string mask_arg = program.get<string>("--netmask");

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    if (!net_init(ip_arg, mask_arg, 576))
        return 1;

    net_run_loop();
    net_cleanup();
    return 0;
}

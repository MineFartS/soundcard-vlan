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

using std::string;

std::atomic<bool> running{true};

#include "src/net/iface.cpp"
#include "src/audio/tx.cpp"

void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
    // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
    // Loopback test for now:
    for (size_t i = 0; i < len; ++i) {
        net::iface::on_demodulated_byte(kiss_bytes[i]);
    }
}

void cleanup(void) {
    running = false;
    audio::tx::stop();
    net::iface::cleanup();
}

void cleanup(int) {
    cleanup();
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
    
    net::iface::ipaddr  = program.get<string>("--ip");
    net::iface::netmask = program.get<string>("--netmask");

    std::signal(SIGINT, cleanup);
    std::signal(SIGTERM, cleanup);

    if (!net::iface::init())
        return 1;

    running = true;
    audio::tx::start(net::iface::kiss_pipe[1]);
    net::iface::run();

    cleanup();

    return 0;
}

// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

#include "philh_myftp_biz/argparse.hpp"

using std::string;

// Directly include the network interface and audio transmission implementations.
#include "src/net/iface.cpp"
#include "src/audio/tx.cpp"

// Handles outgoing KISS-framed bytes from the virtual network interface.
// Currently runs in loopback mode by feeding bytes straight back into the demodulator.
void modem_transmit_bytes(const uint8_t* kiss_bytes, size_t len) {
    // TODO: Modulate `kiss_bytes` into float audio samples and push to miniaudio TX buffer.
    for (size_t i = 0; i < len; ++i) {
        net::iface::on_demodulated_byte(kiss_bytes[i]);
    }
}

// Stops the audio transmitter and tears down the virtual network interface.
void cleanup(void) {
    audio::tx::stop();
    net::iface::cleanup();
}

// POSIX signal handler wrapper to ensure graceful resource cleanup before exiting.
void cleanup(int) {
    cleanup();
    std::exit(0);
}

int main(int argc, char** argv) {
    // Initialize the CLI argument parser with the application name and version.
    ArgumentParser program("soundcard-vlan", "0.1.0");

    // Register optional CLI flags for the virtual IP, subnet mask, and target audio device.
    program.add_argument<string>(
        "ip",
        "10.93.0.1",
        "IPv4 address for the virtual interface"
    );

    program.add_argument<string>(
        "netmask",
        "255.255.255.0",
        "IPv4 subnet mask"
    );

    program.add_argument<string>(
        "device",
        "default",
        "Audio input/output device name or index"
    );
    
    // Parse command-line arguments; print usage help and exit if validation fails.
    try {
        program.parse_args(argc, argv);
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n\n" << program;
        return 1;
    }
    
    // Apply the parsed IP address and netmask to the network interface configuration.
    net::iface::ipaddr  = program.get<string>("--ip");
    net::iface::netmask = program.get<string>("--netmask");

    // Register signal handlers to catch termination interrupts (Ctrl+C, kill) cleanly.
    std::signal(SIGINT, cleanup);
    std::signal(SIGTERM, cleanup);

    // Initialize the virtual network interface (e.g., TUN/TAP) and abort on failure.
    if (!net::iface::init())
        return 1;

    // Start the audio transmission worker thread and enter the main network event loop.
    audio::tx::start(net::iface::kiss_pipe[1]);
    net::iface::run();

    // Perform standard cleanup if the main event loop exits normally.
    cleanup();

    return 0;
}


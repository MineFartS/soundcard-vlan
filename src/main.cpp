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
#include "src/iface.cpp"
#include "src/tx.cpp"

// Stops the audio transmitter and tears down the virtual network interface.
void cleanup(void) {
    iface_::cleanup();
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
    program.add_argument("-i", "--ip")
        .default_value(string("10.93.0.1"))
        .help("IPv4 address for the virtual interface");

    program.add_argument("-n", "--netmask")
        .default_value(string("255.255.255.0"))
        .help("IPv4 subnet mask");

    program.add_argument("-d", "--device")
        .default_value(string("default"))
        .help("Audio input/output device name or index");
    
    // Parse command-line arguments; print usage help and exit if validation fails.
    try {
        program.parse_args(argc, argv);
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n\n" << program;
        return 1;
    }
    
    // Register signal handlers to catch termination interrupts (Ctrl+C, kill) cleanly.
    std::signal(SIGINT, cleanup);
    std::signal(SIGTERM, cleanup);
    
    // Initialize the virtual network interface
    iface_::ipaddr  = program.get<string>("--ip");
    iface_::netmask = program.get<string>("--netmask");
    iface_::init();

    // Start the audio transmission worker
    tx::device = program.get<string>("--device");
    tx::run();

    // Perform standard cleanup if the main event loop exits normally.
    cleanup();

    return 0;
}


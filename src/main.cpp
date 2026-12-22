// MineFartS/soundcard-vlan
// Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
// SPDX-License-Identifier: MIT

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>

#include "lib/philh_myftp_biz/argparse.hpp"

using std::string;

// Directly include the network interface and audio transmission implementations.
#include "src/audio/card.hpp"
#include "src/iface.cpp"
#include "src/tx.cpp"
#include "src/rx.cpp"

// Stops the audio transmitter and tears down the virtual network interface.
void cleanup(void) {
    iface_::cleanup();
    audio::cleanup();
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
    program.add_argument("-i", "--id")
        .default_value(string("1"))
        .help("Host ID of IPv4 address for the virtual interface (10.93.0.X)");

    program.add_argument("-in", "--input-device")
        .default_value(0)
        .scan<'i', int>()
        .help("Audio input device index");
    
    program.add_argument("-out", "--output-device")
        .default_value(0)
        .scan<'i', int>()
        .help("Audio output device index");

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
    iface_::ipaddr = "10.93.0." + program.get<string>("--id");
    iface_::init();
    
    // Discover Audio Card
    audio::input_dev  = program.get<int>("--input-device");
    audio::output_dev = program.get<int>("--output-device");
    audio::init();

    // Start the audio workers
    tx::start();
    rx::start();
    tx::join();
    rx::join();

    // Perform standard cleanup if the main event loop exits normally.
    cleanup();

    return 0;
}


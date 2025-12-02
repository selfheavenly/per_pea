//
// TSP Benchmark Suite - Main Entry Point
//

#include "src/config.h"
#include "src/tester.h"
#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {
    std::string config_path = "config-fuller.yaml";

    // Allow custom config path via command line
    if (argc > 1) {
        config_path = argv[1];
    }

    try {
        std::cout << "Loading configuration from: " << config_path << "\n";

        // Load and parse configuration
        auto config = tsp::Config::load(config_path);

        // Print parsed configuration
        config.print();

        std::cout << "✓ Configuration loaded successfully!\n";
        std::cout << "\nReady to run " << config.tests.size()
                  << " test(s) on " << config.datasets.size()
                  << " dataset(s).\n\n";

        // Initialize and run Tester
        tsp::Tester tester(config);
        tester.runAll();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "\n✗ " << e.what() << "\n\n";
        return 1;
    } catch (...) {
        std::cerr << "\n✗ Unknown error occurred\n\n";
        return 1;
    }
}
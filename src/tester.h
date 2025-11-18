//
// Created by Kamil Sobierajski on 02/11/2025.
//

#ifndef PEA_TSP_2_TESTER_H
#define PEA_TSP_2_TESTER_H

#include "config.h"
#include "tsp_instance.h"
#include "result_writer.h"
#include <string>
#include <vector>
#include <chrono>

namespace tsp {

    class Tester {
    public:
        explicit Tester(const Config& config);

        // Run all tests defined in configuration
        void runAll();

    private:
        const Config& config_;
        std::string output_file_;  // Output filename (created once)

        // Run single test on single dataset
        void runTest(const Test& test, const Dataset& dataset);

        // Load TSP instance from file
        bool loadInstance(const std::string& filepath, TSPInstance& instance);

        // Dispatch to appropriate solver
        Result executeSolver(const Test& test, const TSPInstance& instance);

        // Get initial upper bound for B&B
        double getInitialUpperBound(const std::string& method, const TSPInstance& instance);

        // Format tour as string
        std::string formatTour(const std::vector<int>& tour, bool show_all = false) const;

        // Calculate errors
        void calculateErrors(Result& result) const;

        // Display result to console
        void displayResult(const Result& result, const Dataset& dataset, const Test& test, const TSPInstance& instance) const;

        // Generate output filename with metadata
        std::string generateOutputFilename() const;

        // Get current timestamp string
        static std::string getCurrentTimestamp();

        // Write incremental result immediately after each test
        void saveIncrementalResult(const Result& result);

        // Initialize output file with header
        void initializeOutputFile();
    };

} // namespace tsp

#endif // PEA_TSP_2_TESTER_H
//
// Created by Kamil Sobierajski on 02/11/2025.
//

#ifndef PEA_TSP_2_TESTER_H
#define PEA_TSP_2_TESTER_H

#include "config.h"
#include "tsp_instance.h"
#include "result_writer.h"
#include "memory_tracker.h"
#include <string>
#include <vector>
#include <memory>
#include <chrono>

namespace tsp {

    class Tester {
    public:
        explicit Tester(const Config& config);

        // Run all tests defined in configuration
        void runAll();

    private:
        const Config& config_;
        std::vector<Result> all_results_;  // Collect all results

        // Run single test on single dataset
        void runTest(const Test& test, const Dataset& dataset);

        // Run test with snapshots
        void runTestWithSnapshots(const Test& test, const Dataset& dataset, const TSPInstance& instance);

        // Load TSP instance from file
        bool loadInstance(const std::string& filepath, TSPInstance& instance);

        // Dispatch to appropriate solver
        Result executeSolver(const Test& test, const TSPInstance& instance);

        // Execute solver with snapshot support
        Result executeSolverWithSnapshots(const Test& test, const TSPInstance& instance, std::vector<Result>& snapshots);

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
    };

} // namespace tsp

#endif // PEA_TSP_2_TESTER_H
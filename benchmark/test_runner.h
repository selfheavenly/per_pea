#ifndef TSP_TEST_RUNNER_H
#define TSP_TEST_RUNNER_H

#include "../config/config.h"
#include <string>

#include "core/result.h"

namespace tsp {

    /**
     * Orchestrates test execution across all configured tests and datasets
     * Handles result collection and output
     */
    class TestRunner {
    public:
        /**
         * Construct test runner with configuration
         * @param config Loaded configuration
         */
        explicit TestRunner(const Config& config);

        /**
         * Run all configured tests
         */
        void runAll();

    private:
        const Config& config_;
        std::string output_file_;

        /**
         * Run single test on single dataset
         */
        void runTest(const Test& test, const Dataset& dataset);

        /**
         * Calculate error metrics for result
         */
        void calculateErrors(Result& result) const;

        /**
         * Save result to CSV file
         */
        void saveResult(const Result& result);

        /**
         * Generate output filename with timestamp
         */
        std::string generateOutputFilename() const;

        /**
         * Get current timestamp string
         */
        static std::string getCurrentTimestamp();
    };

} // namespace tsp

#endif // TSP_TEST_RUNNER_H
#ifndef TSP_CONSOLE_OUTPUT_H
#define TSP_CONSOLE_OUTPUT_H

#include "../core/result.h"
#include "../core/tsp_instance.h"
#include "../config/config_types.h"
#include <string>

namespace tsp {

    /**
     * Handles formatted console output for benchmark progress and results
     */
    class ConsoleOutput {
    public:
        /**
         * Print test execution start banner
         */
        static void printTestStart(int test_num, int total_tests, const Test& test);

        /**
         * Print detailed result for a single test run
         */
        static void printResult(const Result& result,
                               const Dataset& dataset,
                               const Test& test,
                               const TSPInstance& instance);

        /**
         * Print final summary
         */
        static void printSummary(int completed_tests, const std::string& output_file);

    private:
        /**
         * Format tour as string for console display
         */
        static std::string formatTour(const std::vector<int>& tour, bool show_all = false);

        /**
         * Check if result has valid solution
         */
        static bool hasValidSolution(const Result& result);
    };

} // namespace tsp

#endif // TSP_CONSOLE_OUTPUT_H
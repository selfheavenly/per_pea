#ifndef TSP_RESULT_WRITER_H
#define TSP_RESULT_WRITER_H

#include "../core/result.h"
#include <string>
#include <vector>
#include <fstream>

namespace tsp {

    /**
     * Handles writing benchmark results to CSV files
     */
    class ResultWriter {
    public:
        /**
         * Initialize a new CSV file with header
         * @param filepath Path to CSV file
         * @return true if successful
         */
        static bool initializeCSV(const std::string& filepath);

        /**
         * Append a single result to CSV file
         * @param filepath Path to CSV file
         * @param result Result to append
         * @return true if successful
         */
        static bool appendResult(const std::string& filepath, const Result& result);

    private:
        /**
         * Get standard parameter keys for CSV columns
         */
        static std::vector<std::string> getStandardParameterKeys();

        /**
         * Format tour as string for CSV
         */
        static std::string formatTour(const std::vector<int>& tour);

        /**
         * Check if result has a valid solution
         */
        static bool hasValidSolution(const Result& result);
    };

} // namespace tsp

#endif // TSP_RESULT_WRITER_H
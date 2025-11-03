//
// Created by Kamil Sobierajski on 12/10/2025.
//

#ifndef PEA_TSP_2_RESULT_WRITER_H
#define PEA_TSP_2_RESULT_WRITER_H

#include <string>
#include <vector>
#include <unordered_map>

namespace tsp {

    /**
     * Result structure for a single algorithm run
     */
    struct Result {
        std::string instance_name;
        int instance_size = 0;
        std::string method_name;

        double optimal_value = 0.0;
        std::vector<int> optimal_tour;

        double found_value = 0.0;
        std::vector<int> found_tour;

        double execution_time = 0.0;  // milliseconds
        size_t peak_memory_kb = 0;    // peak memory usage in KB
        double absolute_error = 0.0;
        double relative_error = 0.0;
        double relative_error_percent = 0.0;

        // Algorithm-specific parameters (e.g., "cooling_rate", "population_size")
        std::unordered_map<std::string, std::string> method_parameters;
    };

    /**
     * Writes benchmark results to CSV files
     */
    class ResultWriter {
    public:
        /**
         * Write results to CSV file
         * @param filename Output file path
         * @param results Vector of result entries
         * @param avg_time Optional average time to include
         */
        static void writeToCSV(const std::string& filename,
                              const std::vector<Result>& results,
                              double avg_time = 0);
    };

} // namespace tsp

#endif // PEA_TSP_2_RESULT_WRITER_H
#ifndef TSP_RESULT_H
#define TSP_RESULT_H

#include <string>
#include <vector>
#include <unordered_map>

namespace tsp {

    /**
     * Result structure for a single algorithm run
     * Contains solution, metrics, and algorithm-specific parameters
     */
    struct Result {
        // Test and instance information
        std::string test_name;
        std::string instance_name;
        std::string instance_type;  // "tsp" or "atsp"
        int instance_size = 0;
        std::string method_name;

        // Optimal solution (if known)
        double optimal_value = 0.0;
        std::vector<int> optimal_tour;

        // Found solution
        double found_value = 0.0;
        std::vector<int> found_tour;

        // Performance metrics
        double execution_time = 0.0;  // milliseconds

        // Error metrics
        double absolute_error = 0.0;
        double relative_error = 0.0;
        double relative_error_percent = 0.0;

        // Algorithm-specific parameters
        // Examples: "nodes_explored", "cooling_rate", "population_size", etc.
        std::unordered_map<std::string, std::string> method_parameters;
    };

} // namespace tsp

#endif // TSP_RESULT_H
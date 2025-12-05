#ifndef TSP_CONFIG_TYPES_H
#define TSP_CONFIG_TYPES_H

#include <string>
#include <vector>
#include <optional>

namespace tsp {

    struct Dataset {
        std::string name;
        std::string path;
        std::string type;
        int count = 1;
        bool generate = false;
        std::optional<int> optimal;
    };

    struct Test {
        std::string name;
        std::string solver;
        std::string variant;
        std::vector<std::string> datasets;
        int timeout = 300;

        // Branch and Bound parameters
        std::optional<std::string> initial_upper;
        std::optional<std::string> lower_bound;

        // Monte Carlo parameters
        bool deduplicate = false;
        std::optional<int> max_unique_tours;
        std::optional<int> early_stop_seconds;

        // Tabu Search parameters
        std::optional<int> tabu_tenure;
        std::optional<double> tabu_list_size;
        std::optional<int> max_iterations;
        std::optional<int> tenure_variation;

        // Simulated Annealing parameters
        std::optional<std::string> cooling_scheme;
        std::optional<double> initial_temperature;
        std::optional<double> alpha;
        std::optional<double> min_temperature;
        std::optional<int> iterations_per_temp;

        // ACO parameters
        std::optional<double> beta;
        std::optional<double> rho;
        std::optional<int> num_ants;
    };

    struct GlobalConfig {
        std::string mode = "experiment";
        std::string output_dir = "results";
        int random_seed = 42;
        bool show_progress = false;
    };

} // namespace tsp

#endif // TSP_CONFIG_TYPES_H
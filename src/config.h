#ifndef PEA_TSP_2_CONFIG_H
#define PEA_TSP_2_CONFIG_H

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <stdexcept>

namespace YAML {
    class Node;
    struct Mark;
}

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

        std::optional<std::string> initial_upper;
        std::optional<std::string> lower_bound;

        bool deduplicate = false;
        std::optional<int> max_unique_tours;
        std::optional<int> early_stop_seconds;

        std::optional<int> tabu_tenure;
        std::optional<int> max_iterations;
        std::optional<int> tenure_variation;

        std::optional<std::string> cooling_scheme;
        std::optional<double> initial_temperature;
        std::optional<double> alpha;
        std::optional<double> min_temperature;
        std::optional<int> iterations_per_temp;
        std::optional<double> beta;
        std::optional<double> rho;
        std::optional<int> num_ants;
    };

    struct Config {
        std::string mode = "experiment";
        std::string output_dir = "results";
        int random_seed = 42;
        bool show_progress = false;

        std::vector<Dataset> datasets;
        std::unordered_map<std::string, Dataset> dataset_map;
        std::vector<Test> tests;

        static Config load(const std::string& path);
        void print() const;
    };

    [[noreturn]] void throw_yaml_error(const std::string& msg,
                                       const YAML::Mark& mark,
                                       const std::string& extra = "");

    [[noreturn]] void throw_yaml_error(const std::string& msg,
                                       const YAML::Mark& mark,
                                       const char* extra);

} // namespace tsp

#endif // PEA_TSP_2_CONFIG_H
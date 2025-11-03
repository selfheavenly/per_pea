//
// Created by Kamil Sobierajski on 02/11/2025.
//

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

/* --------------------------------------------------------------- */
struct SnapshotConfig {
    std::vector<int> times;  // snapshot seconds
};

/* --------------------------------------------------------------- */
struct Dataset {
    std::string name;
    std::string path;
    std::string type;  // "tsp" or "atsp"
    int count = 1;
    bool generate = false;
    std::optional<int> optimal;
};

/* --------------------------------------------------------------- */
struct Test {
    std::string name;
    std::string solver;
    std::string variant;
    std::vector<std::string> datasets;
    int timeout = 300;

    // Branch & Bound options
    std::optional<std::string> initial_upper;
    std::optional<std::string> lower_bound;

    // Monte Carlo options
    bool deduplicate = false;
    std::optional<int> max_unique_tours;
    std::optional<int> early_stop_seconds;
};

/* --------------------------------------------------------------- */
struct Config {
    std::string mode = "experiment";
    std::string output_dir = "results";
    int random_seed = 42;
    bool show_progress = false;

    SnapshotConfig snapshots;
    std::vector<Dataset> datasets;
    std::unordered_map<std::string, Dataset> dataset_map;
    std::vector<Test> tests;

    /** Load from YAML file - throws std::runtime_error with line/col info */
    static Config load(const std::string& path);

    /** Print configuration for debugging */
    void print() const;
};

/* --------------------------------------------------------------- */
// Error helpers
[[noreturn]] void throw_yaml_error(const std::string& msg,
                                   const YAML::Mark& mark,
                                   const std::string& extra = "");

[[noreturn]] void throw_yaml_error(const std::string& msg,
                                   const YAML::Mark& mark,
                                   const char* extra);

} // namespace tsp

#endif // PEA_TSP_2_CONFIG_H
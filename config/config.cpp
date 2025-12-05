#include "config.h"
#include "yaml_parser.h"
#include <iostream>

namespace tsp {

Config Config::load(const std::string& path) {
    return YamlParser::parse(path);
}

void Config::print() const {
    std::cout << "\n=== TSP BENCHMARK CONFIGURATION ===\n";
    std::cout << "Mode:          " << global.mode << "\n";
    std::cout << "Output Dir:    " << global.output_dir << "\n";
    std::cout << "Random Seed:   " << global.random_seed << "\n";
    std::cout << "Show Progress: " << (global.show_progress ? "yes" : "no") << "\n";

    std::cout << "\nDatasets (" << datasets.size() << "):\n";
    for (const auto& d : datasets) {
        std::cout << "  * " << d.name << " [" << d.type << "]"
                  << " -> " << d.path;
        if (d.count > 1) {
            std::cout << " (x" << d.count << ")";
        }
        if (d.generate) {
            std::cout << " [GENERATE]";
        }
        if (d.optimal) {
            std::cout << " optimal=" << *d.optimal;
        }
        std::cout << "\n";
    }

    std::cout << "\nTests (" << tests.size() << "):\n";
    for (const auto& t : tests) {
        std::cout << "  * " << t.name << "\n";
        std::cout << "      Solver:   " << t.solver << " :: " << t.variant << "\n";
        std::cout << "      Timeout:  " << t.timeout << "s\n";
        std::cout << "      Datasets: ";
        for (size_t i = 0; i < t.datasets.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << t.datasets[i];
        }
        std::cout << "\n";

        if (t.initial_upper) {
            std::cout << "      Initial Upper: " << *t.initial_upper << "\n";
        }
        if (t.lower_bound) {
            std::cout << "      Lower Bound:   " << *t.lower_bound << "\n";
        }
        if (t.deduplicate) {
            std::cout << "      Deduplicate:   yes\n";
        }
        if (t.max_unique_tours) {
            std::cout << "      Max Unique:    " << *t.max_unique_tours << "\n";
        }
        if (t.early_stop_seconds) {
            std::cout << "      Early Stop:    " << *t.early_stop_seconds << "s\n";
        }
        if (t.tabu_tenure) {
            std::cout << "      Tabu Tenure:   " << *t.tabu_tenure << "\n";
        }
        if (t.tabu_list_size) {
            std::cout << "      Tabu List Size: " << *t.tabu_list_size << "\n";
        }
        if (t.max_iterations) {
            std::cout << "      Max Iterations: " << *t.max_iterations << "\n";
        }
        if (t.tenure_variation) {
            std::cout << "      Tenure Variation: " << *t.tenure_variation << "\n";
        }
        if (t.cooling_scheme) {
            std::cout << "      Cooling Scheme: " << *t.cooling_scheme << "\n";
        }
        if (t.initial_temperature) {
            std::cout << "      Initial Temp:   " << *t.initial_temperature << "\n";
        }
        if (t.min_temperature) {
            std::cout << "      Min Temp:       " << *t.min_temperature << "\n";
        }
        if (t.iterations_per_temp) {
            std::cout << "      Iter/Temp:      " << *t.iterations_per_temp << "\n";
        }
        if (t.alpha) {
            std::cout << "      Alpha (α):      " << *t.alpha << "\n";
        }
        if (t.beta) {
            std::cout << "      Beta (β):       " << *t.beta << "\n";
        }
        if (t.rho) {
            std::cout << "      Rho (ρ):        " << *t.rho << "\n";
        }
        if (t.num_ants) {
            std::cout << "      Num Ants (m):   " << *t.num_ants << "\n";
        }
    }

    std::cout << "\n===================================\n\n";
}

} // namespace tsp
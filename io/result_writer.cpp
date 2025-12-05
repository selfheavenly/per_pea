#include "result_writer.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <limits>

namespace tsp {

std::vector<std::string> ResultWriter::getStandardParameterKeys() {
    return {
        "nodes_explored", "nodes_pruned", "timeout", "iterations",
        "branches_explored", "tours_sampled", "unique_tours",
        "early_stopped", "initial_upper", "lower_bound", "permutations",
        "moves_evaluated", "tabu_overrides", "tabu_tenure", "tabu_list_size",
        "max_iterations", "accepted_moves", "rejected_moves", "worse_accepted",
        "initial_temp", "final_temp", "cooling_scheme", "alpha", "beta", "rho",
        "num_ants", "scheme", "avg_tour_length", "best_iteration", "stagnation"
    };
}

std::string ResultWriter::formatTour(const std::vector<int>& tour) {
    if (tour.empty()) {
        return "N/A";
    }

    if (tour.size() < 20) {
        std::ostringstream oss;
        for (size_t i = 0; i < tour.size(); i++) {
            if (i > 0) oss << "-";
            oss << tour[i];
        }
        return oss.str();
    } else {
        std::ostringstream oss;
        oss << tour[0] << "-...-" << tour[tour.size()-1];
        return oss.str();
    }
}

bool ResultWriter::hasValidSolution(const Result& result) {
    return std::isfinite(result.found_value) &&
           result.found_value < std::numeric_limits<double>::infinity();
}

bool ResultWriter::initializeCSV(const std::string& filepath) {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot create output file: " << filepath << "\n";
        return false;
    }

    auto param_keys = getStandardParameterKeys();

    file << "Test,Instance,Type,Size,Method,Optimal,Found,Error_abs,Error_rel_%,"
         << "Time_ms,Optimal_tour,Found_tour";

    for (const auto& key : param_keys) {
        file << "," << key;
    }
    file << "\n";

    file.close();
    return true;
}

bool ResultWriter::appendResult(const std::string& filepath, const Result& result) {
    std::ofstream file(filepath, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[WARNING] Cannot append to output file: " << filepath << "\n";
        return false;
    }

    auto param_keys = getStandardParameterKeys();
    bool has_solution = hasValidSolution(result);

    // Test and instance info
    file << result.test_name << ","
         << result.instance_name << ","
         << result.instance_type << ","
         << result.instance_size << ","
         << result.method_name << ",";

    // Optimal value
    if (result.optimal_value > 0 && std::isfinite(result.optimal_value)) {
        file << std::fixed << std::setprecision(2) << result.optimal_value;
    } else {
        file << "N/A";
    }
    file << ",";

    // Found value
    if (has_solution) {
        file << std::fixed << std::setprecision(2) << result.found_value;
    } else {
        file << "NO_SOLUTION";
    }
    file << ",";

    // Errors
    if (result.optimal_value > 0 && std::isfinite(result.optimal_value) && has_solution) {
        file << std::fixed << std::setprecision(2) << result.absolute_error << ","
             << std::fixed << std::setprecision(4) << result.relative_error_percent;
    } else {
        file << "N/A,N/A";
    }
    file << ",";

    // Time
    file << std::fixed << std::setprecision(3) << result.execution_time << ",";

    // Optimal tour (quoted)
    file << "\"" << formatTour(result.optimal_tour) << "\",";

    // Found tour (quoted)
    file << "\"";
    if (has_solution) {
        file << formatTour(result.found_tour);
    } else {
        file << "NO_SOLUTION";
    }
    file << "\"";

    // Parameter values
    for (const auto& key : param_keys) {
        file << ",";
        auto it = result.method_parameters.find(key);
        if (it != result.method_parameters.end()) {
            file << it->second;
        }
    }

    file << "\n";
    file.flush();
    file.close();

    return true;
}

} // namespace tsp
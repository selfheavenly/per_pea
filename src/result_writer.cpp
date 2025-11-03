//
// Created by Kamil Sobierajski on 12/10/2025.
//

#include "result_writer.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <set>
#include <cmath>

namespace tsp {

void ResultWriter::writeToCSV(const std::string& filename,
                              const std::vector<Result>& results,
                              double avg_time) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create results file: " << filename << "\n";
        return;
    }

    // Collect unique parameter keys
    std::set<std::string> all_param_keys;
    for (const auto& result : results) {
        for (const auto& [key, value] : result.method_parameters) {
            all_param_keys.insert(key);
        }
    }

    // Write CSV header with clear column names
    file << "Instance,Size,Method,Optimal,Found,Error_abs,Error_rel_%,"
         << "Time_ms,Memory_KB,Optimal_tour,Found_tour";

    // Add parameter columns
    for (const auto& key : all_param_keys) {
        file << "," << key;
    }

    // Optional average time column
    if (avg_time > 0) {
        file << ",Avg_time_ms";
    }
    file << "\n";

    // Write data rows
    for (const auto& result : results) {
        // Basic info
        file << result.instance_name << ","
             << result.instance_size << ","
             << result.method_name << ",";

        // Check if we have a valid solution
        bool has_solution = std::isfinite(result.found_value) &&
                           result.found_value < std::numeric_limits<double>::infinity();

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

        // Errors - only if we have both optimal and found
        if (result.optimal_value > 0 && std::isfinite(result.optimal_value) && has_solution) {
            file << std::fixed << std::setprecision(2) << result.absolute_error << ","
                 << std::fixed << std::setprecision(4) << result.relative_error_percent;
        } else {
            file << "N/A,N/A";
        }
        file << ",";

        // Performance metrics
        file << std::fixed << std::setprecision(3) << result.execution_time << ","
             << result.peak_memory_kb << ",";

        // Optimal tour (quoted, compact format)
        file << "\"";
        if (!result.optimal_tour.empty() && result.optimal_tour.size() < 20) {
            for (size_t i = 0; i < result.optimal_tour.size(); i++) {
                if (i > 0) file << "-";
                file << result.optimal_tour[i];
            }
        } else if (!result.optimal_tour.empty()) {
            file << result.optimal_tour[0] << "-...-"
                 << result.optimal_tour[result.optimal_tour.size()-1];
        } else {
            file << "N/A";
        }
        file << "\",";

        // Found tour (quoted, compact format)
        file << "\"";
        if (has_solution && !result.found_tour.empty()) {
            if (result.found_tour.size() < 20) {
                for (size_t i = 0; i < result.found_tour.size(); i++) {
                    if (i > 0) file << "-";
                    file << result.found_tour[i];
                }
            } else {
                file << result.found_tour[0] << "-...-"
                     << result.found_tour[result.found_tour.size()-1];
            }
        } else {
            file << "NO_SOLUTION";
        }
        file << "\"";

        // Parameter values
        for (const auto& key : all_param_keys) {
            file << ",";
            auto it = result.method_parameters.find(key);
            if (it != result.method_parameters.end()) {
                file << it->second;
            }
        }

        // Optional average time
        if (avg_time > 0) {
            file << "," << std::fixed << std::setprecision(3) << avg_time;
        }

        file << "\n";
    }

    file.close();

    std::cout << "\n📝 Results written: " << filename << "\n";
    std::cout << "   Rows: " << results.size() << " | Columns: "
              << (11 + all_param_keys.size() + (avg_time > 0 ? 1 : 0)) << "\n";
}

} // namespace tsp
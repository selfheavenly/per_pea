#include "console_output.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <limits>

namespace tsp {

std::string ConsoleOutput::formatTour(const std::vector<int>& tour, bool show_all) {
    if (tour.empty()) return "N/A";

    if (show_all || tour.size() < 16) {
        std::ostringstream oss;
        for (size_t i = 0; i < tour.size(); ++i) {
            if (i > 0) oss << "-";
            oss << tour[i];
        }
        return oss.str();
    }

    std::ostringstream oss;
    oss << tour[0] << "-" << tour[1] << "-" << tour[2] << "-...-"
        << tour[tour.size()-2] << "-" << tour[tour.size()-1];
    return oss.str();
}

bool ConsoleOutput::hasValidSolution(const Result& result) {
    return std::isfinite(result.found_value) &&
           result.found_value < std::numeric_limits<double>::infinity();
}

void ConsoleOutput::printTestStart(int test_num, int total_tests, const Test& test) {
    std::cout << "\n[" << test_num << "/" << total_tests << "] Running test: "
              << test.name << "\n";
    std::cout << std::string(60, '-') << "\n";
}

void ConsoleOutput::printResult(const Result& result,
                                const Dataset& dataset,
                                const Test& test,
                                const TSPInstance& instance) {
    bool has_solution = hasValidSolution(result);

    std::cout << "\n";
    std::cout << "  [RESULTS] Results for: " << dataset.name << "\n";
    std::cout << "  " << std::string(50, '-') << "\n";
    std::cout << "  Instance:       " << dataset.path << "\n";
    std::cout << "  Method:         " << result.method_name << "\n";

    if (result.optimal_value > 0) {
        std::cout << "  Optimal:        " << std::fixed << std::setprecision(2)
                  << result.optimal_value;
        if (!result.optimal_tour.empty() && result.optimal_tour.size() < 16) {
            std::cout << " [" << formatTour(result.optimal_tour) << "]";
        }
        std::cout << "\n";
    }

    if (has_solution) {
        std::cout << "  Found:          " << std::fixed << std::setprecision(2)
                  << result.found_value;
        if (!result.found_tour.empty()) {
            std::cout << " [" << formatTour(result.found_tour, instance.size < 16) << "]";
        }
        std::cout << "\n";
    } else {
        std::cout << "  Found:          NO SOLUTION (timed out)\n";
    }

    std::cout << "  Time:           " << std::fixed << std::setprecision(3)
              << result.execution_time << " ms\n";

    if (result.optimal_value > 0 && has_solution) {
        std::cout << "  Error:          " << std::fixed << std::setprecision(2)
                  << result.absolute_error << " ("
                  << std::setprecision(2) << result.relative_error_percent << "%)\n";
    }

    if (!result.method_parameters.empty()) {
        std::cout << "  Parameters:     ";
        bool first = true;
        for (const auto& [key, value] : result.method_parameters) {
            if (!first) std::cout << ", ";
            std::cout << key << "=" << value;
            first = false;
        }
        std::cout << "\n";
    }

    std::cout << "\n";
}

void ConsoleOutput::printSummary(int completed_tests, const std::string& output_file) {
    std::cout << "\n[OK] All tests completed!\n";
    std::cout << "Results saved to: " << output_file << "\n";
    std::cout << "Total completed: " << completed_tests << "\n\n";
}

} // namespace tsp
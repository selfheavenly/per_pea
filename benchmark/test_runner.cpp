#include "test_runner.h"
#include "solver_factory.h"
#include "../io/instance_loader.h"
#include "../io/console_output.h"
#include "../io/result_writer.h"
#include "../core/timer.h"
#include <iostream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <set>
#include <cmath>

namespace tsp {

TestRunner::TestRunner(const Config& config) : config_(config) {
    std::filesystem::create_directories(config_.global.output_dir);
    output_file_ = generateOutputFilename();

    if (ResultWriter::initializeCSV(output_file_)) {
        std::cout << "[OK] Output file initialized: " << output_file_ << "\n";
    }
}

std::string TestRunner::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

std::string TestRunner::generateOutputFilename() const {
    std::string timestamp = getCurrentTimestamp();

    std::set<std::string> unique_datasets;
    for (const auto& test : config_.tests) {
        for (const auto& ds : test.datasets) {
            unique_datasets.insert(ds);
        }
    }

    std::ostringstream oss;
    oss << config_.global.output_dir << "/"
        << "results_"
        << config_.tests.size() << "tests_"
        << unique_datasets.size() << "datasets_"
        << timestamp
        << ".csv";

    return oss.str();
}

void TestRunner::runAll() {
    std::cout << "\n[START] Starting TSP Benchmark Suite\n";
    std::cout << "================================\n";
    std::cout << "Tests: " << config_.tests.size()
              << " | Datasets: " << config_.dataset_map.size() << "\n";
    std::cout << "Results saving to: " << output_file_ << "\n\n";

    int test_num = 0;
    int total_tests = config_.tests.size();
    int completed_tests = 0;

    for (const auto& test : config_.tests) {
        test_num++;

        if (config_.global.show_progress) {
            ConsoleOutput::printTestStart(test_num, total_tests, test);
        }

        for (const auto& dataset_name : test.datasets) {
            auto it = config_.dataset_map.find(dataset_name);
            if (it == config_.dataset_map.end()) {
                std::cerr << "[WARNING] Dataset '" << dataset_name << "' not found\n";
                continue;
            }

            const Dataset& dataset = it->second;
            runTest(test, dataset);
            completed_tests++;
        }
    }

    ConsoleOutput::printSummary(completed_tests, output_file_);
}

void TestRunner::runTest(const Test& test, const Dataset& dataset) {
    auto instance = InstanceLoader::load(dataset.path);
    if (!instance) {
        std::cerr << "[ERROR] Failed to load: " << dataset.path << "\n";
        return;
    }

    if (config_.global.show_progress) {
        std::cout << "  Dataset: " << dataset.name
                  << " (n=" << instance->size << ")\n";
    }

    Timer timer;
    Result result = SolverFactory::execute(test, *instance, config_.global.random_seed);
    result.execution_time = timer.elapsedMs();

    result.test_name = test.name;
    result.instance_name = dataset.name;
    result.instance_type = dataset.type;
    result.instance_size = instance->size;
    result.method_name = test.solver + "::" + test.variant;

    if (dataset.optimal) {
        result.optimal_value = static_cast<double>(*dataset.optimal);
    } else if (instance->optimal_length) {
        result.optimal_value = *instance->optimal_length;
    }

    if (instance->optimal_tour) {
        result.optimal_tour = *instance->optimal_tour;
    }

    calculateErrors(result);
    saveResult(result);

    if (config_.global.show_progress) {
        ConsoleOutput::printResult(result, dataset, test, *instance);
    }
}

void TestRunner::calculateErrors(Result& result) const {
    if (result.optimal_value > 0 && std::isfinite(result.optimal_value) &&
        std::isfinite(result.found_value) &&
        result.found_value < std::numeric_limits<double>::infinity()) {
        result.absolute_error = result.found_value - result.optimal_value;
        result.relative_error = result.absolute_error / result.optimal_value;
        result.relative_error_percent = result.relative_error * 100.0;
    }
}

void TestRunner::saveResult(const Result& result) {
    ResultWriter::appendResult(output_file_, result);
}

} // namespace tsp
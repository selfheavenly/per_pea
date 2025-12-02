//
// Created by Kamil Sobierajski on 02/12/2025.
//

#include "aco_solver.h"
#include <algorithm>
#include <numeric>
#include <chrono>
#include <cmath>
#include <iostream>

namespace tsp {

// ==================== Ant Methods ====================

void ACOSolver::Ant::reset(int n, int start_city) {
    tour.clear();
    tour.reserve(n);
    visited.assign(n, false);
    tour_length = 0.0;
    current_city = start_city;
    tour.push_back(start_city);
    visited[start_city] = true;
}

void ACOSolver::Ant::visit(int city, double distance) {
    tour.push_back(city);
    visited[city] = true;
    tour_length += distance;
    current_city = city;
}

bool ACOSolver::Ant::hasVisited(int city) const {
    return visited[city];
}

std::vector<int> ACOSolver::Ant::getUnvisitedCities() const {
    std::vector<int> unvisited;
    for (size_t i = 0; i < visited.size(); ++i) {
        if (!visited[i]) {
            unvisited.push_back(static_cast<int>(i));
        }
    }
    return unvisited;
}

// ==================== Utility Methods ====================

std::string ACOSolver::getSchemeName(PheromoneUpdateScheme scheme) {
    switch (scheme) {
        case PheromoneUpdateScheme::CAS: return "CAS";
        case PheromoneUpdateScheme::DAS: return "DAS";
        case PheromoneUpdateScheme::QAS: return "QAS";
        default: return "UNKNOWN";
    }
}

PheromoneUpdateScheme ACOSolver::parseScheme(const std::string& name) {
    if (name == "cas" || name == "CAS") return PheromoneUpdateScheme::CAS;
    if (name == "das" || name == "DAS") return PheromoneUpdateScheme::DAS;
    if (name == "qas" || name == "QAS") return PheromoneUpdateScheme::QAS;
    return PheromoneUpdateScheme::CAS;  // Default
}

// ==================== ACO Core Methods ====================

void ACOSolver::initializePheromones(
    std::vector<std::vector<double>>& pheromones,
    int n,
    double initial_value
) {
    pheromones.assign(n, std::vector<double>(n, initial_value));
}

std::vector<std::vector<double>> ACOSolver::computeHeuristic(
    const TSPInstance& instance
) {
    int n = instance.size;
    std::vector<std::vector<double>> heuristic(n, std::vector<double>(n, 0.0));

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i != j && instance.distance_matrix[i][j] > 0) {
                heuristic[i][j] = 1.0 / instance.distance_matrix[i][j];
            }
        }
    }

    return heuristic;
}

int ACOSolver::selectNextCity(
    const Ant& ant,
    const TSPInstance& instance,
    const std::vector<std::vector<double>>& pheromones,
    const std::vector<std::vector<double>>& heuristic,
    double alpha,
    double beta,
    std::mt19937& rng
) {
    int current = ant.current_city;
    auto unvisited = ant.getUnvisitedCities();

    if (unvisited.empty()) {
        return -1;
    }

    // Calculate probabilities using α and β
    std::vector<double> probabilities;
    probabilities.reserve(unvisited.size());
    double sum = 0.0;

    for (int city : unvisited) {
        double pheromone = std::pow(pheromones[current][city], alpha);
        double heur = std::pow(heuristic[current][city], beta);
        double prob = pheromone * heur;
        probabilities.push_back(prob);
        sum += prob;
    }

    // Normalize probabilities
    if (sum > 0) {
        for (double& p : probabilities) {
            p /= sum;
        }
    } else {
        // Fallback to uniform distribution
        double uniform = 1.0 / unvisited.size();
        std::fill(probabilities.begin(), probabilities.end(), uniform);
    }

    // Roulette wheel selection
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double r = dist(rng);
    double cumulative = 0.0;

    for (size_t i = 0; i < unvisited.size(); ++i) {
        cumulative += probabilities[i];
        if (r <= cumulative) {
            return unvisited[i];
        }
    }

    return unvisited.back();
}

void ACOSolver::constructSolution(
    Ant& ant,
    const TSPInstance& instance,
    const std::vector<std::vector<double>>& pheromones,
    const std::vector<std::vector<double>>& heuristic,
    double alpha,
    double beta,
    std::mt19937& rng
) {
    int n = instance.size;

    // Visit all cities
    for (int step = 1; step < n; ++step) {
        int next_city = selectNextCity(ant, instance, pheromones, heuristic, alpha, beta, rng);

        if (next_city == -1) {
            break;
        }

        double distance = instance.distance_matrix[ant.current_city][next_city];
        ant.visit(next_city, distance);
    }

    // Return to start city
    if (ant.tour.size() == static_cast<size_t>(n)) {
        ant.tour_length += instance.distance_matrix[ant.current_city][ant.tour[0]];
    }
}

void ACOSolver::evaporatePheromones(
    std::vector<std::vector<double>>& pheromones,
    double rho
) {
    for (auto& row : pheromones) {
        for (double& pheromone : row) {
            pheromone *= (1.0 - rho);
        }
    }
}

void ACOSolver::depositPheromones(
    std::vector<std::vector<double>>& pheromones,
    const Ant& ant,
    double amount
) {
    for (size_t i = 0; i < ant.tour.size(); ++i) {
        int from = ant.tour[i];
        int to = ant.tour[(i + 1) % ant.tour.size()];
        pheromones[from][to] += amount;
        pheromones[to][from] += amount;  // Symmetric
    }
}

void ACOSolver::updatePheromones(
    std::vector<std::vector<double>>& pheromones,
    const std::vector<Ant>& ants,
    const Ant& best_ant,
    double rho,
    PheromoneUpdateScheme scheme
) {
    // Evaporate
    evaporatePheromones(pheromones, rho);

    // Deposit based on scheme
    switch (scheme) {
        case PheromoneUpdateScheme::CAS:
            // Only best ant deposits
            if (best_ant.tour_length < std::numeric_limits<double>::infinity()) {
                double amount = 1.0 / best_ant.tour_length;
                depositPheromones(pheromones, best_ant, amount);
            }
            break;

        case PheromoneUpdateScheme::DAS:
            // All ants deposit constant
            for (const auto& ant : ants) {
                if (ant.tour.size() == pheromones.size()) {
                    depositPheromones(pheromones, ant, 1.0);
                }
            }
            break;

        case PheromoneUpdateScheme::QAS:
            // All ants deposit Q/L_k
            for (const auto& ant : ants) {
                if (ant.tour.size() == pheromones.size() &&
                    ant.tour_length < std::numeric_limits<double>::infinity()) {
                    double amount = 1.0 / ant.tour_length;
                    depositPheromones(pheromones, ant, amount);
                }
            }
            break;
    }
}

// ==================== Main Solve Method ====================

ACOSolution ACOSolver::solve(
    const TSPInstance& instance,
    int timeout_seconds,
    double alpha,
    double beta,
    double rho,
    int num_ants,
    PheromoneUpdateScheme scheme,
    int seed
) {
    ACOSolution solution;
    solution.scheme_name = getSchemeName(scheme);

    int n = instance.size;

    // Set number of ants (default: m = n)
    if (num_ants <= 0) {
        num_ants = n;
    }

    // Initialize random number generator
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> start_city_dist(0, n - 1);

    // Initialize pheromones
    double initial_pheromone = 1.0 / n;
    std::vector<std::vector<double>> pheromones;
    initializePheromones(pheromones, n, initial_pheromone);

    // Compute heuristic (visibility η_ij = 1/d_ij)
    auto heuristic = computeHeuristic(instance);

    // Best solution tracking
    Ant global_best_ant;
    global_best_ant.tour_length = std::numeric_limits<double>::infinity();

    // Timing
    auto start_time = std::chrono::high_resolution_clock::now();
    auto timeout_duration = std::chrono::seconds(timeout_seconds);

    // Statistics
    int iterations_without_improvement = 0;
    const int MAX_STAGNATION = 100;

    int iteration = 0;
    while (true) {
        // Check timeout
        auto current_time = std::chrono::high_resolution_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(
                current_time - start_time) >= timeout_duration) {
            solution.timeout = true;
            break;
        }

        // Construct solutions with m ants
        std::vector<Ant> ants(num_ants);
        Ant iteration_best_ant;
        iteration_best_ant.tour_length = std::numeric_limits<double>::infinity();

        double iteration_total_length = 0.0;
        int valid_tours = 0;

        for (int k = 0; k < num_ants; ++k) {
            int start_city = start_city_dist(rng);
            ants[k].reset(n, start_city);

            constructSolution(ants[k], instance, pheromones, heuristic, alpha, beta, rng);

            if (ants[k].tour.size() == static_cast<size_t>(n)) {
                iteration_total_length += ants[k].tour_length;
                valid_tours++;

                if (ants[k].tour_length < iteration_best_ant.tour_length) {
                    iteration_best_ant = ants[k];
                }
            }
        }

        // Update global best
        if (iteration_best_ant.tour_length < global_best_ant.tour_length) {
            global_best_ant = iteration_best_ant;
            solution.best_iteration = iteration;
            iterations_without_improvement = 0;
        } else {
            iterations_without_improvement++;
        }

        // Calculate average tour length
        if (valid_tours > 0) {
            solution.avg_tour_length = iteration_total_length / valid_tours;
        }

        // Update pheromones
        updatePheromones(pheromones, ants, global_best_ant, rho, scheme);

        iteration++;
        solution.iterations = iteration;

        // Stagnation check
        if (iterations_without_improvement >= MAX_STAGNATION) {
            solution.stagnation_count = iterations_without_improvement;
            break;
        }
    }

    // Set final solution
    solution.tour = global_best_ant.tour;
    solution.cost = global_best_ant.tour_length;

    return solution;
}

} // namespace tsp
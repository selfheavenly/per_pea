//
// Created by Kamil Sobierajski on 02/12/2025.
//

#include "aco_solver.h"
#include "nearest_neighbor_solver.h" // Używamy Twojego istniejącego solvera!
#include <algorithm>
#include <numeric>
#include <chrono>
#include <cmath>
#include <iostream>
#include <ranges> // C++20/23 ranges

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

std::vector<int> ACOSolver::Ant::getUnvisitedCities() const {
    std::vector<int> unvisited;
    unvisited.reserve(visited.size() - tour.size());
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
        case PheromoneUpdateScheme::CAS: return "CAS (Cycle - Offline)";
        case PheromoneUpdateScheme::DAS: return "DAS (Density - Online)";
        case PheromoneUpdateScheme::QAS: return "QAS (Quantity - Online)";
        default: return "UNKNOWN";
    }
}

PheromoneUpdateScheme ACOSolver::parseScheme(const std::string& name) {
    std::string n = name;
    std::ranges::transform(n, n.begin(), ::tolower);

    if (n == "cas") return PheromoneUpdateScheme::CAS;
    if (n == "das") return PheromoneUpdateScheme::DAS;
    if (n == "qas") return PheromoneUpdateScheme::QAS;
    return PheromoneUpdateScheme::CAS;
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
                // Eta (Visibility) = 1 / c_ij (zgodnie ze slajdem)
                heuristic[i][j] = 1.0 / instance.distance_matrix[i][j];
            }
        }
    }

    return heuristic;
}

int ACOSolver::selectNextCity(
    const Ant& ant,
    const std::vector<std::vector<double>>& pheromones,
    const std::vector<std::vector<double>>& heuristic,
    double alpha,
    double beta,
    std::mt19937& rng
) {
    int current = ant.current_city;
    auto unvisited = ant.getUnvisitedCities();

    if (unvisited.empty()) return -1;

    std::vector<double> probabilities;
    probabilities.reserve(unvisited.size());
    double sum = 0.0;

    for (int city : unvisited) {
        double tau = pheromones[current][city];
        double eta = heuristic[current][city];

        double p_tau = std::pow(tau, alpha);
        double p_eta = std::pow(eta, beta);

        double prob = p_tau * p_eta;
        probabilities.push_back(prob);
        sum += prob;
    }

    if (sum > 0.0) {
        for (double& p : probabilities) p /= sum;
    } else {
        double uniform = 1.0 / unvisited.size();
        std::fill(probabilities.begin(), probabilities.end(), uniform);
    }

    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double r = dist(rng);
    double cumulative = 0.0;

    for (size_t i = 0; i < unvisited.size(); ++i) {
        cumulative += probabilities[i];
        if (r <= cumulative) return unvisited[i];
    }

    return unvisited.back();
}

void ACOSolver::updatePheromoneOnEdge(
    bool is_symmetric,
    std::vector<std::vector<double>>& pheromones,
    int u,
    int v,
    double amount
) {
    pheromones[u][v] += amount;
    if (is_symmetric) {
        pheromones[v][u] += amount;
    }
}

void ACOSolver::constructSolution(
    Ant& ant,
    const TSPInstance& instance,
    std::vector<std::vector<double>>& pheromones,
    const std::vector<std::vector<double>>& heuristic,
    double alpha,
    double beta,
    PheromoneUpdateScheme scheme,
    double Q,
    std::mt19937& rng
) {
    int n = instance.size;
    bool is_symmetric = (instance.type == "TSP");

    for (int step = 1; step < n; ++step) {
        int next_city = selectNextCity(ant, pheromones, heuristic, alpha, beta, rng);
        if (next_city == -1) break;

        double distance = instance.distance_matrix[ant.current_city][next_city];
        int from = ant.current_city;
        int to = next_city;

        ant.visit(to, distance);

        // Online Update (DAS/QAS)
        if (scheme == PheromoneUpdateScheme::DAS) {
            updatePheromoneOnEdge(is_symmetric, pheromones, from, to, Q);
        }
        else if (scheme == PheromoneUpdateScheme::QAS) {
            double deposit = (distance > 1e-9) ? (Q / distance) : Q;
            updatePheromoneOnEdge(is_symmetric, pheromones, from, to, deposit);
        }
    }

    if (ant.tour.size() == static_cast<size_t>(n)) {
        int start = ant.tour[0];
        int end = ant.tour.back();
        double return_dist = instance.distance_matrix[end][start];
        ant.tour_length += return_dist;

        if (scheme == PheromoneUpdateScheme::DAS) {
            updatePheromoneOnEdge(is_symmetric, pheromones, end, start, Q);
        }
        else if (scheme == PheromoneUpdateScheme::QAS) {
             double deposit = (return_dist > 1e-9) ? (Q / return_dist) : Q;
             updatePheromoneOnEdge(is_symmetric, pheromones, end, start, deposit);
        }
    }
}

void ACOSolver::evaporatePheromones(
    std::vector<std::vector<double>>& pheromones,
    double rho,
    double min_pheromone
) {
    for (auto& row : pheromones) {
        for (double& p : row) {
            p *= (1.0 - rho);
            if (p < min_pheromone) p = min_pheromone;
        }
    }
}

void ACOSolver::depositPheromonesCAS(
    bool is_symmetric,
    std::vector<std::vector<double>>& pheromones,
    const std::vector<Ant>& ants,
    double Q
) {
    for (const auto& ant : ants) {
        if (ant.tour.size() != pheromones.size()) continue;

        double contribution = Q / ant.tour_length;

        for (size_t i = 0; i < ant.tour.size(); ++i) {
            int u = ant.tour[i];
            int v = ant.tour[(i + 1) % ant.tour.size()];

            pheromones[u][v] += contribution;
            if (is_symmetric) {
                pheromones[v][u] += contribution;
            }
        }
    }
}

void ACOSolver::updatePheromonesGlobal(
    bool is_symmetric,
    std::vector<std::vector<double>>& pheromones,
    const std::vector<Ant>& ants,
    double rho,
    PheromoneUpdateScheme scheme,
    double Q
) {
    evaporatePheromones(pheromones, rho);

    if (scheme == PheromoneUpdateScheme::CAS) {
        depositPheromonesCAS(is_symmetric, pheromones, ants, Q);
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
    int seed,
    double Q_param
) {
    ACOSolution solution;
    solution.scheme_name = getSchemeName(scheme);

    bool is_symmetric = (instance.type == "TSP");

    int n = instance.size;
    if (num_ants <= 0) num_ants = n;

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> start_city_dist(0, n - 1);

    // === INICJALIZACJA TAU_0 (Z wykorzystaniem MultiStart NN) ===
    // Wzór: tau_0 = m / C_nn

    // Używamy wersji MultiStart, aby znaleźć najlepsze możliwe przybliżenie C_nn
    // To da nam lepszy punkt startowy dla feromonów (tau_0)
    double c_nn = NearestNeighborSolver::solveMultiStart(instance).cost;

    // Zabezpieczenie (gdyby c_nn wyszło 0 lub inf)
    double initial_pheromone = (c_nn > 1e-9 && c_nn < std::numeric_limits<double>::infinity())
                             ? (static_cast<double>(num_ants) / c_nn)
                             : (1.0 / n);

    std::vector<std::vector<double>> pheromones;
    initializePheromones(pheromones, n, initial_pheromone);

    auto heuristic = computeHeuristic(instance);

    Ant global_best_ant;
    global_best_ant.tour_length = std::numeric_limits<double>::infinity();

    auto start_time = std::chrono::high_resolution_clock::now();
    auto timeout_duration = std::chrono::seconds(timeout_seconds);

    int iterations_without_improvement = 0;
    const int MAX_STAGNATION = n * 2 + 640; // Dla większych instancji 2 * n, dla mniejszych relatywnie więcej

    int iteration = 0;
    while (true) {
        auto current_time = std::chrono::high_resolution_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(current_time - start_time) >= timeout_duration) {
            solution.timeout = true;
            break;
        }

        std::vector<Ant> ants(num_ants);
        Ant iteration_best_ant;
        iteration_best_ant.tour_length = std::numeric_limits<double>::infinity();

        double iteration_total_length = 0.0;
        int valid_tours = 0;

        for (int k = 0; k < num_ants; ++k) {
            int start_city = start_city_dist(rng);
            ants[k].reset(n, start_city);

            constructSolution(ants[k], instance, pheromones, heuristic, alpha, beta, scheme, Q_param, rng);

            if (ants[k].tour.size() == static_cast<size_t>(n)) {
                iteration_total_length += ants[k].tour_length;
                valid_tours++;

                if (ants[k].tour_length < iteration_best_ant.tour_length) {
                    iteration_best_ant = ants[k];
                }
            }
        }

        if (iteration_best_ant.tour_length < global_best_ant.tour_length) {
            global_best_ant = iteration_best_ant;
            solution.best_iteration = iteration;
            iterations_without_improvement = 0;
        } else {
            iterations_without_improvement++;
        }

        if (valid_tours > 0) {
            solution.avg_tour_length = iteration_total_length / valid_tours;
        }

        updatePheromonesGlobal(is_symmetric, pheromones, ants, rho, scheme, Q_param);

        iteration++;
        solution.iterations = iteration;

        if (iterations_without_improvement >= MAX_STAGNATION) {
            solution.stagnation_count = iterations_without_improvement;
            break;
        }
    }

    solution.tour = global_best_ant.tour;
    solution.cost = global_best_ant.tour_length;

    return solution;
}

} // namespace tsp
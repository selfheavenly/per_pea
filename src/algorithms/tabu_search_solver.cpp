//
// Created by Kamil Sobierajski on 15/11/2025.
//

#include "tabu_search_solver.h"
#include "nearest_neighbor_solver.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

namespace tsp {

std::vector<int> TabuSearch::getInitialSolution(const TSPInstance& instance) {
    auto nn_sol = NearestNeighborSolver::solveDefault(instance);
    return nn_sol.tour;
}

double TabuSearch::calculateCost(const std::vector<int>& tour, const TSPInstance& instance) {
    if (tour.empty()) return std::numeric_limits<double>::infinity();

    double cost = 0.0;
    for (size_t i = 0; i < tour.size() - 1; ++i) {
        cost += instance.distance_matrix[tour[i]][tour[i + 1]];
    }
    cost += instance.distance_matrix[tour.back()][tour[0]];
    return cost;
}

double TabuSearch::calculate2OptDelta(const std::vector<int>& tour, int i, int j, const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());

    // Poprzednik i
    const int a = tour[(i - 1 + n) % n];
    const int b = tour[i];
    const int c = tour[j];
    // Następnik j
    const int d = tour[(j + 1) % n];

    const double removed = instance.distance_matrix[a][b] + instance.distance_matrix[c][d];
    const double added   = instance.distance_matrix[a][c] + instance.distance_matrix[b][d];

    return added - removed;
}

void TabuSearch::apply2Opt(std::vector<int>& tour, int i, int j) {
    std::reverse(tour.begin() + i, tour.begin() + j + 1);
}

uint64_t TabuSearch::hashMove(int i, int j) {
    return (static_cast<uint64_t>(std::min(i, j)) << 32) | static_cast<uint64_t>(std::max(i, j));
}

bool TabuSearch::isTabu(uint64_t move_hash, const std::vector<TabuEntry>& tabu_list, int current_iter) {
    for (const auto& entry : tabu_list) {
        if (entry.hash == move_hash && entry.expires_at > current_iter) {
            return true;
        }
    }
    return false;
}

void TabuSearch::addToTabu(std::vector<TabuEntry>& tabu_list, uint64_t move_hash, int current_iter, int tenure) {
    tabu_list.erase(
        std::remove_if(tabu_list.begin(), tabu_list.end(),
                      [current_iter](const TabuEntry& e) { return e.expires_at <= current_iter; }),
        tabu_list.end()
    );

    tabu_list.push_back({move_hash, current_iter + tenure});
}

TabuSearchSolution TabuSearch::solve(
    const TSPInstance& instance,
    int timeout_seconds,
    int tabu_tenure,
    int max_iterations,
    bool use_aspiration,
    int tenure_variation
) {
    TabuSearchSolution result;
    auto start_time = std::chrono::high_resolution_clock::now();

    int n = instance.size;
    if (tabu_tenure <= 0) {
        tabu_tenure = std::max(5, n / 2);
    }
    if (max_iterations <= 0) {
        max_iterations = std::min(10000, n * n * 10);
    }

    std::vector<int> current_tour = getInitialSolution(instance);
    double current_cost = calculateCost(current_tour, instance);

    std::vector<int> best_tour = current_tour;
    double best_cost = current_cost;

    std::vector<TabuEntry> tabu_list;
    tabu_list.reserve(tabu_tenure * 2);

    int iteration = 0;
    int moves_evaluated = 0;
    int tabu_overrides = 0;
    int stagnation_counter = 0;
    const int stagnation_threshold = std::max(50, n);

    while (iteration < max_iterations) {
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();
        if (elapsed >= timeout_seconds) {
            result.timeout = true;
            break;
        }

        Move best_move(-1, -1, std::numeric_limits<double>::infinity());
        bool aspiration_applied = false;

        for (int i = 1; i < n - 1; ++i) {
            for (int j = i + 2; j < n; ++j) {

                moves_evaluated++;
                double delta = calculate2OptDelta(current_tour, i, j, instance);
                uint64_t move_hash = hashMove(i, j);
                bool is_tabu_move = isTabu(move_hash, tabu_list, iteration);

                if (!is_tabu_move) {
                    if (delta < best_move.delta) {
                        best_move = Move(i, j, delta);
                    }
                } else if (use_aspiration) {
                    double new_cost = current_cost + delta;
                    if (new_cost < best_cost) {
                        if (delta < best_move.delta) {
                            best_move = Move(i, j, delta);
                            aspiration_applied = true;
                        }
                    }
                }
            }
        }

        if (best_move.i == -1) {
            break;
        }

        apply2Opt(current_tour, best_move.i, best_move.j);
        current_cost += best_move.delta;

        int actual_tenure = tabu_tenure;
        if (tenure_variation > 0) {
            int variation = (std::rand() % (2 * tenure_variation + 1)) - tenure_variation;
            actual_tenure = std::max(2, tabu_tenure + variation);
        }

        uint64_t move_hash = hashMove(best_move.i, best_move.j);

        addToTabu(tabu_list, move_hash, iteration, actual_tenure);

        if (aspiration_applied) {
            tabu_overrides++;
        }

        if (current_cost < best_cost - 1e-9) {
            best_cost = current_cost;
            best_tour = current_tour;
            stagnation_counter = 0;
        } else {
            stagnation_counter++;
        }

        if (stagnation_counter >= stagnation_threshold) {
            tabu_list.clear();
            stagnation_counter = 0;
        }

        iteration++;
    }

    result.tour = best_tour;
    result.cost = best_cost;
    result.iterations = iteration;
    result.moves_evaluated = moves_evaluated;
    result.tabu_overrides = tabu_overrides;

    return result;
}

} // namespace tsp
//
// Nearest Neighbor TSP Solvers Implementation
//

#include "nearest_neighbor_solver.h"
#include <algorithm>
#include <cmath>

namespace tsp {

// Epsilon for floating point comparison
constexpr double EPSILON = 1e-9;

void NearestNeighborSolver::greedyTour(const TSPInstance& instance, int start,
                                      std::vector<int>& tour, double& cost) {
    std::vector<bool> visited(instance.size, false);
    tour.clear();
    tour.push_back(start);
    visited[start] = true;
    cost = 0.0;

    int current = start;
    for (int step = 1; step < instance.size; ++step) {
        int nearest = -1;
        double min_dist = std::numeric_limits<double>::infinity();

        // Find nearest unvisited city
        for (int i = 0; i < instance.size; ++i) {
            if (!visited[i]) {
                double dist = instance.distance_matrix[current][i];
                if (dist < min_dist) {
                    min_dist = dist;
                    nearest = i;
                }
            }
        }

        if (nearest != -1) {
            tour.push_back(nearest);
            visited[nearest] = true;
            cost += min_dist;
            current = nearest;
        }
    }

    // Return to start
    cost += instance.distance_matrix[current][start];
}

// Helper struct for branching
struct BranchState {
    std::vector<int> path;
    std::vector<bool> visited;
    double cost;
};

// Recursive helper for branching greedy
static void exploreBranch(const TSPInstance& instance,
                         int start,
                         BranchState& state,
                         std::vector<int>& best_tour,
                         double& best_cost,
                         long long& branches) {
    branches++;

    // Complete tour?
    if (state.path.size() == static_cast<size_t>(instance.size)) {
        double total = state.cost + instance.distance_matrix[state.path.back()][start];
        if (total < best_cost) {
            best_cost = total;
            best_tour = state.path;
        }
        return;
    }

    int current = state.path.back();

    // Find all unvisited cities with their distances
    std::vector<std::pair<double, int>> candidates;
    for (int i = 0; i < instance.size; ++i) {
        if (!state.visited[i]) {
            candidates.push_back({instance.distance_matrix[current][i], i});
        }
    }

    if (candidates.empty()) return;

    // Sort to find minimum
    std::sort(candidates.begin(), candidates.end());
    double min_dist = candidates[0].first;

    // Count ties (cities with same minimum distance)
    int tie_count = 0;
    for (const auto& [dist, city] : candidates) {
        if (std::abs(dist - min_dist) <= EPSILON) {
            tie_count++;
        } else {
            break;
        }
    }

    // If only one minimum, just take it (no branching needed)
    if (tie_count == 1) {
        int next_city = candidates[0].second;
        state.path.push_back(next_city);
        state.visited[next_city] = true;
        state.cost += min_dist;
        exploreBranch(instance, start, state, best_tour, best_cost, branches);
        return;
    }

    // Branch on all tied cities
    for (int i = 0; i < tie_count; ++i) {
        int next_city = candidates[i].second;

        // Create new state for branch
        BranchState new_state;
        new_state.path = state.path;
        new_state.path.push_back(next_city);
        new_state.visited = state.visited;
        new_state.visited[next_city] = true;
        new_state.cost = state.cost + candidates[i].first;

        exploreBranch(instance, start, new_state, best_tour, best_cost, branches);
    }
}

void NearestNeighborSolver::branchingGreedy(const TSPInstance& instance, int start,
                                           std::vector<int>& best_tour, double& best_cost,
                                           long long& branches) {
    // Initialize
    BranchState initial;
    initial.path.push_back(start);
    initial.visited.resize(instance.size, false);
    initial.visited[start] = true;
    initial.cost = 0.0;

    exploreBranch(instance, start, initial, best_tour, best_cost, branches);
}

NearestNeighborSolution NearestNeighborSolver::solveDefault(const TSPInstance& instance) {
    NearestNeighborSolution solution;
    greedyTour(instance, 0, solution.tour, solution.cost);
    solution.iterations = 1;
    return solution;
}

NearestNeighborSolution NearestNeighborSolver::solveBranching(const TSPInstance& instance) {
    NearestNeighborSolution solution;
    branchingGreedy(instance, 0, solution.tour, solution.cost, solution.branches_explored);
    solution.iterations = 1;
    return solution;
}

NearestNeighborSolution NearestNeighborSolver::solveMultiStart(const TSPInstance& instance) {
    NearestNeighborSolution solution;

    // Try starting from each city
    for (int start = 0; start < instance.size; ++start) {
        std::vector<int> tour;
        double cost;
        greedyTour(instance, start, tour, cost);
        solution.iterations++;

        if (cost < solution.cost) {
            solution.cost = cost;
            solution.tour = tour;
        }
    }

    return solution;
}

NearestNeighborSolution NearestNeighborSolver::solveMultiStartBranching(const TSPInstance& instance) {
    NearestNeighborSolution solution;

    // Try starting from each city with branching on ties
    for (int start = 0; start < instance.size; ++start) {
        std::vector<int> tour;
        double cost = std::numeric_limits<double>::infinity();
        long long branches = 0;

        branchingGreedy(instance, start, tour, cost, branches);
        solution.iterations++;
        solution.branches_explored += branches;

        if (cost < solution.cost) {
            solution.cost = cost;
            solution.tour = tour;
        }
    }

    return solution;
}

} // namespace tsp
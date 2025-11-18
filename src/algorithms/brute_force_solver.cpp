//
// Brute Force TSP Solvers Implementation
//

#include "brute_force_solver.h"

namespace tsp {

BruteForceSolution BruteForceSolver::solveDFS(const TSPInstance& instance, int timeout_sec) {
    BruteForceSolution solution;
    // CRITICAL FIX: Initialize to infinity so first tour can be stored
    solution.cost = std::numeric_limits<double>::infinity();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    bool timed_out = false;

    DFSState state;
    state.path.push_back(0); // Start from city 0
    state.visited.resize(instance.size, false);
    state.visited[0] = true;
    state.cost = 0.0;

    dfsRecursive(instance, state, solution, deadline, timed_out);
    solution.timeout = timed_out;

    return solution;
}

void BruteForceSolver::dfsRecursive(const TSPInstance& instance,
                                   DFSState& state,
                                   BruteForceSolution& best,
                                   const std::chrono::steady_clock::time_point& deadline,
                                   bool& timed_out) {
    // Check timeout
    if (std::chrono::steady_clock::now() >= deadline) {
        timed_out = true;
        return;
    }

    best.nodes_explored++;

    // If all cities visited, complete the tour
    if (state.path.size() == static_cast<size_t>(instance.size)) {
        int last = state.path.back();
        // CRITICAL FIX: Add return edge to start
        double total_cost = state.cost + instance.distance_matrix[last][0];

        // CRITICAL FIX: Update best inside the leaf node
        if (total_cost < best.cost) {
            best.cost = total_cost;
            best.tour = state.path;
        }
        return;
    }

    // Try each unvisited city
    int current = state.path.back();
    for (int next = 0; next < instance.size; ++next) {
        if (!state.visited[next]) {
            state.path.push_back(next);
            state.visited[next] = true;
            double old_cost = state.cost;
            state.cost += instance.distance_matrix[current][next];

            dfsRecursive(instance, state, best, deadline, timed_out);

            if (timed_out) return;

            // Backtrack
            state.cost = old_cost;
            state.visited[next] = false;
            state.path.pop_back();
        }
    }
}

BruteForceSolution BruteForceSolver::solveBFS(const TSPInstance& instance, int timeout_sec) {
    BruteForceSolution solution;
    // CRITICAL FIX: Initialize to infinity
    solution.cost = std::numeric_limits<double>::infinity();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);

    std::queue<BFSState> q;

    // Initialize with starting city
    BFSState initial;
    initial.path.push_back(0);
    initial.visited.resize(instance.size, false);
    initial.visited[0] = true;
    initial.cost = 0.0;
    q.push(initial);

    while (!q.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        BFSState current = q.front();
        q.pop();
        solution.nodes_explored++;

        // Complete tour?
        if (current.path.size() == static_cast<size_t>(instance.size)) {
            int last = current.path.back();
            // CRITICAL FIX: Add return edge
            double total_cost = current.cost + instance.distance_matrix[last][0];

            if (total_cost < solution.cost) {
                solution.cost = total_cost;
                solution.tour = current.path;
            }
            continue;
        }

        // Expand to unvisited cities
        int last_city = current.path.back();
        for (int next = 0; next < instance.size; ++next) {
            if (!current.visited[next]) {
                BFSState next_state;
                next_state.path = current.path;
                next_state.path.push_back(next);
                next_state.visited = current.visited;
                next_state.visited[next] = true;
                next_state.cost = current.cost + instance.distance_matrix[last_city][next];
                q.push(next_state);
            }
        }
    }

    return solution;
}

    BruteForceSolution BruteForceSolver::solveNextPermutation(const TSPInstance& instance, int timeout_sec) {
    BruteForceSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    if (instance.size == 0) {
        solution.cost = 0; // Or 0, depending on definition
        return solution;
    }
    if (instance.size == 1) {
        solution.cost = 0;
        solution.tour = {0};
        return solution;
    }

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);

    std::vector<int> perm;
    for (int i = 1; i < instance.size; ++i) {
        perm.push_back(i);
    }
    std::sort(perm.begin(), perm.end());

    do {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        solution.nodes_explored++;

        double cost = instance.distance_matrix[0][perm[0]];
        for (size_t i = 0; i < perm.size() - 1; ++i) {
            cost += instance.distance_matrix[perm[i]][perm[i + 1]];
        }
        cost += instance.distance_matrix[perm.back()][0];

        if (cost < solution.cost) {
            solution.cost = cost;
            solution.tour = {0};
            solution.tour.insert(solution.tour.end(), perm.begin(), perm.end());
        }

    } while (std::next_permutation(perm.begin(), perm.end()));

    return solution;
}

} // namespace tsp
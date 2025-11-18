//
// Branch and Bound TSP Solvers Implementation - IMPROVED
//

#include "branch_and_bound_solver.h"
#include <algorithm>
#include <vector>
#include <limits>

namespace tsp {

// ============================================================================
// LOWER BOUND IMPLEMENTATIONS
// ============================================================================

double BranchAndBoundSolver::calculateSimpleLowerBound(
    const TSPInstance& instance,
    const std::vector<int>& path,
    const std::vector<bool>& visited,
    double current_cost) {

    double bound = current_cost;
    int n = instance.size;

    if (path.size() >= static_cast<size_t>(n)) {
        return bound;
    }

    // 1. Minimum edge from current city to any unvisited city
    if (!path.empty()) {
        int last = path.back();
        double min_out = std::numeric_limits<double>::infinity();
        for (int i = 0; i < n; ++i) {
            if (!visited[i]) {
                min_out = std::min(min_out, instance.distance_matrix[last][i]);
            }
        }
        if (std::isfinite(min_out)) {
            bound += min_out;
        }
    }

    // 2. Minimum edge from any unvisited city back to start
    double min_return = std::numeric_limits<double>::infinity();
    for (int i = 0; i < n; ++i) {
        if (!visited[i]) {
            min_return = std::min(min_return, instance.distance_matrix[i][0]);
        }
    }
    if (std::isfinite(min_return)) {
        bound += min_return;
    }

    return bound;
}

double BranchAndBoundSolver::calculateMSTLowerBound(
    const TSPInstance& instance,
    const std::vector<int>& path,
    const std::vector<bool>& visited,
    double current_cost) {

    double bound = current_cost;
    int n = instance.size;

    if (path.size() >= static_cast<size_t>(n)) {
        return bound;
    }

    // Collect unvisited cities
    std::vector<int> unvisited;
    for (int i = 0; i < n; ++i) {
        if (!visited[i]) {
            unvisited.push_back(i);
        }
    }

    if (unvisited.empty()) {
        return bound;
    }

    // Add minimum edge from current city to unvisited
    if (!path.empty()) {
        int last = path.back();
        double min_out = std::numeric_limits<double>::infinity();
        for (int city : unvisited) {
            min_out = std::min(min_out, instance.distance_matrix[last][city]);
        }
        bound += min_out;
    }

    // Add minimum edge from unvisited back to start
    double min_return = std::numeric_limits<double>::infinity();
    for (int city : unvisited) {
        min_return = std::min(min_return, instance.distance_matrix[city][0]);
    }
    bound += min_return;

    // Compute MST of unvisited cities using Prim's algorithm
    if (unvisited.size() > 1) {
        std::vector<bool> in_mst(n, false);
        std::vector<double> min_edge(n, std::numeric_limits<double>::infinity());

        // Start MST from first unvisited city
        int start = unvisited[0];
        in_mst[start] = true;

        // Initialize edges from start
        for (int city : unvisited) {
            if (city != start) {
                min_edge[city] = instance.distance_matrix[start][city];
            }
        }

        // Build MST
        double mst_cost = 0.0;
        for (size_t i = 1; i < unvisited.size(); ++i) {
            // Find minimum edge to add to MST
            double min_cost = std::numeric_limits<double>::infinity();
            int min_city = -1;

            for (int city : unvisited) {
                if (!in_mst[city] && min_edge[city] < min_cost) {
                    min_cost = min_edge[city];
                    min_city = city;
                }
            }

            if (min_city == -1) break;

            // Add to MST
            in_mst[min_city] = true;
            mst_cost += min_cost;

            // Update edges
            for (int city : unvisited) {
                if (!in_mst[city]) {
                    min_edge[city] = std::min(min_edge[city],
                                             instance.distance_matrix[min_city][city]);
                }
            }
        }

        bound += mst_cost;
    }

    return bound;
}

double BranchAndBoundSolver::calculateLowerBound(
    const TSPInstance& instance,
    const std::vector<int>& path,
    const std::vector<bool>& visited,
    double current_cost,
    const std::string& type) {

    if (type == "mst") {
        return calculateMSTLowerBound(instance, path, visited, current_cost);
    } else if (type == "assignment") {
        // Assignment problem lower bound not implemented - fall back to MST
        return calculateMSTLowerBound(instance, path, visited, current_cost);
    } else {
        // Default to simple heuristic
        return calculateSimpleLowerBound(instance, path, visited, current_cost);
    }
}

// ============================================================================
// DFS IMPLEMENTATIONS
// ============================================================================

void BranchAndBoundSolver::dfsRecursive(
    const TSPInstance& instance,
    DFSNode& node,
    BranchAndBoundSolution& solution,
    double& upper_bound,
    bool use_lower_bound,
    const std::string& lower_bound_type,
    const std::chrono::steady_clock::time_point& deadline,
    bool& timed_out) {

    if (std::chrono::steady_clock::now() >= deadline) {
        timed_out = true;
        return;
    }

    solution.nodes_explored++;

    // Prune if lower bound exceeds upper bound
    if (use_lower_bound && node.lower_bound >= upper_bound) {
        solution.nodes_pruned++;
        return;
    }

    // Complete tour?
    if (node.path.size() == static_cast<size_t>(instance.size)) {
        int last = node.path.back();
        double total_cost = node.cost + instance.distance_matrix[last][0];

        if (total_cost < upper_bound) {
            upper_bound = total_cost;
            solution.cost = total_cost;
            solution.tour = node.path;
        }
        return;
    }

    // Expand to unvisited cities
    int current = node.path.back();
    for (int next = 0; next < instance.size; ++next) {
        if (!node.visited[next]) {
            double edge_cost = instance.distance_matrix[current][next];
            double new_cost = node.cost + edge_cost;

            // Prune based on cost alone
            if (new_cost >= upper_bound) {
                solution.nodes_pruned++;
                continue;
            }

            // Backtracking: modify in-place
            node.path.push_back(next);
            node.visited[next] = true;
            double old_cost = node.cost;
            double old_bound = node.lower_bound;
            node.cost = new_cost;

            if (use_lower_bound) {
                node.lower_bound = calculateLowerBound(instance, node.path,
                                                       node.visited, node.cost,
                                                       lower_bound_type);
            }

            dfsRecursive(instance, node, solution, upper_bound, use_lower_bound,
                        lower_bound_type, deadline, timed_out);

            if (timed_out) return;

            // Backtrack
            node.cost = old_cost;
            node.lower_bound = old_bound;
            node.visited[next] = false;
            node.path.pop_back();
        }
    }
}

BranchAndBoundSolution BranchAndBoundSolver::solveDFSUpper(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    bool timed_out = false;
    double upper_bound = initial_upper;

    DFSNode root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = 0.0;

    dfsRecursive(instance, root, solution, upper_bound, false, "simple", deadline, timed_out);
    solution.timeout = timed_out;

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveDFSBounds(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper,
    const std::string& lower_bound_type) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    bool timed_out = false;
    double upper_bound = initial_upper;

    DFSNode root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = calculateLowerBound(instance, root.path, root.visited, 0.0, lower_bound_type);

    dfsRecursive(instance, root, solution, upper_bound, true, lower_bound_type, deadline, timed_out);
    solution.timeout = timed_out;

    return solution;
}

// ============================================================================
// BFS IMPLEMENTATIONS (with bitmask for memory efficiency)
// ============================================================================

std::vector<int> BranchAndBoundSolver::reconstructPath(
    const std::vector<CompactNode>& nodes,
    int final_idx) {

    std::vector<int> path;
    int idx = final_idx;

    while (idx != -1) {
        path.push_back(nodes[idx].last_city);
        idx = nodes[idx].parent_idx;
    }

    std::reverse(path.begin(), path.end());
    return path;
}

BranchAndBoundSolution BranchAndBoundSolver::solveBFSUpper(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    if (instance.size > 64) {
        // Bitmask only supports up to 64 cities
        solution.timeout = true;
        return solution;
    }

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::queue<CompactNode> q;
    std::vector<CompactNode> all_nodes;  // For path reconstruction

    CompactNode root;
    root.visited_mask = 1ULL << 0;  // Mark city 0 as visited
    root.last_city = 0;
    root.cost = 0.0;
    root.lower_bound = 0.0;
    root.parent_idx = -1;

    q.push(root);
    all_nodes.push_back(root);

    while (!q.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        CompactNode current = q.front();
        q.pop();
        solution.nodes_explored++;

        if (current.cost >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        // Count visited cities
        int visited_count = __builtin_popcountll(current.visited_mask);

        if (visited_count == instance.size) {
            double total_cost = current.cost + instance.distance_matrix[current.last_city][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = reconstructPath(all_nodes, all_nodes.size() - 1);
            }
            continue;
        }

        // Expand to unvisited cities
        int current_parent_idx = all_nodes.size() - 1;

        for (int next = 0; next < instance.size; ++next) {
            if (!(current.visited_mask & (1ULL << next))) {
                double new_cost = current.cost + instance.distance_matrix[current.last_city][next];

                if (new_cost < upper_bound) {
                    CompactNode next_node;
                    next_node.visited_mask = current.visited_mask | (1ULL << next);
                    next_node.last_city = next;
                    next_node.cost = new_cost;
                    next_node.lower_bound = new_cost;
                    next_node.parent_idx = current_parent_idx;

                    q.push(next_node);
                    all_nodes.push_back(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveBFSBounds(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper,
    const std::string& lower_bound_type) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    if (instance.size > 64) {
        solution.timeout = true;
        return solution;
    }

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::queue<CompactNode> q;
    std::vector<CompactNode> all_nodes;

    // Helper to convert mask to visited vector
    auto mask_to_visited = [&instance](uint64_t mask) {
        std::vector<bool> visited(instance.size, false);
        for (int i = 0; i < instance.size; ++i) {
            if (mask & (1ULL << i)) {
                visited[i] = true;
            }
        }
        return visited;
    };

    // Helper to reconstruct path from mask
    auto mask_to_path = [&](uint64_t mask, int last) {
        std::vector<int> path;
        path.push_back(0);  // Always start at 0
        // This is simplified - proper reconstruction would need parent tracking
        for (int i = 1; i < instance.size; ++i) {
            if ((mask & (1ULL << i)) && i != last) {
                path.push_back(i);
            }
        }
        if (last != 0) {
            path.push_back(last);
        }
        return path;
    };

    CompactNode root;
    root.visited_mask = 1ULL << 0;
    root.last_city = 0;
    root.cost = 0.0;

    std::vector<bool> visited_vec = mask_to_visited(root.visited_mask);
    std::vector<int> path_vec = {0};
    root.lower_bound = calculateLowerBound(instance, path_vec, visited_vec, 0.0, lower_bound_type);
    root.parent_idx = -1;

    q.push(root);
    all_nodes.push_back(root);

    while (!q.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        CompactNode current = q.front();
        q.pop();
        solution.nodes_explored++;

        if (current.lower_bound >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        int visited_count = __builtin_popcountll(current.visited_mask);

        if (visited_count == instance.size) {
            double total_cost = current.cost + instance.distance_matrix[current.last_city][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = reconstructPath(all_nodes, all_nodes.size() - 1);
            }
            continue;
        }

        int current_parent_idx = all_nodes.size() - 1;

        for (int next = 0; next < instance.size; ++next) {
            if (!(current.visited_mask & (1ULL << next))) {
                CompactNode next_node;
                next_node.visited_mask = current.visited_mask | (1ULL << next);
                next_node.last_city = next;
                next_node.cost = current.cost + instance.distance_matrix[current.last_city][next];
                next_node.parent_idx = current_parent_idx;

                // Calculate lower bound
                std::vector<bool> vis = mask_to_visited(next_node.visited_mask);
                std::vector<int> pth = mask_to_path(next_node.visited_mask, next);
                next_node.lower_bound = calculateLowerBound(instance, pth, vis,
                                                           next_node.cost, lower_bound_type);

                if (next_node.lower_bound < upper_bound) {
                    q.push(next_node);
                    all_nodes.push_back(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

// ============================================================================
// PRIORITY QUEUE IMPLEMENTATIONS (best-first search with bitmask)
// ============================================================================

BranchAndBoundSolution BranchAndBoundSolver::solveLowestCostUpper(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    if (instance.size > 64) {
        solution.timeout = true;
        return solution;
    }

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::priority_queue<CompactNode, std::vector<CompactNode>, std::greater<CompactNode>> pq;
    std::vector<CompactNode> all_nodes;

    CompactNode root;
    root.visited_mask = 1ULL << 0;
    root.last_city = 0;
    root.cost = 0.0;
    root.lower_bound = 0.0;
    root.parent_idx = -1;

    pq.push(root);
    all_nodes.push_back(root);

    while (!pq.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        CompactNode current = pq.top();
        pq.pop();
        solution.nodes_explored++;

        if (current.cost >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        int visited_count = __builtin_popcountll(current.visited_mask);

        if (visited_count == instance.size) {
            double total_cost = current.cost + instance.distance_matrix[current.last_city][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = reconstructPath(all_nodes, all_nodes.size() - 1);
            }
            continue;
        }

        int current_parent_idx = all_nodes.size() - 1;

        for (int next = 0; next < instance.size; ++next) {
            if (!(current.visited_mask & (1ULL << next))) {
                double new_cost = current.cost + instance.distance_matrix[current.last_city][next];

                if (new_cost < upper_bound) {
                    CompactNode next_node;
                    next_node.visited_mask = current.visited_mask | (1ULL << next);
                    next_node.last_city = next;
                    next_node.cost = new_cost;
                    next_node.lower_bound = new_cost;
                    next_node.parent_idx = current_parent_idx;

                    pq.push(next_node);
                    all_nodes.push_back(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveLowestCostBounds(
    const TSPInstance& instance,
    int timeout_sec,
    double initial_upper,
    const std::string& lower_bound_type) {

    BranchAndBoundSolution solution;
    solution.cost = std::numeric_limits<double>::infinity();

    if (instance.size > 64) {
        solution.timeout = true;
        return solution;
    }

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::priority_queue<CompactNode, std::vector<CompactNode>, std::greater<CompactNode>> pq;
    std::vector<CompactNode> all_nodes;

    auto mask_to_visited = [&instance](uint64_t mask) {
        std::vector<bool> visited(instance.size, false);
        for (int i = 0; i < instance.size; ++i) {
            if (mask & (1ULL << i)) visited[i] = true;
        }
        return visited;
    };

    auto mask_to_path = [&](uint64_t mask, int last) {
        std::vector<int> path;
        path.push_back(0);
        for (int i = 1; i < instance.size; ++i) {
            if ((mask & (1ULL << i)) && i != last) {
                path.push_back(i);
            }
        }
        if (last != 0) path.push_back(last);
        return path;
    };

    CompactNode root;
    root.visited_mask = 1ULL << 0;
    root.last_city = 0;
    root.cost = 0.0;

    std::vector<bool> visited_vec = mask_to_visited(root.visited_mask);
    std::vector<int> path_vec = {0};
    root.lower_bound = calculateLowerBound(instance, path_vec, visited_vec, 0.0, lower_bound_type);
    root.parent_idx = -1;

    pq.push(root);
    all_nodes.push_back(root);

    while (!pq.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        CompactNode current = pq.top();
        pq.pop();
        solution.nodes_explored++;

        if (current.lower_bound >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        int visited_count = __builtin_popcountll(current.visited_mask);

        if (visited_count == instance.size) {
            double total_cost = current.cost + instance.distance_matrix[current.last_city][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = reconstructPath(all_nodes, all_nodes.size() - 1);
            }
            continue;
        }

        int current_parent_idx = all_nodes.size() - 1;

        for (int next = 0; next < instance.size; ++next) {
            if (!(current.visited_mask & (1ULL << next))) {
                CompactNode next_node;
                next_node.visited_mask = current.visited_mask | (1ULL << next);
                next_node.last_city = next;
                next_node.cost = current.cost + instance.distance_matrix[current.last_city][next];
                next_node.parent_idx = current_parent_idx;

                std::vector<bool> vis = mask_to_visited(next_node.visited_mask);
                std::vector<int> pth = mask_to_path(next_node.visited_mask, next);
                next_node.lower_bound = calculateLowerBound(instance, pth, vis,
                                                           next_node.cost, lower_bound_type);

                if (next_node.lower_bound < upper_bound) {
                    pq.push(next_node);
                    all_nodes.push_back(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

} // namespace tsp
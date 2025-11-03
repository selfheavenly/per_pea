//
// Branch and Bound TSP Solvers Implementation
//

#include "branch_and_bound_solver.h"
#include <algorithm>

namespace tsp {

double BranchAndBoundSolver::calculateLowerBound(const TSPInstance& instance,
                                                 const std::vector<int>& path,
                                                 const std::vector<bool>& visited,
                                                 double current_cost) {
    double bound = current_cost;

    // For each unvisited city, add minimum outgoing edge
    for (int i = 0; i < instance.size; ++i) {
        if (!visited[i] || (i == 0 && path.size() < static_cast<size_t>(instance.size))) {
            double min_edge = std::numeric_limits<double>::infinity();
            for (int j = 0; j < instance.size; ++j) {
                if (i != j) {
                    min_edge = std::min(min_edge, instance.distance_matrix[i][j]);
                }
            }
            bound += min_edge;
        }
    }

    // Add edge from last city in path to closest unvisited
    if (!path.empty() && path.size() < static_cast<size_t>(instance.size)) {
        int last = path.back();
        double min_next = std::numeric_limits<double>::infinity();
        for (int i = 0; i < instance.size; ++i) {
            if (!visited[i]) {
                min_next = std::min(min_next, instance.distance_matrix[last][i]);
            }
        }
        bound += min_next;
    }

    return bound;
}

void BranchAndBoundSolver::dfsRecursive(const TSPInstance& instance,
                                       Node& node,
                                       BranchAndBoundSolution& solution,
                                       double& upper_bound,
                                       bool use_lower_bound,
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

            node.path.push_back(next);
            node.visited[next] = true;
            double old_cost = node.cost;
            double old_bound = node.lower_bound;
            node.cost = new_cost;

            if (use_lower_bound) {
                node.lower_bound = calculateLowerBound(instance, node.path, node.visited, node.cost);
            }

            dfsRecursive(instance, node, solution, upper_bound, use_lower_bound, deadline, timed_out);

            if (timed_out) return;

            node.cost = old_cost;
            node.lower_bound = old_bound;
            node.visited[next] = false;
            node.path.pop_back();
        }
    }
}

BranchAndBoundSolution BranchAndBoundSolver::solveDFSUpper(const TSPInstance& instance,
                                                           int timeout_sec,
                                                           double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    bool timed_out = false;
    double upper_bound = initial_upper;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = 0.0;

    dfsRecursive(instance, root, solution, upper_bound, false, deadline, timed_out);
    solution.timeout = timed_out;

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveDFSBounds(const TSPInstance& instance,
                                                            int timeout_sec,
                                                            double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    bool timed_out = false;
    double upper_bound = initial_upper;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = calculateLowerBound(instance, root.path, root.visited, 0.0);

    dfsRecursive(instance, root, solution, upper_bound, true, deadline, timed_out);
    solution.timeout = timed_out;

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveBFSUpper(const TSPInstance& instance,
                                                           int timeout_sec,
                                                           double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::queue<Node> q;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    q.push(root);

    while (!q.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        Node current = q.front();
        q.pop();
        solution.nodes_explored++;

        if (current.cost >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        if (current.path.size() == static_cast<size_t>(instance.size)) {
            int last = current.path.back();
            double total_cost = current.cost + instance.distance_matrix[last][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = current.path;
            }
            continue;
        }

        int last = current.path.back();
        for (int next = 0; next < instance.size; ++next) {
            if (!current.visited[next]) {
                double new_cost = current.cost + instance.distance_matrix[last][next];
                if (new_cost < upper_bound) {
                    Node next_node;
                    next_node.path = current.path;
                    next_node.path.push_back(next);
                    next_node.visited = current.visited;
                    next_node.visited[next] = true;
                    next_node.cost = new_cost;
                    q.push(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveBFSBounds(const TSPInstance& instance,
                                                            int timeout_sec,
                                                            double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::queue<Node> q;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = calculateLowerBound(instance, root.path, root.visited, 0.0);
    q.push(root);

    while (!q.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        Node current = q.front();
        q.pop();
        solution.nodes_explored++;

        if (current.lower_bound >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        if (current.path.size() == static_cast<size_t>(instance.size)) {
            int last = current.path.back();
            double total_cost = current.cost + instance.distance_matrix[last][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = current.path;
            }
            continue;
        }

        int last = current.path.back();
        for (int next = 0; next < instance.size; ++next) {
            if (!current.visited[next]) {
                Node next_node;
                next_node.path = current.path;
                next_node.path.push_back(next);
                next_node.visited = current.visited;
                next_node.visited[next] = true;
                next_node.cost = current.cost + instance.distance_matrix[last][next];
                next_node.lower_bound = calculateLowerBound(instance, next_node.path,
                                                           next_node.visited, next_node.cost);

                if (next_node.lower_bound < upper_bound) {
                    q.push(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveLowestCostUpper(const TSPInstance& instance,
                                                                  int timeout_sec,
                                                                  double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = root.cost;
    pq.push(root);

    while (!pq.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        Node current = pq.top();
        pq.pop();
        solution.nodes_explored++;

        if (current.cost >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        if (current.path.size() == static_cast<size_t>(instance.size)) {
            int last = current.path.back();
            double total_cost = current.cost + instance.distance_matrix[last][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = current.path;
            }
            continue;
        }

        int last = current.path.back();
        for (int next = 0; next < instance.size; ++next) {
            if (!current.visited[next]) {
                double new_cost = current.cost + instance.distance_matrix[last][next];
                if (new_cost < upper_bound) {
                    Node next_node;
                    next_node.path = current.path;
                    next_node.path.push_back(next);
                    next_node.visited = current.visited;
                    next_node.visited[next] = true;
                    next_node.cost = new_cost;
                    next_node.lower_bound = new_cost;
                    pq.push(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

BranchAndBoundSolution BranchAndBoundSolver::solveLowestCostBounds(const TSPInstance& instance,
                                                                   int timeout_sec,
                                                                   double initial_upper) {
    BranchAndBoundSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    double upper_bound = initial_upper;

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    Node root;
    root.path.push_back(0);
    root.visited.resize(instance.size, false);
    root.visited[0] = true;
    root.cost = 0.0;
    root.lower_bound = calculateLowerBound(instance, root.path, root.visited, 0.0);
    pq.push(root);

    while (!pq.empty()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            solution.timeout = true;
            break;
        }

        Node current = pq.top();
        pq.pop();
        solution.nodes_explored++;

        if (current.lower_bound >= upper_bound) {
            solution.nodes_pruned++;
            continue;
        }

        if (current.path.size() == static_cast<size_t>(instance.size)) {
            int last = current.path.back();
            double total_cost = current.cost + instance.distance_matrix[last][0];

            if (total_cost < upper_bound) {
                upper_bound = total_cost;
                solution.cost = total_cost;
                solution.tour = current.path;
            }
            continue;
        }

        int last = current.path.back();
        for (int next = 0; next < instance.size; ++next) {
            if (!current.visited[next]) {
                Node next_node;
                next_node.path = current.path;
                next_node.path.push_back(next);
                next_node.visited = current.visited;
                next_node.visited[next] = true;
                next_node.cost = current.cost + instance.distance_matrix[last][next];
                next_node.lower_bound = calculateLowerBound(instance, next_node.path,
                                                           next_node.visited, next_node.cost);

                if (next_node.lower_bound < upper_bound) {
                    pq.push(next_node);
                } else {
                    solution.nodes_pruned++;
                }
            }
        }
    }

    return solution;
}

} // namespace tsp
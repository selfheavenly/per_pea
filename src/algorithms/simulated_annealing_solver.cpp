//
// Created by Kamil Sobierajski on 15/11/2025.
//

#include "simulated_annealing_solver.h"
#include "nearest_neighbor_solver.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <random>

namespace tsp {

std::vector<int> SimulatedAnnealing::getInitialSolution(const TSPInstance& instance) {
    auto nn_sol = NearestNeighborSolver::solveDefault(instance);
    return nn_sol.tour;
}

double SimulatedAnnealing::calculateCost(const std::vector<int>& tour, const TSPInstance& instance) {
    if (tour.empty()) return std::numeric_limits<double>::infinity();

    double cost = 0.0;
    for (size_t i = 0; i < tour.size() - 1; ++i) {
        cost += instance.distance_matrix[tour[i]][tour[i + 1]];
    }
    cost += instance.distance_matrix[tour.back()][tour[0]];
    return cost;
}

double SimulatedAnnealing::calculate2OptDelta(const std::vector<int>& tour, int i, int j, const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());
    const int a = tour[(i - 1 + n) % n];
    const int b = tour[i];
    const int c = tour[j];
    const int d = tour[(j + 1) % n];

    const double removed = instance.distance_matrix[a][b] + instance.distance_matrix[c][d];
    const double added   = instance.distance_matrix[a][c] + instance.distance_matrix[b][d];
    return added - removed;
}

void SimulatedAnnealing::apply2Opt(std::vector<int>& tour, int i, int j) {
    std::reverse(tour.begin() + i, tour.begin() + j + 1);
}

double SimulatedAnnealing::estimateInitialTemperature(
    const TSPInstance& instance,
    const std::vector<int>& initial_tour,
    std::mt19937& rng,
    double acceptance_probability
) {
    // Próbkujemy losowe ruchy i zbieramy delty dla gorszych ruchów
    const int sample_size = std::min(200, instance.size * instance.size / 4);
    std::vector<double> positive_deltas;
    positive_deltas.reserve(sample_size);

    std::vector<int> tour = initial_tour;
    int n = tour.size();

    for (int s = 0; s < sample_size; ++s) {
        Move move = getRandomMove(n, rng);
        double delta = calculate2OptDelta(tour, move.i, move.j, instance);

        if (delta > 0) {
            positive_deltas.push_back(delta);
        }

        // Wykonaj ruch aby zwiększyć różnorodność próbkowania
        if (s % 10 == 0 && delta < 0) {
            apply2Opt(tour, move.i, move.j);
        }
    }

    if (positive_deltas.empty()) {
        // Fallback: jeśli nie ma gorszych ruchów, użyj średniej odległości
        double avg_distance = 0.0;
        int count = 0;
        for (int i = 0; i < instance.size; ++i) {
            for (int j = i + 1; j < instance.size; ++j) {
                avg_distance += instance.distance_matrix[i][j];
                count++;
            }
        }
        return (avg_distance / count) * 2.0;
    }

    // Średnia z dodatnich delt
    double avg_delta = 0.0;
    for (double d : positive_deltas) {
        avg_delta += d;
    }
    avg_delta /= positive_deltas.size();

    // T0 = -avg_delta / ln(P_accept)
    // gdzie P_accept to prawdopodobieństwo akceptacji gorszego ruchu na start
    // Dla P_accept = 0.8: ln(0.8) ≈ -0.223
    double T0 = -avg_delta / std::log(acceptance_probability);

    return T0;
}

SimulatedAnnealing::Move SimulatedAnnealing::getRandomMove(int n, std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(0, n - 1);

    int i = dist(rng);
    int j = dist(rng);

    // Upewnij się że i < j i są oddalone o co najmniej 2
    if (i > j) std::swap(i, j);
    if (j - i < 2) {
        j = (j + 2) % n;
        if (i > j) std::swap(i, j);
    }

    // Unikaj końcówki cyklu (0, n-1)
    if (i == 0 && j == n - 1) {
        j = n - 2;
    }

    return Move(i, j, 0.0);
}

bool SimulatedAnnealing::acceptMove(double delta, double temperature, std::mt19937& rng) {
    if (delta < 0) {
        return true; // Zawsze akceptuj lepszy ruch
    }

    // Metropolis: exp(-delta/T) > rand(0,1)
    double probability = std::exp(-delta / temperature);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    return dist(rng) < probability;
}

double SimulatedAnnealing::updateTemperature(
    double current_temp,
    double initial_temp,
    int iteration,
    CoolingScheme scheme,
    double alpha
) {
    switch (scheme) {
        case CoolingScheme::GEOMETRIC:
            // T = T * alpha (klasyczny geometryczny)
            return current_temp * alpha;

        case CoolingScheme::LINEAR:
            // T = T0 - alpha * k
            return std::max(0.0, initial_temp - alpha * iteration);

        case CoolingScheme::LOGARITHMIC:
            // T = T0 / (1 + alpha * ln(1 + k))
            return initial_temp / (1.0 + alpha * std::log(1.0 + iteration));

        case CoolingScheme::EXPONENTIAL:
            // T = T0 * exp(-alpha * k)
            return initial_temp * std::exp(-alpha * iteration);

        default:
            return current_temp * alpha;
    }
}

std::string SimulatedAnnealing::getCoolingSchemeString(CoolingScheme scheme) {
    switch (scheme) {
        case CoolingScheme::GEOMETRIC: return "geometric";
        case CoolingScheme::LINEAR: return "linear";
        case CoolingScheme::LOGARITHMIC: return "logarithmic";
        case CoolingScheme::EXPONENTIAL: return "exponential";
        default: return "unknown";
    }
}

SimulatedAnnealingSolution SimulatedAnnealing::solve(
    const TSPInstance& instance,
    int timeout_seconds,
    CoolingScheme scheme,
    double initial_temp,
    double alpha,
    double min_temp,
    int iterations_per_temp,
    int random_seed
) {
    SimulatedAnnealingSolution result;
    auto start_time = std::chrono::high_resolution_clock::now();

    std::mt19937 rng(random_seed);
    int n = instance.size;

    // Domyślne parametry zależne od rozmiaru problemu
    if (iterations_per_temp <= 0) {
        iterations_per_temp = std::max(100, n * 2);
    }

    // Rozwiązanie startowe
    std::vector<int> current_tour = getInitialSolution(instance);
    double current_cost = calculateCost(current_tour, instance);

    // Najlepsze rozwiązanie
    std::vector<int> best_tour = current_tour;
    double best_cost = current_cost;

    // Wyznacz temperaturę początkową jeśli nie podano
    double temperature;
    if (initial_temp <= 0) {
        temperature = estimateInitialTemperature(instance, current_tour, rng, 0.8);
    } else {
        temperature = initial_temp;
    }

    result.initial_temperature = temperature;

    int total_iterations = 0;
    int accepted_moves = 0;
    int rejected_moves = 0;
    int worse_accepted = 0;
    int temp_iterations = 0;

    while (temperature > min_temp) {
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();

        if (elapsed >= timeout_seconds) {
            result.timeout = true;
            break;
        }

        // Iteracje przy danej temperaturze
        for (int i = 0; i < iterations_per_temp; ++i) {
            // Generuj losowy ruch 2-opt
            Move move = getRandomMove(n, rng);
            move.delta = calculate2OptDelta(current_tour, move.i, move.j, instance);

            // Decyzja o akceptacji
            if (acceptMove(move.delta, temperature, rng)) {
                apply2Opt(current_tour, move.i, move.j);
                current_cost += move.delta;
                accepted_moves++;

                if (move.delta > 0) {
                    worse_accepted++;
                }

                // Aktualizuj najlepsze rozwiązanie
                if (current_cost < best_cost - 1e-9) {
                    best_cost = current_cost;
                    best_tour = current_tour;
                }
            } else {
                rejected_moves++;
            }

            total_iterations++;
        }

        // Schładzanie
        temperature = updateTemperature(temperature, result.initial_temperature,
                                       temp_iterations, scheme, alpha);
        temp_iterations++;
    }

    result.tour = best_tour;
    result.cost = best_cost;
    result.iterations = total_iterations;
    result.accepted_moves = accepted_moves;
    result.rejected_moves = rejected_moves;
    result.worse_accepted = worse_accepted;
    result.final_temperature = temperature;

    return result;
}

} // namespace tsp
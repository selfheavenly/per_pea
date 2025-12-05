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
#include <iostream>

namespace tsp {

std::vector<int> SimulatedAnnealing::getInitialSolution(const TSPInstance& instance) {
    auto nn_sol = NearestNeighborSolver::solveMultiStart(instance);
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

// Uproszczona delta dla TSP (symetrycznego) - liczy tylko brzegi
double SimulatedAnnealing::calculate2OptDeltaTSP(const std::vector<int>& tour, int i, int j,
                                                  const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());

    const int prev_i = (i - 1 + n) % n;
    const int next_j = (j + 1) % n;

    const int a = tour[prev_i];
    const int b = tour[i];
    const int c = tour[j];
    const int d = tour[next_j];

    // Dla TSP symetrycznego wystarczy sprawdzić brzegi
    const double removed = instance.distance_matrix[a][b] + instance.distance_matrix[c][d];
    const double added   = instance.distance_matrix[a][c] + instance.distance_matrix[b][d];

    return added - removed;
}

// Pełna delta dla ATSP - liczy WSZYSTKIE krawędzie w odwracanym segmencie
double SimulatedAnnealing::calculate2OptDeltaATSP(const std::vector<int>& tour, int i, int j,
                                                   const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());

    // Oblicz koszt PRZED odwróceniem segmentu [i, j]
    double old_cost = 0.0;

    // Krawędź wchodząca do segmentu: (i-1) -> i
    const int prev_i = (i - 1 + n) % n;
    old_cost += instance.distance_matrix[tour[prev_i]][tour[i]];

    // Wszystkie krawędzie WEWNĄTRZ segmentu: i -> i+1 -> ... -> j
    for (int k = i; k < j; ++k) {
        old_cost += instance.distance_matrix[tour[k]][tour[k + 1]];
    }

    // Krawędź wychodząca z segmentu: j -> (j+1)
    const int next_j = (j + 1) % n;
    old_cost += instance.distance_matrix[tour[j]][tour[next_j]];

    // Oblicz koszt PO odwróceniu segmentu [i, j]
    double new_cost = 0.0;

    // Krawędź wchodząca: (i-1) -> j (bo j jest teraz pierwszy w odwróconym)
    new_cost += instance.distance_matrix[tour[prev_i]][tour[j]];

    // Wszystkie krawędzie WEWNĄTRZ są teraz ODWRÓCONE: j -> j-1 -> ... -> i
    for (int k = j; k > i; --k) {
        new_cost += instance.distance_matrix[tour[k]][tour[k - 1]];
    }

    // Krawędź wychodząca: i -> (j+1) (bo i jest teraz ostatni w odwróconym)
    new_cost += instance.distance_matrix[tour[i]][tour[next_j]];

    return new_cost - old_cost;
}

void SimulatedAnnealing::apply2Opt(std::vector<int>& tour, int i, int j) {
    std::reverse(tour.begin() + i, tour.begin() + j + 1);
}

double SimulatedAnnealing::estimateInitialTemperature(
    const TSPInstance& instance,
    const std::vector<int>& initial_tour,
    std::mt19937& rng,
    double acceptance_probability,
    bool is_symmetric
) {
    // Próbkujemy losowe ruchy i zbieramy delty dla gorszych ruchów
    const int sample_size = std::min(200, instance.size * instance.size / 4);
    std::vector<double> positive_deltas;
    positive_deltas.reserve(sample_size);

    std::vector<int> tour = initial_tour;
    int n = tour.size();

    for (int s = 0; s < sample_size; ++s) {
        Move move = getRandomMove(n, rng);

        // Oblicz deltę zależnie od typu problemu
        double delta;
        if (is_symmetric) {
            delta = calculate2OptDeltaTSP(tour, move.i, move.j, instance);
        } else {
            delta = calculate2OptDeltaATSP(tour, move.i, move.j, instance);
        }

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
    if (n < 4) {
        // Za mało miast dla sensownego 2-opt
        return Move(0, 0, 0.0);
    }

    std::uniform_int_distribution<int> dist(0, n - 1);

    int i, j;
    int attempts = 0;

    do {
        i = dist(rng);
        j = dist(rng);

        // Upewnij się że i < j i są oddalone o co najmniej 2
        if (i > j) std::swap(i, j);

        attempts++;
    } while ((j - i < 2 || (i == 0 && j == n - 1)) && attempts < 100);

    // Fallback jeśli nie udało się w 100 próbach
    if (attempts >= 100 || j - i < 2) {
        i = 1;
        j = std::min(3, n - 1);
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

    // Wykryj typ problemu (TSP vs ATSP)
    bool is_symmetric = (instance.type == "TSP" || instance.type == "tsp");

    // Rozwiązanie startowe (Nearest Neighbor)
    std::vector<int> current_tour = getInitialSolution(instance);
    double current_cost = calculateCost(current_tour, instance);

    // Najlepsze rozwiązanie
    std::vector<int> best_tour = current_tour;
    double best_cost = current_cost;

    // Wyznacz temperaturę początkową jeśli nie podano
    double temperature;
    if (initial_temp <= 0) {
        temperature = estimateInitialTemperature(instance, current_tour, rng, 0.8, is_symmetric);
    } else {
        temperature = initial_temp;
    }

    result.initial_temperature = temperature;

    // Statystyki
    int total_iterations = 0;
    int accepted_moves = 0;
    int rejected_moves = 0;
    int worse_accepted = 0;
    int temp_iterations = 0;

    // Główna pętla Simulated Annealing
    while (temperature > min_temp) {
        // Sprawdź timeout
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

            // Oblicz deltę (TSP vs ATSP)
            if (is_symmetric) {
                move.delta = calculate2OptDeltaTSP(current_tour, move.i, move.j, instance);
            } else {
                move.delta = calculate2OptDeltaATSP(current_tour, move.i, move.j, instance);
            }

            // Decyzja o akceptacji (Metropolis)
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

    // Wypełnij wyniki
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
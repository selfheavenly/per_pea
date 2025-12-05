//
// Created by Kamil Sobierajski on 15/11/2025.
//

#include "tabu_search_solver.h"
#include "nearest_neighbor_solver.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <iostream>

namespace tsp {

std::vector<int> TabuSearch::getInitialSolution(const TSPInstance& instance) {
    auto nn_sol = NearestNeighborSolver::solveMultiStart(instance);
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

// Uproszczona delta dla TSP (symetrycznego) - liczy tylko brzegi
double TabuSearch::calculate2OptDeltaTSP(const std::vector<int>& tour, int i, int j,
                                         const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());

    const int prev_i = (i - 1 + n) % n;
    const int next_j = (j + 1) % n;

    const int a = tour[prev_i];
    const int b = tour[i];
    const int c = tour[j];
    const int d = tour[next_j];

    // Dla TSP - brzegi
    const double removed = instance.distance_matrix[a][b] + instance.distance_matrix[c][d];
    const double added   = instance.distance_matrix[a][c] + instance.distance_matrix[b][d];

    return added - removed;
}

// Pełna delta dla ATSP
double TabuSearch::calculate2OptDeltaATSP(const std::vector<int>& tour, int i, int j,
                                          const TSPInstance& instance) {
    const int n = static_cast<int>(tour.size());

    // Oblicz koszt PRZED odwróceniem segmentu [i, j]
    double old_cost = 0.0;

    // Krawędź wchodząca do segmentu: (i-1) -> i
    const int prev_i = (i - 1 + n) % n;
    old_cost += instance.distance_matrix[tour[prev_i]][tour[i]];

    // Wszystkie krawędzie WEWNĄTRZ segmentu
    for (int k = i; k < j; ++k) {
        old_cost += instance.distance_matrix[tour[k]][tour[k + 1]];
    }

    // Krawędź wychodząca z segmentu: j -> (j+1)
    const int next_j = (j + 1) % n;
    old_cost += instance.distance_matrix[tour[j]][tour[next_j]];

    // Oblicz koszt PO odwróceniu segmentu [i, j]
    double new_cost = 0.0;

    // Krawędź wchodząca: (i-1) -> j
    new_cost += instance.distance_matrix[tour[prev_i]][tour[j]];

    for (int k = j; k > i; --k) {
        new_cost += instance.distance_matrix[tour[k]][tour[k - 1]];
    }

    // Krawędź wychodząca: i -> (j+1)
    new_cost += instance.distance_matrix[tour[i]][tour[next_j]];

    return new_cost - old_cost;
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

void TabuSearch::addToTabu(std::vector<TabuEntry>& tabu_list, uint64_t move_hash, int current_iter, int tenure, int calculated_max_size) {
    // Usuń wygasłe wpisy (cleanup)
    tabu_list.erase(
        std::remove_if(tabu_list.begin(), tabu_list.end(),
                      [current_iter](const TabuEntry& e) { return e.expires_at <= current_iter; }),
        tabu_list.end()
    );

    // Dodaj nowy wpis
    tabu_list.push_back({move_hash, current_iter + tenure});

    // Egzekwowanie rozmiaru listy (FIFO)
    while (tabu_list.size() > static_cast<size_t>(calculated_max_size)) {
        tabu_list.erase(tabu_list.begin());
    }
}

TabuSearchSolution TabuSearch::solve(
    const TSPInstance& instance,
    int timeout_seconds,
    int tabu_tenure,
    int max_iterations,
    bool use_aspiration,
    int tenure_variation,
    double max_tabu_size, // Odbieramy jako double (mnożnik)
    int stagnation_threshold
) {
    TabuSearchSolution result;
    // Czas START
    auto start_time = std::chrono::high_resolution_clock::now();

    int n = instance.size;

    // --- AUTOMATYZACJA PARAMETRÓW ---

    // 1. Kadencja (Tenure)
    if (tabu_tenure <= 0) {
        // ZMIANA: Domyślnie sqrt(n), ale minimum 7
        tabu_tenure = std::max(7, static_cast<int>(std::sqrt(n)));
    }

    // 2. Limit Iteracji
    if (max_iterations <= 0) {
        max_iterations = std::min(10000, n * n * 10);
    }

    // 3. Stagnacja (Dywersyfikacja)
    if (stagnation_threshold <= 0) {
        stagnation_threshold = std::max(50, n); // Domyślna "cierpliwość"
    }

    // 4. Rozmiar Listy Tabu (NOWA LOGIKA LINIOWA)
    int calculated_max_size_limit;
    if (max_tabu_size < 0) {
        // Brak limitu (unlimited)
        calculated_max_size_limit = std::numeric_limits<int>::max();
    } else {
        // Liniowa zależność: mnożnik * N
        calculated_max_size_limit = static_cast<int>(max_tabu_size * n);
        // Zabezpieczenie: rozmiar min. 1, chyba że użytkownik podał 0
        if (calculated_max_size_limit < 1 && max_tabu_size > 1e-9) {
            calculated_max_size_limit = 1;
        }
    }

    // Wykryj typ problemu (TSP vs ATSP)
    bool is_symmetric = (instance.type == "TSP" || instance.type == "tsp");

    // Rozwiązanie początkowe (Nearest Neighbor)
    std::vector<int> current_tour = getInitialSolution(instance);
    double current_cost = calculateCost(current_tour, instance);

    // Najlepsze znalezione rozwiązanie
    std::vector<int> best_tour = current_tour;
    double best_cost = current_cost;

    // Lista tabu
    std::vector<TabuEntry> tabu_list;
    tabu_list.reserve(tabu_tenure * 2);

    // Statystyki i liczniki
    int iteration = 0;
    int moves_evaluated = 0;
    int tabu_overrides = 0;
    int stagnation_counter = 0;

    // Główna pętla Tabu Search
    while (iteration < max_iterations) {

        // Sprawdź timeout
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();
        if (elapsed >= timeout_seconds) {
            result.timeout = true;
            break;
        }

        // Znajdź najlepszy dopuszczalny ruch
        Move best_move(-1, -1, std::numeric_limits<double>::infinity());
        bool aspiration_applied = false;

        // Przeszukaj wszystkich sąsiadów (2-opt moves)
        for (int i = 1; i < n - 1; ++i) {
            for (int j = i + 2; j < n; ++j) {
                moves_evaluated++;

                // Oblicz deltę (TSP vs ATSP)
                double delta;
                if (is_symmetric) {
                    delta = calculate2OptDeltaTSP(current_tour, i, j, instance);
                } else {
                    delta = calculate2OptDeltaATSP(current_tour, i, j, instance);
                }

                uint64_t move_hash = hashMove(i, j);
                bool is_tabu_move = isTabu(move_hash, tabu_list, iteration);

                // Wybór ruchu: nie-tabu LUB aspiracja
                if (!is_tabu_move) {
                    // Ruch nie jest tabu - rozważ go
                    if (delta < best_move.delta) {
                        best_move = Move(i, j, delta);
                    }
                } else if (use_aspiration) {
                    // Ruch jest tabu, ale sprawdź kryterium aspiracji
                    double new_cost = current_cost + delta;
                    if (new_cost < best_cost) {
                        // Aspiracja: ruch prowadzi do nowego rekordu
                        if (delta < best_move.delta) {
                            best_move = Move(i, j, delta);
                            aspiration_applied = true;
                        }
                    }
                }
            }
        }

        // Jeśli nie ma żadnego dopuszczalnego ruchu - zakończ
        if (best_move.i == -1) {
            break;
        }

        // Wykonaj najlepszy znaleziony ruch
        apply2Opt(current_tour, best_move.i, best_move.j);
        current_cost += best_move.delta;

        // Dodaj ruch do listy tabu z losową wariacją tenure
        int actual_tenure = tabu_tenure;
        if (tenure_variation > 0) {
            int variation = (std::rand() % (2 * tenure_variation + 1)) - tenure_variation;
            actual_tenure = std::max(2, tabu_tenure + variation);
        }

        uint64_t move_hash = hashMove(best_move.i, best_move.j);
        // Przekazujemy obliczony, konkretny limit rozmiaru (calculated_max_size_limit)
        addToTabu(tabu_list, move_hash, iteration, actual_tenure, calculated_max_size_limit);

        if (aspiration_applied) {
            tabu_overrides++;
        }

        // Aktualizacja najlepszego rozwiązania
        if (current_cost < best_cost - 1e-9) {
            best_cost = current_cost;
            best_tour = current_tour;
            stagnation_counter = 0;
        } else {
            stagnation_counter++;
        }

        // Mechanizm dywersyfikacji: reset listy tabu po stagnacji
        if (stagnation_counter >= stagnation_threshold) {
            tabu_list.clear();
            stagnation_counter = 0;
        }

        iteration++;
    }

    // Wypełnij wyniki
    result.tour = best_tour;
    result.cost = best_cost;
    result.iterations = iteration;
    result.moves_evaluated = moves_evaluated;
    result.tabu_overrides = tabu_overrides;
    result.max_tabu_size = max_tabu_size;
    result.stagnation_threshold = stagnation_threshold;

    return result;
}

} // namespace tsp
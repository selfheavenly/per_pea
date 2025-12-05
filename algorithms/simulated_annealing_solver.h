//
// Created by Kamil Sobierajski on 15/11/2025.
//

#ifndef PEA_TSP_3_SIMULATED_ANNEALING_H
#define PEA_TSP_3_SIMULATED_ANNEALING_H

#include "../core/tsp_instance.h"
#include <vector>
#include <string>
#include <random>

namespace tsp {

enum class CoolingScheme {
    GEOMETRIC,      // T = T * alpha
    LINEAR,         // T = T0 - k * step
    LOGARITHMIC,    // T = T0 / (1 + alpha * log(1 + k))
    EXPONENTIAL     // T = T0 * exp(-alpha * k)
};

struct SimulatedAnnealingSolution {
    std::vector<int> tour;
    double cost = std::numeric_limits<double>::infinity();
    int iterations = 0;
    int accepted_moves = 0;
    int rejected_moves = 0;
    int worse_accepted = 0;
    double initial_temperature = 0.0;
    double final_temperature = 0.0;
    bool timeout = false;
};

class SimulatedAnnealing {
public:
    /**
     * Rozwiązuje TSP/ATSP używając Simulated Annealing z 2-opt neighborhood
     *
     * @param instance Instancja TSP (symetryczna lub asymetryczna)
     * @param timeout_seconds Maksymalny czas wykonania w sekundach
     * @param scheme Schemat schładzania (geometric/linear/logarithmic/exponential)
     * @param initial_temp Temperatura początkowa, -1 = auto estimation
     * @param alpha Parametr schładzania (dla geometric: 0.95-0.999)
     * @param min_temp Temperatura minimalna (warunek stopu)
     * @param iterations_per_temp Iteracji na temperaturę, -1 = auto (n*2)
     * @param random_seed Seed dla generatora liczb losowych
     * @return Struktura z najlepszym znalezionym rozwiązaniem
     */
    static SimulatedAnnealingSolution solve(
        const TSPInstance& instance,
        int timeout_seconds = 900,
        CoolingScheme scheme = CoolingScheme::GEOMETRIC,
        double initial_temp = -1.0,
        double alpha = 0.995,
        double min_temp = 0.01,
        int iterations_per_temp = -1,
        int random_seed = 42
    );

    static std::string getCoolingSchemeString(CoolingScheme scheme);

private:
    struct Move {
        int i;
        int j;
        double delta;

        Move(int i_, int j_, double d) : i(i_), j(j_), delta(d) {}
    };

    static std::vector<int> getInitialSolution(const TSPInstance& instance);
    static double calculateCost(const std::vector<int>& tour, const TSPInstance& instance);

    // Obliczanie delty dla 2-opt (różne dla TSP i ATSP)
    static double calculate2OptDeltaTSP(const std::vector<int>& tour, int i, int j,
                                       const TSPInstance& instance);
    static double calculate2OptDeltaATSP(const std::vector<int>& tour, int i, int j,
                                        const TSPInstance& instance);

    static void apply2Opt(std::vector<int>& tour, int i, int j);

    /**
     * Estymacja temperatury początkowej
     * T0 = -avg_delta / ln(P_accept_initial)
     * gdzie avg_delta to średnia różnica kosztów dla gorszych ruchów
     * P_accept_initial to prawdopodobieństwo akceptacji gorszego ruchu na start (np. 0.8)
     */
    static double estimateInitialTemperature(
        const TSPInstance& instance,
        const std::vector<int>& initial_tour,
        std::mt19937& rng,
        double acceptance_probability = 0.8,
        bool is_symmetric = true
    );

    static Move getRandomMove(int n, std::mt19937& rng);
    static bool acceptMove(double delta, double temperature, std::mt19937& rng);
    static double updateTemperature(
        double current_temp,
        double initial_temp,
        int iteration,
        CoolingScheme scheme,
        double alpha
    );
};

} // namespace tsp

#endif //PEA_TSP_3_SIMULATED_ANNEALING_H
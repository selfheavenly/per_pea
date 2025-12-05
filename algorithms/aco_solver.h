//
// Created by Kamil Sobierajski on 02/12/2025.
//

#ifndef PEA_TSP_3_ACO_SOLVER_H
#define PEA_TSP_3_ACO_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <random>
#include <limits>
#include <string>

namespace tsp {

    enum class PheromoneUpdateScheme {
        CAS,  // Cycle Ant System: Aktualizacja Offline, dTau = Q / L_total
        DAS,  // Density Ant System: Aktualizacja Online, dTau = Q
        QAS   // Quantity Ant System: Aktualizacja Online, dTau = Q / d_ij
    };

    struct ACOSolution {
        std::vector<int> tour;
        double cost = std::numeric_limits<double>::infinity();
        bool timeout = false;

        int iterations = 0;
        int best_iteration = 0;
        int stagnation_count = 0;
        double avg_tour_length = 0.0;

        std::string scheme_name;
    };

    class ACOSolver {
    public:
        static ACOSolution solve(
            const TSPInstance& instance,
            int timeout_seconds,
            double alpha,
            double beta,
            double rho,
            int num_ants,
            PheromoneUpdateScheme scheme,
            int seed,
            double Q_param = 100.0
        );

        static std::string getSchemeName(PheromoneUpdateScheme scheme);
        static PheromoneUpdateScheme parseScheme(const std::string& name);

    private:
        struct Ant {
            std::vector<int> tour;
            std::vector<bool> visited;
            double tour_length = 0.0;
            int current_city = 0;

            void reset(int n, int start_city);
            void visit(int city, double distance);
            std::vector<int> getUnvisitedCities() const;
        };

        static void initializePheromones(
            std::vector<std::vector<double>>& pheromones,
            int n,
            double initial_value
        );

        static std::vector<std::vector<double>> computeHeuristic(
            const TSPInstance& instance
        );

        // Usunąłem calculateNearestNeighborCost - używamy zewnętrznego solvera

        static void constructSolution(
            Ant& ant,
            const TSPInstance& instance,
            std::vector<std::vector<double>>& pheromones,
            const std::vector<std::vector<double>>& heuristic,
            double alpha,
            double beta,
            PheromoneUpdateScheme scheme,
            double Q,
            std::mt19937& rng
        );

        static int selectNextCity(
            const Ant& ant,
            const std::vector<std::vector<double>>& pheromones,
            const std::vector<std::vector<double>>& heuristic,
            double alpha,
            double beta,
            std::mt19937& rng
        );

        static void updatePheromonesGlobal(
            bool is_symmetric,
            std::vector<std::vector<double>>& pheromones,
            const std::vector<Ant>& ants,
            double rho,
            PheromoneUpdateScheme scheme,
            double Q
        );

        static void evaporatePheromones(
            std::vector<std::vector<double>>& pheromones,
            double rho,
            double min_pheromone = 1e-10
        );

        static void depositPheromonesCAS(
            bool is_symmetric,
            std::vector<std::vector<double>>& pheromones,
            const std::vector<Ant>& ants,
            double Q
        );

        static void updatePheromoneOnEdge(
            bool is_symmetric,
            std::vector<std::vector<double>>& pheromones,
            int u,
            int v,
            double amount
        );
    };

} // namespace tsp

#endif //PEA_TSP_3_ACO_SOLVER_H
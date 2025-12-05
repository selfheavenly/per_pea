#include "tsp_instance.h"

namespace tsp {

    double TSPInstance::calculateTourLength(const std::vector<int>& tour) const {
        double length = 0;
        if (tour.empty()) return 0.0;

        for (size_t i = 0; i < tour.size() - 1; i++) {
            length += distance_matrix[tour[i]][tour[i + 1]];
        }
        // Return to starting city
        length += distance_matrix[tour[tour.size() - 1]][tour[0]];
        return length;
    }

} // namespace tsp
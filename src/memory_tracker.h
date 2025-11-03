//
// Memory tracking utility
//

#ifndef PEA_TSP_2_MEMORY_TRACKER_H
#define PEA_TSP_2_MEMORY_TRACKER_H

#include <cstddef>

namespace tsp {

    /**
     * Track peak memory usage during algorithm execution
     */
    class MemoryTracker {
    public:
        MemoryTracker();
        ~MemoryTracker();

        // Get current memory usage in KB
        static size_t getCurrentMemoryKB();

        // Get peak memory usage since construction
        size_t getPeakMemoryKB() const;

        // Reset peak to current
        void reset();

    private:
        size_t baseline_kb_;
        size_t peak_kb_;

        void updatePeak();
    };

} // namespace tsp

#endif // PEA_TSP_2_MEMORY_TRACKER_H
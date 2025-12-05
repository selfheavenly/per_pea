#ifndef TSP_TIMER_H
#define TSP_TIMER_H

#include <chrono>

namespace tsp {

    /**
     * Simple high-resolution timer for benchmarking
     */
    class Timer {
    public:
        Timer() : start_(std::chrono::high_resolution_clock::now()) {}

        /**
         * Reset timer to current time
         */
        void reset() {
            start_ = std::chrono::high_resolution_clock::now();
        }

        /**
         * Get elapsed time in milliseconds
         * @return Elapsed time since construction or last reset
         */
        double elapsedMs() const {
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start_);
            return duration.count() / 1000.0;
        }

    private:
        std::chrono::high_resolution_clock::time_point start_;
    };

} // namespace tsp

#endif // TSP_TIMER_H
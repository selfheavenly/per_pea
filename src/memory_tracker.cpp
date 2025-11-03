//
// Memory tracking utility implementation
//

#include "memory_tracker.h"

#ifdef __APPLE__
#include <mach/mach.h>
#elif defined(__linux__)
#include <fstream>
#include <string>
#elif defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#endif

namespace tsp {

    size_t MemoryTracker::getCurrentMemoryKB() {
#ifdef __APPLE__
        struct task_basic_info info;
        mach_msg_type_number_t size = sizeof(info);
        kern_return_t kerr = task_info(mach_task_self(),
                                       TASK_BASIC_INFO,
                                       (task_info_t)&info,
                                       &size);
        if (kerr == KERN_SUCCESS) {
            return info.resident_size / 1024; // Convert bytes to KB
        }
        return 0;

#elif defined(__linux__)
        std::ifstream stat_stream("/proc/self/status");
        std::string line;
        while (std::getline(stat_stream, line)) {
            if (line.substr(0, 6) == "VmRSS:") {
                std::string mem_str = line.substr(6);
                return std::stoul(mem_str); // Already in KB
            }
        }
        return 0;

#elif defined(_WIN32)
        PROCESS_MEMORY_COUNTERS_EX pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(),
                                (PROCESS_MEMORY_COUNTERS*)&pmc,
                                sizeof(pmc))) {
            return pmc.WorkingSetSize / 1024; // Convert bytes to KB
                                }
        return 0;

#else
        return 0; // Unsupported platform
#endif
    }

    MemoryTracker::MemoryTracker() {
        baseline_kb_ = getCurrentMemoryKB();
        peak_kb_ = baseline_kb_;
    }

    MemoryTracker::~MemoryTracker() {
        updatePeak();
    }

    void MemoryTracker::updatePeak() {
        size_t current = getCurrentMemoryKB();
        if (current > peak_kb_) {
            peak_kb_ = current;
        }
    }

    size_t MemoryTracker::getPeakMemoryKB() const {
        return peak_kb_ - baseline_kb_;
    }

    void MemoryTracker::reset() {
        baseline_kb_ = getCurrentMemoryKB();
        peak_kb_ = baseline_kb_;
    }

} // namespace tsp
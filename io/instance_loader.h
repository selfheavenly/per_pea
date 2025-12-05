#ifndef TSP_INSTANCE_LOADER_H
#define TSP_INSTANCE_LOADER_H

#include "../core/tsp_instance.h"
#include <memory>
#include <string>

namespace tsp {

    /**
     * High-level loader that orchestrates instance loading
     * Can be extended to support multiple file formats
     */
    class InstanceLoader {
    public:
        /**
         * Load TSP instance from file
         * @param filepath Path to instance file
         * @return Unique pointer to loaded instance, or nullptr on failure
         */
        static std::unique_ptr<TSPInstance> load(const std::string& filepath);

    private:
        /**
         * Detect file format from extension or content
         * @param filepath Path to check
         * @return Format identifier
         */
        static std::string detectFormat(const std::string& filepath);
    };

} // namespace tsp

#endif // TSP_INSTANCE_LOADER_H
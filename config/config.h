#ifndef TSP_CONFIG_H
#define TSP_CONFIG_H

#include "config_types.h"
#include <unordered_map>

namespace tsp {

    class Config {
    public:
        GlobalConfig global;
        std::vector<Dataset> datasets;
        std::unordered_map<std::string, Dataset> dataset_map;
        std::vector<Test> tests;

        /**
         * Load configuration from YAML file
         * @param path Path to config file
         * @return Loaded configuration
         */
        static Config load(const std::string& path);

        /**
         * Print configuration summary to console
         */
        void print() const;
    };

} // namespace tsp

#endif // TSP_CONFIG_H
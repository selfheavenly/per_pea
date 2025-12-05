#ifndef TSP_YAML_PARSER_H
#define TSP_YAML_PARSER_H

#include "config_types.h"
#include <yaml-cpp/yaml.h>

namespace tsp {

    class Config; // Forward declaration

    /**
     * YAML parsing utilities for TSP configuration files
     */
    class YamlParser {
    public:
        /**
         * Parse YAML configuration file
         * @param path Path to YAML file
         * @return Parsed configuration
         * @throws std::runtime_error on parse errors
         */
        static Config parse(const std::string& path);

    private:
        static GlobalConfig parseGlobalConfig(const YAML::Node& root);
        static std::vector<Dataset> parseDatasets(const YAML::Node& root);
        static std::vector<Test> parseTests(const YAML::Node& root,
                                            const std::vector<Dataset>& datasets);

        static Dataset parseDataset(const YAML::Node& node);
        static Test parseTest(const YAML::Node& node,
                             const std::vector<Dataset>& datasets);

        [[noreturn]] static void throwError(const std::string& msg,
                                           const YAML::Mark& mark,
                                           const std::string& extra = "");
    };

} // namespace tsp

#endif // TSP_YAML_PARSER_H
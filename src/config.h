#pragma once

#include <string>
#include <vector>
#include <optional>

struct TargetConfig {
    std::string name;
    std::string browser;
    std::string args;
};

struct RuleConfig {
    std::string pattern;
    std::string target;
};

struct Config {
    std::vector<TargetConfig> targets;
    std::vector<RuleConfig> rules;
};

std::optional<Config> load_config(const std::string &path, std::string &err);

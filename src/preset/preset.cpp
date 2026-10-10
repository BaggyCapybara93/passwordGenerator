#include "preset/preset.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace {
struct PresetDefinition {
    std::optional<size_t> length;
    std::optional<int> num_passwords;
    std::optional<bool> unique;
    std::optional<bool> req_uppercase;
    std::optional<bool> req_lowercase;
    std::optional<bool> req_digits;
    std::optional<bool> req_special;
    std::optional<std::string> custom_chars;
    std::optional<std::string> exclude_chars;
    std::optional<bool> exclude_ambiguous;
    std::optional<double> min_entropy;
    std::optional<double> guesses_per_second;
};

std::string trim(std::string value) {
    const auto not_space = [](unsigned char character) { return !std::isspace(character); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::string normalize(std::string value) {
    value = trim(std::move(value));
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool parse_bool(const std::string& value, bool& result) {
    const std::string normalized = normalize(value);
    if (normalized == "true") {
        result = true;
        return true;
    }
    if (normalized == "false") {
        result = false;
        return true;
    }
    return false;
}

bool parse_size(const std::string& value, size_t& result) {
    try {
        if (value.empty() || value.front() == '-') return false;
        size_t parsed_length = 0;
        const unsigned long long parsed = std::stoull(value, &parsed_length);
        if (parsed_length != value.size() ||
            parsed > static_cast<unsigned long long>(std::numeric_limits<size_t>::max())) {
            return false;
        }
        result = static_cast<size_t>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parse_int(const std::string& value, int& result) {
    try {
        size_t parsed_length = 0;
        const long long parsed = std::stoll(value, &parsed_length);
        if (parsed_length != value.size() || parsed < std::numeric_limits<int>::min() ||
            parsed > std::numeric_limits<int>::max()) {
            return false;
        }
        result = static_cast<int>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parse_double(const std::string& value, double& result) {
    try {
        size_t parsed_length = 0;
        const double parsed = std::stod(value, &parsed_length);
        if (parsed_length != value.size() || !std::isfinite(parsed)) return false;
        result = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool set_value(PresetDefinition& preset, const std::string& key, const std::string& value,
               std::string& error) {
    bool boolean_value = false;
    size_t size_value = 0;
    int int_value = 0;
    double double_value = 0.0;

    if (key == "length" && parse_size(value, size_value)) {
        preset.length = size_value;
    } else if (key == "num_passwords" && parse_int(value, int_value)) {
        preset.num_passwords = int_value;
    } else if (key == "unique" && parse_bool(value, boolean_value)) {
        preset.unique = boolean_value;
    } else if (key == "require_uppercase" && parse_bool(value, boolean_value)) {
        preset.req_uppercase = boolean_value;
    } else if (key == "require_lowercase" && parse_bool(value, boolean_value)) {
        preset.req_lowercase = boolean_value;
    } else if (key == "require_digits" && parse_bool(value, boolean_value)) {
        preset.req_digits = boolean_value;
    } else if (key == "require_special" && parse_bool(value, boolean_value)) {
        preset.req_special = boolean_value;
    } else if (key == "custom_chars") {
        preset.custom_chars = value;
    } else if (key == "exclude_chars") {
        preset.exclude_chars = value;
    } else if (key == "exclude_ambiguous" && parse_bool(value, boolean_value)) {
        preset.exclude_ambiguous = boolean_value;
    } else if (key == "min_entropy" && parse_double(value, double_value)) {
        preset.min_entropy = double_value;
    } else if (key == "guesses_per_second" && parse_double(value, double_value)) {
        preset.guesses_per_second = double_value;
    } else {
        error = "Invalid value for preset key '" + key + "': " + value;
        return false;
    }
    return true;
}

using PresetMap = std::unordered_map<std::string, PresetDefinition>;

PresetMap load_file(const std::string& path) {
    namespace fs = std::filesystem;
    const fs::path preset_path(path);
    std::error_code error_code;
    if (!fs::is_regular_file(preset_path, error_code)) {
        throw std::runtime_error("Preset file does not exist or is not a regular file: " + path);
    }

    std::ifstream input(path);
    if (!input) throw std::runtime_error("Could not open preset file: " + path);

    PresetMap presets;
    std::unordered_map<std::string, std::unordered_set<std::string>> defined_keys;
    std::string current_preset;
    std::string line;
    size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        const std::string content = trim(line);
        if (content.empty() || content.front() == '#' || content.front() == ';') continue;

        if (content.front() == '[' && content.back() == ']') {
            const std::string preset_name = normalize(content.substr(1, content.size() - 2));
            if (preset_name.empty()) {
                throw std::runtime_error("Preset name is empty at line " + std::to_string(line_number) + ".");
            }
            if (presets.find(preset_name) != presets.end()) {
                throw std::runtime_error("Duplicate preset '" + preset_name + "' at line " +
                                         std::to_string(line_number) + ".");
            }
            presets.emplace(preset_name, PresetDefinition{});
            current_preset = preset_name;
            continue;
        }

        const size_t separator = content.find('=');
        if (current_preset.empty() || separator == std::string::npos) {
            throw std::runtime_error("Expected a preset section or key=value at line " +
                                     std::to_string(line_number) + ".");
        }

        const std::string key = normalize(content.substr(0, separator));
        const std::string value = trim(content.substr(separator + 1));
        if (key.empty()) {
            throw std::runtime_error("Preset key is empty at line " + std::to_string(line_number) + ".");
        }
        if (!defined_keys[current_preset].emplace(key).second) {
            throw std::runtime_error("Duplicate key '" + key + "' in preset '" + current_preset + "'.");
        }

        std::string value_error;
        if (!set_value(presets.at(current_preset), key, value, value_error)) {
            throw std::runtime_error(value_error + " at line " + std::to_string(line_number) + ".");
        }
    }
    if (input.bad()) throw std::runtime_error("Could not read preset file: " + path);
    if (presets.empty()) throw std::runtime_error("Preset file contains no preset sections: " + path);
    return presets;
}

std::optional<PresetDefinition> builtin_preset(const std::string& preset_name) {
    PresetDefinition preset;
    if (preset_name == "web") {
        preset.length = 16;
        preset.req_uppercase = true;
        preset.req_lowercase = true;
        preset.req_digits = true;
        preset.req_special = true;
        preset.custom_chars = "";
        preset.exclude_chars = "";
        preset.exclude_ambiguous = false;
        return preset;
    }
    if (preset_name == "legacy") {
        preset.length = 12;
        preset.req_uppercase = true;
        preset.req_lowercase = true;
        preset.req_digits = true;
        preset.req_special = false;
        preset.custom_chars = "";
        preset.exclude_chars = "";
        preset.exclude_ambiguous = false;
        return preset;
    }
    if (preset_name == "pin") {
        preset.length = 6;
        preset.req_uppercase = false;
        preset.req_lowercase = false;
        preset.req_digits = false;
        preset.req_special = false;
        preset.custom_chars = "0123456789";
        preset.exclude_chars = "";
        preset.exclude_ambiguous = false;
        return preset;
    }
    return std::nullopt;
}

void apply_definition(Settings& settings, const PresetDefinition& preset) {
    if (preset.length) settings.length = *preset.length;
    if (preset.num_passwords) settings.num_passwords = *preset.num_passwords;
    if (preset.unique) settings.unique = *preset.unique;
    if (preset.req_uppercase) settings.req_uppercase = *preset.req_uppercase;
    if (preset.req_lowercase) settings.req_lowercase = *preset.req_lowercase;
    if (preset.req_digits) settings.req_digits = *preset.req_digits;
    if (preset.req_special) settings.req_special = *preset.req_special;
    if (preset.custom_chars) settings.custom_chars = *preset.custom_chars;
    if (preset.exclude_chars) settings.exclude_chars = *preset.exclude_chars;
    if (preset.exclude_ambiguous) settings.exclude_ambiguous = *preset.exclude_ambiguous;
    if (preset.min_entropy) settings.min_entropy = *preset.min_entropy;
    if (preset.guesses_per_second) settings.guesses_per_second = *preset.guesses_per_second;
}
} // namespace

namespace preset {
ApplyResult apply(Settings& settings, const std::string& preset_name,
                  const std::optional<std::string>& preset_file) {
    try {
        const std::string normalized_name = normalize(preset_name);
        if (normalized_name.empty()) {
            return {false, "Preset name cannot be empty."};
        }

        if (preset_file) {
            const PresetMap custom_presets = load_file(*preset_file);
            const auto custom = custom_presets.find(normalized_name);
            if (custom != custom_presets.end()) {
                apply_definition(settings, custom->second);
                return {true, ""};
            }
        }

        const std::optional<PresetDefinition> builtin = builtin_preset(normalized_name);
        if (builtin) {
            apply_definition(settings, *builtin);
            return {true, ""};
        }

        if (preset_file) {
            return {false, "Preset '" + preset_name + "' was not found in '" + *preset_file +
                           "' or among the built-in presets (web, legacy, pin)."};
        }
        return {false, "Unknown preset '" + preset_name +
                       "'. Supported built-in presets are web, legacy, and pin."};
    } catch (const std::exception& exception) {
        return {false, exception.what()};
    }
}
} // namespace preset

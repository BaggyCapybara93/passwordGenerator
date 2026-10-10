#pragma once

#include <optional>
#include <string>

#include "settings.hpp"

namespace preset {

struct ApplyResult {
    bool success = false;
    std::string error;
};

/**
 * Apply a built-in preset or a preset from an optional INI-style file.
 * Settings supplied later on the command line can override the applied values.
 */
ApplyResult apply(Settings& settings, const std::string& preset_name,
                  const std::optional<std::string>& preset_file);

} // namespace preset

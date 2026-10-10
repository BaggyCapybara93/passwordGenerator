#pragma once

#include <string>
#include <vector>

/** Build distinct one-step mutations of a supplied password. */
std::vector<std::string> build_password_mutations(const std::string& password);

#include "password_mutator.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace {
void add_unique_mutation(std::vector<std::string>& mutations,
                         std::unordered_set<std::string>& seen,
                         const std::string& candidate) {
    if (seen.emplace(candidate).second) mutations.push_back(candidate);
}

char leet_replacement(char character) {
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(character)))) {
        case 'a': return '@';
        case 'e': return '3';
        case 'i': return '1';
        case 'o': return '0';
        case 's': return '$';
        case 't': return '7';
        default: return '\0';
    }
}
} // namespace

std::vector<std::string> build_password_mutations(const std::string& password) {
    std::vector<std::string> mutations;
    std::unordered_set<std::string> seen;
    seen.emplace(password);

    for (size_t index = 0; index < password.size(); ++index) {
        if (std::islower(static_cast<unsigned char>(password[index]))) {
            std::string mutation = password;
            mutation[index] = static_cast<char>(std::toupper(static_cast<unsigned char>(mutation[index])));
            add_unique_mutation(mutations, seen, mutation);
        } else if (std::isupper(static_cast<unsigned char>(password[index]))) {
            std::string mutation = password;
            mutation[index] = static_cast<char>(std::tolower(static_cast<unsigned char>(mutation[index])));
            add_unique_mutation(mutations, seen, mutation);
        }

        const char replacement = leet_replacement(password[index]);
        if (replacement != '\0' && replacement != password[index]) {
            std::string mutation = password;
            mutation[index] = replacement;
            add_unique_mutation(mutations, seen, mutation);
        }
    }

    for (char digit = '0'; digit <= '9'; ++digit) {
        add_unique_mutation(mutations, seen, password + digit);
        add_unique_mutation(mutations, seen, std::string(1, digit) + password);
    }

    for (const char symbol : std::string("!@#$%")) {
        add_unique_mutation(mutations, seen, password + symbol);
    }

    std::string reversed = password;
    std::reverse(reversed.begin(), reversed.end());
    if (reversed != password) add_unique_mutation(mutations, seen, reversed);

    return mutations;
}

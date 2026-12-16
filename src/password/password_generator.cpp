#include <sstream>
#include <cmath>
#include <random>
#include <algorithm>
#include <array>
#include <cctype>
#include <iomanip>
#include <unordered_map>

#include "password_generator.hpp"
#include "password_entropy.hpp"
#include "password_blacklist.hpp"
#include "password_honey.hpp"
#include "password_mutator.hpp"
#include "credential/credential.hpp"
#include "ui/ui.hpp"
#include "file_manager/file_manager.hpp"

namespace {
std::string format_days(double days) {
    std::ostringstream result;
    result << std::fixed << std::setprecision(days == std::floor(days) ? 0 : 2) << days;
    return result.str();
}
} // namespace

std::string Password_Generator::generate_password() {
    const std::string& pool = effective_pool_;
    if (pool.empty()) throw std::invalid_argument("No characters available for password generation.");

    // Rejection sampling preserves a uniform distribution over the valid strings.
    constexpr size_t max_candidate_attempts = 1000000;
    for (size_t attempt = 0; attempt < max_candidate_attempts; ++attempt) {
        std::string password;
        password.reserve(settings_->length);
        for (size_t i = 0; i < settings_->length; ++i) {
            password.push_back(rng_->select_char(pool));
        }
        if (!password_meets_character_requirements(password, *settings_)) continue;
        if (blacklist_ && blacklist_->find(password) != blacklist_->end()) continue;
        return password;
    }
    throw std::runtime_error("Could not sample a valid password after 1,000,000 attempts. The required character groups may be too rare in the selected pool.");
}

void Password_Generator::display_password(const std::string& password) {
    if (settings_->save_only) return;
    if (settings_->quiet) {
        std::cout << password << '\n';
        return;
    }

    if (settings_->mutation_input.has_value()) {
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color("MUTATED PASSWORD:", UI::Color::Cyan, settings_->no_color, true);
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color(password, UI::Color::Green, settings_->no_color, true);
    } else if (settings_->is_honeypassword) {
        UI::print_with_color("⚠️  HONEY PASSWORD WARNING: This password is intentionally weak!", UI::Color::Red, settings_->no_color, true);
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color("GENERATED PASSWORD:", UI::Color::Cyan, settings_->no_color, true);
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color(password, UI::Color::Yellow, settings_->no_color, true);
        UI::print_with_color("Strength: Intentionally weak (entropy estimate unavailable)", UI::Color::Red, settings_->no_color, true);
        UI::print_with_color("⚠️  This password is designed to be compromised for security testing purposes.", UI::Color::Red, settings_->no_color, true);
    } else {
        const std::string security_rating = calculate_security_score(search_space_entropy_, *settings_);
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color("GENERATED PASSWORD:", UI::Color::Cyan, settings_->no_color, true);
        UI::print_with_color("==================================================", UI::Color::Blue, settings_->no_color, true);
        UI::print_with_color(password, UI::Color::Green, settings_->no_color, true);
        // Display the size of the valid output space, independent of the sampled value.
        UI::print_with_color(std::string(settings_->seed ? "Theoretical output-space size: " : "Search-space entropy: ") + std::to_string(search_space_entropy_) + " bits", UI::Color::Yellow, settings_->no_color, true);
        if (!settings_->seed) UI::print_with_color("Security Rating: " + security_rating, UI::Color::Yellow, settings_->no_color, true);
        if (settings_->advanced && !settings_->seed) {
            std::ostringstream rate;
            rate << std::scientific << std::setprecision(2) << settings_->guesses_per_second;
            UI::print_with_color("Advanced offline-attack estimate:", UI::Color::Cyan, settings_->no_color, true);
            UI::print_with_color("Attack rate: " + rate.str() + " guesses per second", UI::Color::Yellow, settings_->no_color, true);
            UI::print_with_color("Expected crack time: " +
                                 format_expected_crack_time(search_space_entropy_, settings_->guesses_per_second),
                                 UI::Color::Yellow, settings_->no_color, true);

            constexpr std::array<double, 3> default_horizons = {90.0, 180.0, 365.0};
            for (const double days : default_horizons) {
                UI::print_with_color("Estimated compromise chance after " + std::to_string(static_cast<int>(days)) +
                                     " days: " + format_compromise_probability(search_space_entropy_, settings_->guesses_per_second, days),
                                     UI::Color::Yellow, settings_->no_color, true);
            }
            if (settings_->age_days.has_value() && settings_->age_days.value() != 90.0 &&
                settings_->age_days.value() != 180.0 && settings_->age_days.value() != 365.0) {
                UI::print_with_color("Estimated compromise chance after " +
                                     format_days(settings_->age_days.value()) + " days: " +
                                     format_compromise_probability(search_space_entropy_, settings_->guesses_per_second,
                                                                   settings_->age_days.value()),
                                     UI::Color::Yellow, settings_->no_color, true);
            }
        }
    }
}

void Password_Generator::generate_mutations(int num_passwords) {
    const std::vector<std::string> mutations = build_password_mutations(*settings_->mutation_input);
    if (mutations.empty()) {
        throw std::runtime_error("No mutations could be created for the supplied password.");
    }
    if (settings_->unique && mutations.size() < static_cast<size_t>(num_passwords)) {
        throw std::invalid_argument("The supplied password does not have enough distinct mutations for the requested unique-password batch.");
    }

    generated_passwords_.clear();
    std::vector<std::string> available = mutations;
    for (int i = 0; i < num_passwords; ++i) {
        const size_t index = rng_->random_index(available.size());
        const std::string password = available[index];
        if (settings_->unique) {
            std::swap(available[index], available.back());
            available.pop_back();
        }
        display_password(password);
        if (!settings_->save_file.empty()) generated_passwords_.push_back(password);
    }

    if (!settings_->quiet && !settings_->save_only) {
        UI::print_with_color("Password mutation complete.", UI::Color::Green, settings_->no_color, true);
        UI::reset_color(settings_->no_color);
    }
}

void Password_Generator::generate_credentials(int num_passwords) {
    const credential::WordLists word_lists = credential::load_word_lists(*settings_, *file_manager_);
    std::vector<credential::Record> records;
    std::unordered_set<std::string> usernames;
    std::unordered_map<std::string, size_t> next_suffix;
    std::unordered_set<std::string> passwords;
    constexpr size_t max_unique_attempts = 1000000;

    for (int i = 0; i < num_passwords; ++i) {
        bool generated = false;
        for (size_t attempt = 0; attempt < max_unique_attempts; ++attempt) {
            const std::string password = generate_password();
            if (settings_->unique && passwords.find(password) != passwords.end()) continue;

            credential::Record record = credential::generate_record(word_lists, *settings_, *rng_, password);
            const std::string base_username = record.username;
            size_t& suffix = next_suffix[base_username];
            if (suffix == 0) suffix = 2;
            while (!usernames.emplace(record.username).second) {
                record.username = base_username + "-" + std::to_string(suffix++);
            }
            const size_t at_position = record.email.find('@');
            record.email = record.username + record.email.substr(at_position);

            if (settings_->unique) passwords.emplace(password);
            records.push_back(std::move(record));
            generated = true;
            break;
        }
        if (!generated) {
            throw std::runtime_error("Could not generate another unique password after 1,000,000 attempts.");
        }
    }

    const std::string output = credential::format_records(records, settings_->credential_format);
    if (!settings_->save_file.empty()) generated_passwords_ = {output};
    if (!settings_->save_only) std::cout << output << '\n';
}

void Password_Generator::generate_passwords(int num_passwords) {
    generated_passwords_.clear();
    std::unordered_set<std::string> generated_in_batch;
    constexpr size_t max_unique_attempts = 1000000;

    for (int i = 0; i < num_passwords; ++i) {
        std::string password;
        if (settings_->unique) {
            bool found_unique_password = false;
            for (size_t attempt = 0; attempt < max_unique_attempts; ++attempt) {
                password = generate_password();
                if (generated_in_batch.emplace(password).second) {
                    found_unique_password = true;
                    break;
                }
            }
            if (!found_unique_password) {
                throw std::runtime_error("Could not generate another unique password after 1,000,000 attempts.");
            }
        } else {
            password = settings_->is_honeypassword
                ? generate_honey_password(rng_, settings_)
                : generate_password();
        }
        display_password(password);
        if (!settings_->save_file.empty()) generated_passwords_.push_back(password);
    }

    if (!settings_->quiet && !settings_->save_only) {
        UI::print_with_color("Password generation complete.", UI::Color::Green, settings_.get()->no_color, true);

        // Reset terminal colors
        UI::reset_color(settings_.get()->no_color);
    }
}

void Password_Generator::initialize() {
    try{
        blacklist_ = std::make_shared<std::unordered_set<std::string>>();
        const bool mutation_mode = settings_->mutation_input.has_value();
        const bool credential_mode = settings_->fake_credentials;
        
        // Load blacklist from string or file
        if (!settings_.get()->blacklist.empty()) {
            *blacklist_.get() = parse_blacklist(settings_.get()->blacklist);
        }
        
        // Load blacklist from file if specified
        if (!settings_.get()->blacklist_file.empty()) {
            std::string blacklist_content = file_manager_->load_blacklist(settings_.get()->blacklist_file);
            if (!blacklist_content.empty()) {
                // Parse the file content as if it were in the same format as the string blacklist
                // For file-based blacklist, we assume one password per line
                std::stringstream ss(blacklist_content);
                std::string entry;
                while (std::getline(ss, entry)) {
                    if (!entry.empty()) {
                        blacklist_.get()->emplace(entry);
                    }
                }
            }
        }

        if (!mutation_mode && !settings_->is_honeypassword && !has_valid_output_space(*settings_, *blacklist_)) {
            throw std::invalid_argument("The blacklist excludes every password allowed by these settings.");
        }
        if (!mutation_mode && !settings_->is_honeypassword && settings_->unique &&
            !has_at_least_valid_outputs(*settings_, static_cast<size_t>(settings_->num_passwords), *blacklist_)) {
            throw std::invalid_argument("The available output space is smaller than the requested unique-password batch.");
        }
        if (!mutation_mode && !settings_->is_honeypassword) {
            effective_pool_ = build_effective_character_pool(*settings_);
            search_space_entropy_ = calculate_generation_entropy(*settings_, *blacklist_);
            if (search_space_entropy_ < settings_->min_entropy) {
                throw std::invalid_argument("The available passwords do not meet the minimum entropy requirement after applying the blacklist.");
            }
        }

        // Initialize the RNG with settings and optional seed
        if (settings_.get()->seed.has_value()) {
            std::cerr << "Warning: --seed produces predictable output for testing only. Do not use it for real passwords.\n";
            rng_.get()->seed(settings_.get()->seed);
        } else {
            // If no seed is provided, use default seeding (typically time-based)
            rng_.get()->seed(std::nullopt);
        }
        
        if (!settings_->quiet && !settings_->save_only && !credential_mode) {
            UI::print_with_color(mutation_mode ? "Password Mutator initialized." : "Password Generator initialized.",
                                 UI::Color::Green, settings_->no_color, true);
        }
        
        if (credential_mode) {
            generate_credentials(settings_->num_passwords);
        } else if (mutation_mode) {
            generate_mutations(settings_->num_passwords);
        } else {
            generate_passwords(settings_->num_passwords);
        }
        
        // Save passwords to file if specified
        if (!settings_.get()->save_file.empty()) {
            save_passwords_to_file();
        }
    }catch(const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        throw;
    }
}

void Password_Generator::save_passwords_to_file() {
    bool success = file_manager_->save_passwords(settings_.get()->save_file, generated_passwords_);
    if (!success) {
        throw std::runtime_error("No passwords were generated to save.");
    }
    if (!settings_->quiet && !settings_->save_only && !settings_->fake_credentials) {
        UI::print_with_color("Passwords saved to " + settings_.get()->save_file + " successfully.", UI::Color::Green, settings_.get()->no_color, true);
    }
}
